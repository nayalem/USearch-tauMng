# τ-MNG en USearch

Proyecto final de Estructuras de Datos Avanzados - UCSP.

## Descripción

Implementación de τ-MNG como alternativa a HNSW en USearch v2.26.4,
basada en el paper de Peng et al. (2023).

Se utiliza HNSW como grafo inicial para construir τ-MNG mediante
Beam Search y poda de conexiones. Las consultas se realizan sobre
el grafo construido.

## Archivos

- `tau_mng.hpp`: implementación de τ-MNG.
- `index_bridge.hpp`: integración con USearch.
- `benchmark_tau.cpp`: comparación entre HNSW y τ-MNG.
- `test_tau_eda.cpp`: prueba de τ-MNG.
- `test_hnsw_eda.cpp`: prueba de HNSW.
- `test_bridge_eda.cpp`: prueba de integración.
- `prepare_dataset.py`: conversión de los datasets.
- `Makefile`: compilación del benchmark.

## Requisitos

- C++17 y G++.
- GNU Make.
- Python 3.10 o superior.
- NumPy y h5py.

```bash
python -m pip install numpy h5py
```

## Datasets

| Dataset | Vectores | Dimensiones |
|---|---:|---:|
| Fashion-MNIST | 60000 | 784 |
| SIFT1M | 1000000 | 128 |

Descargar los archivos y colocarlos en la carpeta `datasets/`.

- [Fashion-MNIST](https://ann-benchmarks.com/fashion-mnist-784-euclidean.hdf5)
- [SIFT1M](https://ann-benchmarks.com/sift-128-euclidean.hdf5)

### Conversión

```bash
python scripts/prepare_dataset.py datasets/fashion-mnist-784-euclidean.hdf5 datasets/fashion
python scripts/prepare_dataset.py datasets/sift-128-euclidean.hdf5 datasets/sift
```

Se utiliza la función `save_matrix()` de `python/usearch/io.py`
para generar los archivos binarios.

## Compilación

Windows (MSYS2):

```bash
mingw32-make
```

Compilación directa:

```bash
g++ -std=c++17 -O3 -Iinclude cpp/benchmark_tau.cpp -o benchmark.exe
```

## Ejecución

Fashion-MNIST:

```bash
./benchmark.exe datasets/fashion hnsw
./benchmark.exe datasets/fashion tau 30
```

SIFT1M:

```bash
./benchmark.exe datasets/sift hnsw
./benchmark.exe datasets/sift tau 30
```

## Parámetros

| Parámetro | Valor |
|---|---:|
| Consultas | 50 |
| k | 50 |
| τ | 30 |
| Candidatos (h) | 128 |
| Beam de construcción | 256 |
| Expansión de construcción HNSW | 128 |
| Esfuerzos de búsqueda | 50, 100, 150, 200 |
| Semilla de consultas | 2026 |
| Semilla de construcción τ-MNG | 42 |

## Métricas

- Recall@50.
- Tiempo de indexado (s).
- Tiempo promedio de consulta (ms).

Se utilizan las mismas 50 consultas aleatorias para ambos métodos.
El tiempo de indexado de τ-MNG incluye la construcción del grafo
inicial HNSW. Se registra una construcción por método y dataset.

## Referencias

- [Paper τ-MNG - Peng et al. (2023)](https://doi.org/10.1145/3588908)
- [USearch v2.26.4](https://github.com/unum-cloud/USearch/tree/v2.26.4)
- [ANN-Benchmarks](https://ann-benchmarks.com/)
- [README original de USearch](README_USEARCH.md)