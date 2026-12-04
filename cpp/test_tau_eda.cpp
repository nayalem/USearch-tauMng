#include <iostream>
#include <usearch/tau_mng.hpp>

using namespace std;

int main() {

    vector<float> datos = {
        0, 0,
        4, 0,
        10, 0
    };

    TauMNG indice(datos, 2, 1.0f);

    indice.podar(0, {1, 2});
    indice.podar(1, {0, 2});
    indice.podar(2, {0, 1});

    cout << "Grafo TauMNG:" << endl;

    for (int u = 0; u < 3; u++) {
        cout << "Nodo " << u << ": ";

        for (int v : indice.vecinos(u))
            cout << v << " ";

        cout << endl;
    }

    vector<float> consulta = {9, 0};

    auto resultado = indice.buscar(consulta, 2, 2);

    cout << "\nResultados TauMNG:" << endl;

    for (auto vecino : resultado) {
        cout << "ID: " << vecino.second
             << " Distancia: " << vecino.first
             << endl;
    }

    return 0;
}


