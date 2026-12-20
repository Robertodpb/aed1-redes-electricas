# Análisis de conectividad de redes eléctricas ante fallos (AED1 - Tema 4)

Proyecto en C++17 y Python para analizar la conectividad, vulnerabilidad ante fallos simples (N-1) y múltiples (N-k) y redundancia respecto al árbol de expansión mínimo (MST) en seis casos oficiales de MATPOWER (`case14`, `case30`, `case118`, `case300`, `case1354pegase` y `case2869pegase`).

## Estructura del proyecto

- `src/main.cpp`: clase `Grafo` (listas de adyacencia) y todos los algoritmos de grafos en C++17 (BFS, DFS, Tarjan para puntos de articulación, Prim y Kruskal con Union-Find).
- `scripts/descargar_casos.py`: descarga los ficheros `.m` desde MATPOWER (GitHub) y genera `data/*.graph` con solo la librería estándar de Python.
- `scripts/generar_graficas.py`: lee exclusivamente los CSV de `results/` y genera las 5 gráficas PNG de la memoria (`matplotlib`).
- `Makefile`: compilación y ejecución reproducible en Linux, macOS o WSL.
- `data/`: ficheros `.graph` regenerables con el script de descarga.
- `results/`: ficheros `.csv` y figuras `.png` regenerables con los experimentos.

## Requisitos

- Compilador `g++` con soporte C++17 (y `make` en Linux/macOS/WSL).
- Python 3 y la librería `matplotlib` (`pip install matplotlib`).
- Conexión a Internet solo para descargar los casos de MATPOWER la primera vez.

## Reproducción en Linux, macOS o WSL

```bash
make descargar
make
make experimentos
make graficas
```

## Reproducción en Windows (PowerShell)

Si usas MinGW incluido con Code::Blocks y aún no está en el `PATH`:

```powershell
$env:Path += ";C:\Program Files\CodeBlocks\MinGW\bin"
```

Ejecución completa:

```powershell
py scripts/descargar_casos.py
g++ -std=c++17 -Wall -Wextra -pedantic -O2 src/main.cpp -o redes.exe
.\redes.exe --todo data results
py scripts/generar_graficas.py
```

## Uso individual

```bash
./redes --ayuda
./redes data/case14.graph
```
(En Windows sustituir `./redes` por `.\redes.exe`.)

## Reproducibilidad

- Los ficheros `.graph` se ordenan de forma determinista antes de guardarse.
- Las simulaciones aleatorias utilizan `std::mt19937` con semilla base `42` y barajado Fisher-Yates propio.