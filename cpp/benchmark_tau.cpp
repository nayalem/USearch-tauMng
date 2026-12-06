#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <string>
#include <random>
#include <numeric>
#include <memory>
#include <stdexcept>
#include <cmath>
#include <usearch/index_bridge.hpp>

using namespace std;
using namespace unum::usearch;
using namespace chrono;

// Leer archivos binarios
template <typename T>
vector<T> leerMatriz(const string& archivo,
    uint32_t& filas, uint32_t& columnas) {
    ifstream f(archivo, ios::binary);
    if (!f)
        throw runtime_error("No se pudo abrir " + archivo);
    f.read(reinterpret_cast<char*>(&filas), 4);
    f.read(reinterpret_cast<char*>(&columnas), 4);
    if (!f || filas == 0 || columnas == 0)
        throw runtime_error("Cabecera invalida");
    vector<T> datos(size_t(filas) * columnas);
    f.read(reinterpret_cast<char*>(datos.data()),
           datos.size() * sizeof(T));
    if (!f)
        throw runtime_error("Archivo incompleto");
    return datos;
}

// Contar vecinos correctos
int contarAciertos(const vector<int>& encontrados,const int32_t* reales, int k) {
    int aciertos = 0;
    for (int j = 0; j < k; j++) {
        if (find(encontrados.begin(), encontrados.end(),
                 reales[j]) != encontrados.end())
            aciertos++;
    }
    return aciertos;
}

// Recuperar un vector de consulta por su ID
vector<float> obtenerConsulta(const vector<float>& consultas,
                              uint32_t d, int id) {
    auto inicio = consultas.begin() + size_t(id) * d;
    return vector<float>(inicio, inicio + d);
}

