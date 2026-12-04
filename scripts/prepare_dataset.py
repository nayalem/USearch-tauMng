import h5py
import numpy as np
import sys
import runpy

save_matrix = runpy.run_path(
    "python/usearch/io.py"
)["save_matrix"]

archivo = sys.argv[1]
salida = sys.argv[2]

with h5py.File(archivo, "r") as f:

    datos = f["train"][:].astype(np.float32, copy=False)
    consultas = f["test"][:].astype(np.float32, copy=False)
    vecinos = f["neighbors"][:].astype(np.int32, copy=False)

    save_matrix(datos, salida + "_base.fbin")
    save_matrix(consultas, salida + "_query.fbin")
    save_matrix(vecinos, salida + "_groundtruth_full.ibin")

    print("Vectores:", datos.shape)
    print("Consultas:", consultas.shape)
    print("Vecinos verdaderos:", vecinos.shape)

print("Conversion terminada")

