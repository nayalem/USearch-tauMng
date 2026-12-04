
#include <iostream>
#include <usearch/index_dense.hpp>

using namespace std;
using namespace unum::usearch;

int main() {

    metric_punned_t metric(
        2,
        metric_kind_t::l2sq_k,
        scalar_kind_t::f32_k
    );

    index_dense_t index = index_dense_t::make(metric);

    index.reserve(5);

    float datos[5][2] = {
        {1, 2},
        {2, 3},
        {5, 5},
        {8, 7},
        {9, 9}
    };

    for (int i = 0; i < 5; i++) {
        if (!index.add(i, datos[i])) {
            cout << "Error al insertar" << endl;
            return 1;
        }
    }

    cout << "Grafo HNSW - Nivel 0:" << endl;

    for (int u = 0; u < 5; u++) {
        cout << "Nodo " << u << ": ";

        for (auto v : index.neighbors(u, 0))
            cout << v.key << " ";

        cout << endl;
    }

    float consulta[] = {2, 2};

    auto resultado = index.search(consulta, 2);

    if (!resultado)
        return 1;

    cout << "\nVecinos encontrados:" << endl;

    for (size_t i = 0; i < resultado.size(); i++) {
        cout << "ID: " << resultado[i].member.key
             << " Distancia: " << resultado[i].distance
             << endl;
    }

    return 0;
}