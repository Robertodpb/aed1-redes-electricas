#!/usr/bin/env python3
"""Descarga casos oficiales de MATPOWER y los convierte al formato .graph."""

import math
import re
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = ROOT / "data"

BASE_URL = "https://raw.githubusercontent.com/MATPOWER/matpower/master/data"

CASOS = [
    "case14",
    "case30",
    "case118",
    "case300",
    "case1354pegase",
    "case2869pegase",
]


def extraer_matriz(texto: str, nombre_matriz: str) -> list[list[float]]:
    """Extrae una matriz numérica (mpc.bus o mpc.branch) de un fichero .m de MATPOWER."""
    patron = re.compile(
        rf"(?:mpc\.)?{nombre_matriz}\s*=\s*\[(.*?)\];",
        re.DOTALL,
    )
    coincidencia = patron.search(texto)
    if not coincidencia:
        raise ValueError(f"No se encontró la matriz '{nombre_matriz}' en el fichero.")

    bloque = coincidencia.group(1)
    filas: list[list[float]] = []

    for linea in bloque.splitlines():
        # Quitar comentarios de MATLAB (%)
        linea = linea.split("%", 1)[0].strip()
        if not linea:
            continue
        # Una línea puede contener varias filas separadas por ';'
        for subfila in linea.split(";"):
            subfila = subfila.strip()
            if not subfila:
                continue
            tokens = subfila.replace(",", " ").split()
            try:
                valores = [float(tok) for tok in tokens]
            except ValueError:
                continue
            if valores:
                filas.append(valores)
    return filas


def descargar_y_convertir(nombre_caso: str) -> dict:
    url = f"{BASE_URL}/{nombre_caso}.m"
    with urllib.request.urlopen(url, timeout=30) as respuesta:
        contenido = respuesta.read().decode("utf-8", errors="replace")

    filas_bus = extraer_matriz(contenido, "bus")
    filas_branch = extraer_matriz(contenido, "branch")

    # Buses: col 0 = bus_i (ID entero), col 1 = tipo (1=PQ, 2=PV, 3=Ref, 4=Aislado)
    buses: dict[int, int] = {}
    for fila in filas_bus:
        bus_id = int(round(fila[0]))
        bus_tipo = int(round(fila[1]))
        buses[bus_id] = bus_tipo

    # Ramas: col 0 = fbus, col 1 = tbus, col 2 = r, col 3 = x, col 10 = status
    aristas: list[tuple[int, int, float, float, float]] = []
    descartadas_inactivas = 0
    descartadas_lazos = 0
    pares_vistos: dict[tuple[int, int], int] = {}

    for fila in filas_branch:
        if len(fila) < 11:
            continue
        u = int(round(fila[0]))
        v = int(round(fila[1]))
        r = float(fila[2])
        x = float(fila[3])
        estado = int(round(fila[10]))

        if estado == 0:
            descartadas_inactivas += 1
            continue
        if u == v:
            descartadas_lazos += 1
            continue
        if u not in buses or v not in buses:
            continue

        a, b = (u, v) if u < v else (v, u)
        impedancia = math.hypot(r, x)
        aristas.append((a, b, impedancia, r, x))
        pares_vistos[(a, b)] = pares_vistos.get((a, b), 0) + 1

    # Ordenación determinista para garantizar 100 % reproducibilidad
    buses_ordenados = sorted(buses.items(), key=lambda item: item[0])
    aristas.sort(key=lambda e: (e[0], e[1], e[2], e[3], e[4]))

    DATA_DIR.mkdir(parents=True, exist_ok=True)
    salida = DATA_DIR / f"{nombre_caso}.graph"
    with salida.open("w", encoding="utf-8") as f:
        f.write(f"{len(buses_ordenados)}\n")
        for bus_id, bus_tipo in buses_ordenados:
            f.write(f"{bus_id} {bus_tipo}\n")
        f.write(f"{len(aristas)}\n")
        for u, v, z, r, x in aristas:
            f.write(f"{u} {v} {z:.8f} {r:.8f} {x:.8f}\n")

    pares_paralelos = sum(1 for c in pares_vistos.values() if c > 1)
    return {
        "caso": nombre_caso,
        "buses": len(buses_ordenados),
        "ramas_totales": len(filas_branch),
        "inactivas": descartadas_inactivas,
        "aristas_activas": len(aristas),
        "pares_paralelos": pares_paralelos,
    }


def main() -> None:
    print("Descargando y preprocesando casos de MATPOWER...\n")
    print(
        f"{'Caso':<16} {'Buses':>6} {'Ramas tot.':>10} "
        f"{'Inactivas':>10} {'Activas':>8} {'Pares paral.':>12}"
    )
    print("-" * 68)
    for caso in CASOS:
        info = descargar_y_convertir(caso)
        print(
            f"{info['caso']:<16} {info['buses']:>6} {info['ramas_totales']:>10} "
            f"{info['inactivas']:>10} {info['aristas_activas']:>8} {info['pares_paralelos']:>12}"
        )
    print(f"\nFicheros .graph generados correctamente en: {DATA_DIR}")


if __name__ == "__main__":
    main()