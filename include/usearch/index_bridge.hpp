#pragma once

#include "index_dense.hpp"
#include "tau_mng.hpp"
#include <random>

using unum::usearch::index_dense_t;

enum class Metodo {
    HNSW,
    TAUMNG
};


inline std::vector<std::vector<int>> extraerGrafoInicial(
    const index_dense_t& hnsw) {

    std::vector<std::vector<int>> red(hnsw.size());

    for (std::size_t u = 0; u < red.size(); u++) {

        for (auto v : hnsw.neighbors(u, 0)) {
            if (v.key >= red.size())
                throw std::runtime_error("ID invalido");

            red[u].push_back(static_cast<int>(v.key));
        }
    }

    return red;
}

// Generar candidatos- Beam Search
inline std::vector<int> generarCandidatos(
    const TauMNG& indice,
    const std::vector<std::vector<int>>& red,
    const std::vector<float>& datos,
    std::size_t dimension,
    int u,
    std::size_t h,
    std::size_t b,
    std::mt19937& motor) {

    if (red.size() <= 1 || h == 0)
        return {};

    std::uniform_int_distribution<int> aleatorio(
        0, static_cast<int>(red.size()) - 1
    );

    int inicial = aleatorio(motor);

    std::vector<float> consulta(
        datos.begin() + u * dimension,
        datos.begin() + (u + 1) * dimension
    );

    std::size_t k = std::min(h + 1, red.size());

    auto resultado = indice.beamSearch(
        red, consulta, inicial, k, std::max(b, k)
    );

    std::vector<int> candidatos;

    for (auto v : resultado) {
        if (v.second != u && candidatos.size() < h)
            candidatos.push_back(v.second);
    }

    return candidatos;
}


inline void construirGrafo(
    TauMNG& indice,
    const index_dense_t& hnsw,
    const std::vector<float>& datos,
    std::size_t dimension,
    std::size_t h,
    std::size_t b = 128) {

    auto red = extraerGrafoInicial(hnsw);
    std::mt19937 motor(42);

    for (std::size_t u = 0; u < red.size(); u++) {

        auto candidatos = generarCandidatos(
            indice, red, datos, dimension,
            static_cast<int>(u), h, b, motor
        );

        indice.podar(static_cast<int>(u), candidatos);
    }
}

inline std::vector<std::pair<float, int>> buscarIndice(
    Metodo metodo,
    const index_dense_t& hnsw,
    const TauMNG& indice,
    const std::vector<float>& consulta,
    std::size_t k,
    std::size_t b) {

    if (metodo == Metodo::TAUMNG)
        return indice.buscar(consulta, k, b);

    auto encontrados = hnsw.search(consulta.data(), k);

    if (!encontrados)
        throw std::runtime_error("Error en la busqueda");

    std::vector<std::pair<float, int>> resultado;

    for (std::size_t i = 0; i < encontrados.size(); i++) {

        resultado.push_back({
            std::sqrt(encontrados[i].distance),
            static_cast<int>(encontrados[i].member.key)
        });
    }

    return resultado;
}