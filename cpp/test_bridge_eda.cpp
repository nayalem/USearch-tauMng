
#include <iostream>
#include <usearch/index_bridge.hpp>

using namespace std;
using namespace unum::usearch;

int main() {

    vector<float> datos = {
        0, 0,
        4, 0,
        10, 0
    };

    metric_punned_t metric(
        2,
        metric_kind_t::l2sq_k,
        scalar_kind_t::f32_k
    );

    index_dense_t hnsw = index_dense_t::make(metric);

    hnsw.reserve(3);

    for (int i = 0; i < 3; i++) {
        if (!hnsw.add(i, &datos[i * 2]))
            return 1;
    }


    TauMNG indice(datos, 2, 1.0f);

    construirGrafo(indice, hnsw, datos, 2, 2);

    vector<float> consulta = {9, 0};

    auto resultadoHNSW = buscarIndice(
        Metodo::HNSW, hnsw, indice, consulta, 2, 2
    );

    auto resultadoTau = buscarIndice(
        Metodo::TAUMNG, hnsw, indice, consulta, 2, 2
    );

    cout << "Resultados HNSW:" << endl;

    for (auto v : resultadoHNSW) {
        cout << "ID: " << v.second
             << " Distancia: " << v.first << endl;
    }

    cout << "\nResultados TauMNG:" << endl;

    for (auto v : resultadoTau) {
        cout << "ID: " << v.second
             << " Distancia: " << v.first << endl;
    }

    return 0;
}
