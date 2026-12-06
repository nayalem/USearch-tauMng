#pragma once

#include <vector>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <algorithm>
#include <utility>
#include <set>
#include <unordered_set>
#include <iterator>
#include <fstream>
#include <string>
#include <cstdint>

class TauMNG {
private:
    const std::vector<float>& datos;
    std::size_t dimension;
    float tau;
    std::vector<std::vector<int>> grafo;

public:

    TauMNG(const std::vector<float>& valores,
           std::size_t d, float t)
        : datos(valores), dimension(d), tau(t) {

        if (d == 0 || datos.size() % d != 0 || !(t > 0))
            throw std::invalid_argument("Parametros invalidos");

        grafo.resize(datos.size() / dimension);
    }

    float distancia(std::size_t u, std::size_t v) const {

        float suma = 0;

        for (std::size_t i = 0; i < dimension; i++) {
            float diferencia = datos[u * dimension + i]
                             - datos[v * dimension + i];

            suma += diferencia * diferencia;
        }
        return std::sqrt(suma);
    }
    // Poda de conexiones 
    void podar(int u, const std::vector<int>& candidatos) {

        std::vector<std::pair<float, int>> ordenados;

        for (int v : candidatos) {
            if (v != u)
                ordenados.push_back({distancia(u, v), v});
        }
        std::sort(ordenados.begin(), ordenados.end());
        ordenados.erase(
            std::unique(ordenados.begin(), ordenados.end()),
            ordenados.end()
        );

        grafo[u].clear();
        for (auto candidato : ordenados) {
            float duv = candidato.first;
            int v = candidato.second;
            bool ocluido = false;

            if (duv > 3 * tau) {

                for (int w : grafo[u]) {

                    if (distancia(u, w) < duv &&
                        distancia(v, w) < duv - 3 * tau) {

                        ocluido = true;
                        break;
                    }
                }
            }

            if (!ocluido)
                grafo[u].push_back(v);
        }
    }

    const std::vector<int>& vecinos(int u) const {
        return grafo[u];
    }
    void guardar(const std::string& archivo) const {
    std::ofstream f(archivo, std::ios::binary);
    if (!f)
        throw std::runtime_error("Error al guardar");
    std::uint32_t n = grafo.size();
    std::uint32_t d = dimension;
    f.write((const char*)&n, sizeof(n));
    f.write((const char*)&d, sizeof(d));
    f.write((const char*)&tau, sizeof(tau));
    for (const auto& lista : grafo) {
        std::uint32_t cantidad = lista.size();

        f.write((const char*)&cantidad, sizeof(cantidad));

        if (cantidad > 0)
            f.write((const char*)lista.data(),
                    cantidad * sizeof(int));
    }
    f.close();

    if (!f)
        throw std::runtime_error("Error de escritura");
}
void cargar(const std::string& archivo) {
    std::ifstream f(archivo, std::ios::binary);

    if (!f)
        throw std::runtime_error("Indice no encontrado");

    std::uint32_t n, d;
    float t;

    f.read((char*)&n, sizeof(n));
    f.read((char*)&d, sizeof(d));
    f.read((char*)&t, sizeof(t));

    if (!f || n != grafo.size() || d != dimension || t != tau)
        throw std::runtime_error("Indice incompatible");

    for (auto& lista : grafo) {
        std::uint32_t cantidad;

        f.read((char*)&cantidad, sizeof(cantidad));

        if (!f || cantidad >= n)
            throw std::runtime_error("Grafo invalido");
        lista.resize(cantidad);
        if (cantidad > 0)
            f.read((char*)lista.data(),
                   cantidad * sizeof(int));
        if (!f)
            throw std::runtime_error("Archivo incompleto");
        for (int v : lista)
            if (v < 0 || std::uint32_t(v) >= n)
                throw std::runtime_error("Vecino invalido");
    }
}
    float distanciaConsulta(
        int u, const std::vector<float>& q) const {

        float suma = 0;

        for (std::size_t i = 0; i < dimension; i++) {

            float diferencia = datos[u * dimension + i] - q[i];

            suma += diferencia * diferencia;
        }

        return std::sqrt(suma);
    }

    // Beam Search 
    std::vector<std::pair<float, int>> beamSearch(
        const std::vector<std::vector<int>>& red,
        const std::vector<float>& q,
        int inicial,
        std::size_t k,
        std::size_t b) const {

        if (q.size() != dimension || k == 0 || b < k ||
            red.size() != grafo.size())
            throw std::invalid_argument("Parametros invalidos");
        if (red.empty())
            return {};
        if (inicial < 0 || std::size_t(inicial) >= red.size())
            throw std::invalid_argument("Nodo inicial invalido");

        std::set<std::pair<float, int>> W;

        std::unordered_set<int> vistos;
        std::unordered_set<int> explorados;
        W.insert({distanciaConsulta(inicial, q), inicial});
        vistos.insert(inicial);

        while (true) {
            int u = -1;
            for (auto candidato : W) {

                if (explorados.count(candidato.second) == 0) {
                    u = candidato.second;
                    break;
                }
            }
            if (u == -1)
                break;
            for (int v : red[u]) {

                if (vistos.insert(v).second) {

                    W.insert({distanciaConsulta(v, q), v});
                }
            }
            explorados.insert(u);
            while (W.size() > b) {
                W.erase(std::prev(W.end()));
            }
        }
        std::vector<std::pair<float, int>> resultado;
        for (auto candidato : W) {

            if (resultado.size() == k)
                break;
            resultado.push_back(candidato);
        }
        return resultado;
    }
    std::vector<std::pair<float, int>> buscar(
        const std::vector<float>& q,
        std::size_t k,
        std::size_t b,
        int inicial = 0) const {

        return beamSearch(grafo, q, inicial, k, b);
    }
};