int main(int argc, char* argv[]) {
    if (argc < 3 || argc > 8) {
        cout << "Uso: benchmark dataset metodo [tau]\n"
             << "     benchmark dataset tau valor guardar\n"
             << "     benchmark dataset tau valor search id k b\n";
        return 1;
    }

    string ruta = argv[1];
    string metodo = argv[2];
    float tau = argc >= 4 ? stof(argv[3]) : 30.0f;
    string modo = argc >= 5 ? argv[4] : "benchmark";
    string archivoIndice = ruta + "_tau.bin";

    const int k = 50, cantidad = 50, h = 128, beam = 256;
    vector<int> esfuerzos = {50, 100, 150, 200};

    if (metodo != "hnsw" && metodo != "tau")
        throw runtime_error("Metodo invalido");
    if (!isfinite(tau) || tau <= 0)
        throw runtime_error("Tau invalido");

    if (!((modo == "benchmark" && argc <= 4) ||
          (metodo == "tau" && modo == "guardar" && argc == 5) ||
          (metodo == "tau" && modo == "search" && argc == 8)))
        throw runtime_error("Modo o argumentos invalidos");

    // Cargar dataset
    uint32_t n, d, nq, dq, ng, kg;
    auto datos = leerMatriz<float>(ruta + "_base.fbin", n, d);
    auto consultas = leerMatriz<float>(ruta + "_query.fbin", nq, dq);
    auto reales = leerMatriz<int32_t>(ruta + "_groundtruth_full.ibin", ng, kg);

    if (d != dq || nq != ng)
        throw runtime_error("Dimensiones incompatibles");

    cout << fixed << setprecision(6);

    // Consulta individual: cargar el grafo sin reconstruir HNSW
    if (modo == "search") {
        int id = stoi(argv[5]);
        int vecinos = stoi(argv[6]);
        int b = stoi(argv[7]);

        if (id < 0 || uint32_t(id) >= nq || vecinos <= 0 ||
            uint32_t(vecinos) > n || uint32_t(vecinos) > kg || b < vecinos)
            throw runtime_error("Consulta invalida");

        TauMNG indice(datos, d, tau);
        indice.cargar(archivoIndice);

        auto q = obtenerConsulta(consultas, d, id);
        auto t1 = steady_clock::now();
        auto resultado = indice.buscar(q, vecinos, b);
        double tiempo = duration<double, milli>(steady_clock::now() - t1).count();

        vector<int> encontrados;
        cout << "Consulta: " << id << "\nID\tDistancia\n";
        for (auto v : resultado) {
            cout << v.second << "\t" << v.first << '\n';
            encontrados.push_back(v.second);
        }

        int aciertos = contarAciertos(encontrados, &reales[size_t(id) * kg], vecinos);
        cout << "Recall@" << vecinos << ": " << double(aciertos) / vecinos << '\n'
             << "Tiempo de consulta: " << tiempo << " ms\n";
        return 0;
    }

    if (kg < k || n < k || nq < cantidad)
        throw runtime_error("Dimensiones incompatibles");

    // Seleccionar 50 consultas aleatorias
    vector<int> orden(nq);
    iota(orden.begin(), orden.end(), 0);
    mt19937 motorConsultas(2026);
    shuffle(orden.begin(), orden.end(), motorConsultas);
    orden.resize(cantidad);

    // Construir HNSW
    cout << "Construyendo HNSW..." << endl;
    auto inicio = steady_clock::now();

    metric_punned_t metric(d, metric_kind_t::l2sq_k, scalar_kind_t::f32_k);
    index_dense_t hnsw = index_dense_t::make(metric);
    hnsw.change_expansion_add(128);
    hnsw.reserve(n);

    for (uint32_t i = 0; i < n; i++) {
        if (!hnsw.add(i, &datos[size_t(i) * d]))
            return 1;
        if ((i + 1) % 10000 == 0)
            cout << i + 1 << " / " << n << endl;
    }

    // Construir TauMNG
    unique_ptr<TauMNG> indice;
    if (metodo == "tau") {
        cout << "Construyendo TauMNG..." << endl;
        indice = make_unique<TauMNG>(datos, d, tau);
        auto red = extraerGrafoInicial(hnsw);
        mt19937 motor(42);

        for (uint32_t u = 0; u < n; u++) {
            auto candidatos = generarCandidatos(*indice, red, datos, d,
                                                u, h, beam, motor);
            indice->podar(u, candidatos);
            if ((u + 1) % 10000 == 0)
                cout << u + 1 << " / " << n << endl;
        }
    }

    double indexado = duration<double>(steady_clock::now() - inicio).count();

    // Guardar el grafo construido
    if (modo == "guardar") {
        indice->guardar(archivoIndice);
        cout << "Indice guardado: " << archivoIndice << endl;
        return 0;
    }

    cout << "\nMetodo,Esfuerzo,Recall@50,Indexado_s,Consulta_ms" << endl;

    // Evaluar los anchos de busqueda
    for (int b : esfuerzos) {
        if (metodo == "hnsw")
            hnsw.change_expansion_search(b);

        double tiempo = 0;
        int aciertos = 0;

        for (int i : orden) {
            auto q = obtenerConsulta(consultas, d, i);
            vector<int> encontrados;
            auto t1 = steady_clock::now();

            if (metodo == "tau") {
                auto resultado = indice->buscar(q, k, b);
                tiempo += duration<double>(steady_clock::now() - t1).count();
                for (auto v : resultado)
                    encontrados.push_back(v.second);
            } else {
                auto resultado = hnsw.search(q.data(), k);
                tiempo += duration<double>(steady_clock::now() - t1).count();
                if (!resultado)
                    throw runtime_error("Error en HNSW");
                for (size_t j = 0; j < resultado.size(); j++)
                    encontrados.push_back(resultado[j].member.key);
            }

            aciertos += contarAciertos(encontrados, &reales[size_t(i) * kg], k);
        }

        double recall = double(aciertos) / (cantidad * k);
        double promedio = tiempo * 1000 / cantidad;
        cout << metodo << "," << b << "," << recall << ","
             << indexado << "," << promedio << endl;
    }
    return 0;
}