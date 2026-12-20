#!/usr/bin/env python3
"""Genera las gráficas de resultados a partir de los CSV producidos en C++."""

import csv
import math
import random
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D

ROOT = Path(__file__).resolve().parent.parent
RESULTS_DIR = ROOT / "results"

# Estilo visual limpio para memoria académica
plt.rcParams.update(
    {
        "font.size": 10,
        "axes.titlesize": 11,
        "axes.labelsize": 10,
        "axes.grid": True,
        "grid.alpha": 0.3,
        "grid.linestyle": "--",
        "axes.spines.top": False,
        "axes.spines.right": False,
        "figure.facecolor": "white",
    }
)

ETIQUETAS_CORTAS = {
    "case14": "case14",
    "case30": "case30",
    "case118": "case118",
    "case300": "case300",
    "case1354pegase": "1354pegase",
    "case2869pegase": "2869pegase",
}


def leer_csv(ruta: Path) -> list[dict[str, str]]:
    if not ruta.exists():
        raise FileNotFoundError(
            f"No se encuentra {ruta}. Ejecuta primero el binario C++ con --todo."
        )
    with ruta.open("r", encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def grafica_vulnerabilidad_n1(resumen: list[dict[str, str]]) -> None:
    nombres = [ETIQUETAS_CORTAS.get(r["caso"], r["caso"]) for r in resumen]
    pct_buses = [float(r["pct_buses_criticos"]) for r in resumen]
    pct_lineas = [float(r["pct_lineas_criticas"]) for r in resumen]
    redundancia = [float(r["factor_redundancia"]) for r in resumen]

    x = list(range(len(nombres)))
    ancho = 0.36

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.5, 4.4))

    b1 = ax1.bar(
        [i - ancho / 2 for i in x],
        pct_buses,
        width=ancho,
        color="#2c3e50",
        label="Buses críticos (%)",
    )
    b2 = ax1.bar(
        [i + ancho / 2 for i in x],
        pct_lineas,
        width=ancho,
        color="#c0392b",
        label="Líneas críticas (%)",
    )
    ax1.set_xticks(x)
    ax1.set_xticklabels(nombres, rotation=20, ha="right")
    ax1.set_ylabel("Porcentaje sobre el total (%)")
    ax1.set_title("(a) Elementos críticos ante fallo simple (N-1)")
    ax1.set_ylim(0, max(max(pct_buses), max(pct_lineas)) * 1.22)
    ax1.legend(frameon=True, fontsize=9)
    for barra in list(b1) + list(b2):
        h = barra.get_height()
        ax1.text(
            barra.get_x() + barra.get_width() / 2,
            h + 0.5,
            f"{h:.1f}%",
            ha="center",
            va="bottom",
            fontsize=7.2,
        )

    barras_red = ax2.bar(x, redundancia, width=0.55, color="#1f618d")
    ax2.axhline(
        1.0,
        color="#1e8449",
        linestyle="--",
        linewidth=1.5,
        label="Mínimo conexo (MST = 1,00)",
    )
    ax2.set_xticks(x)
    ax2.set_xticklabels(nombres, rotation=20, ha="right")
    ax2.set_ylabel("Factor de redundancia E / (V - 1)")
    ax2.set_title("(b) Redundancia respecto al árbol mínimo")
    ax2.set_ylim(0, max(redundancia) * 1.2)
    ax2.legend(frameon=True, fontsize=9)
    for barra in barras_red:
        h = barra.get_height()
        ax2.text(
            barra.get_x() + barra.get_width() / 2,
            h + 0.03,
            f"{h:.2f}",
            ha="center",
            va="bottom",
            fontsize=8,
        )

    fig.tight_layout()
    fig.savefig(RESULTS_DIR / "fig1_vulnerabilidad_n1.png", dpi=300)
    plt.close(fig)


def grafica_tiempos(resumen: list[dict[str, str]]) -> None:
    vs = [int(r["buses"]) for r in resumen]
    t_tarjan = [max(float(r["tiempo_tarjan_us"]), 0.01) for r in resumen]
    t_bfs_b = [max(float(r["tiempo_bfs_buses_us"]), 0.01) for r in resumen]
    t_bfs_l = [max(float(r["tiempo_bfs_lineas_us"]), 0.01) for r in resumen]
    t_dfs_l = [max(float(r["tiempo_dfs_lineas_us"]), 0.01) for r in resumen]
    t_prim = [max(float(r["tiempo_prim_us"]), 0.01) for r in resumen]
    t_kruskal = [max(float(r["tiempo_kruskal_us"]), 0.01) for r in resumen]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.5, 4.5))

    ax1.plot(vs, t_bfs_l, "o-", color="#c0392b", label="Líneas críticas (BFS)", linewidth=1.8)
    ax1.plot(vs, t_dfs_l, "s--", color="#e67e22", label="Líneas críticas (DFS)", linewidth=1.6)
    ax1.plot(vs, t_bfs_b, "^-.", color="#2980b9", label="Buses críticos (BFS fuerza bruta)", linewidth=1.8)
    ax1.plot(vs, t_tarjan, "D-", color="#1e8449", label="Buses críticos (Tarjan O(V+E))", linewidth=2.1)
    ax1.set_xscale("log")
    ax1.set_yscale("log")
    ax1.set_xticks(vs)
    ax1.set_xticklabels([str(v) for v in vs], rotation=30)
    ax1.minorticks_off()
    ax1.set_xlabel("Número de buses (V, escala log)")
    ax1.set_ylabel("Tiempo medio por ejecución (µs, escala log)")
    ax1.set_title("(a) Detección de elementos críticos (N-1)")
    ax1.legend(frameon=True, fontsize=8.3)

    ax2.plot(vs, t_prim, "o-", color="#2c3e50", label="Prim (cola de prioridad)", linewidth=2.0)
    ax2.plot(vs, t_kruskal, "s--", color="#16a085", label="Kruskal (Union-Find)", linewidth=2.0)
    ax2.set_xscale("log")
    ax2.set_yscale("log")
    ax2.set_xticks(vs)
    ax2.set_xticklabels([str(v) for v in vs], rotation=30)
    ax2.minorticks_off()
    ax2.set_xlabel("Número de buses (V, escala log)")
    ax2.set_ylabel("Tiempo medio por ejecución (µs, escala log)")
    ax2.set_title("(b) Árbol de expansión mínimo (MST)")
    ax2.legend(frameon=True, fontsize=9)

    fig.tight_layout()
    fig.savefig(RESULTS_DIR / "fig2_tiempos_algoritmos.png", dpi=300)
    plt.close(fig)


def graficas_fallos_acumulados(filas: list[dict[str, str]]) -> None:
    casos_panel = ["case118", "case300", "case1354pegase", "case2869pegase"]
    estilos = {
        "aleatorio": ("#2980b9", "o-", "Fallo aleatorio (media 30 rep.)"),
        "grado": ("#e67e22", "s--", "Dirigido: mayor grado"),
        "articulacion": ("#c0392b", "^-.", "Dirigido: articulación (Tarjan)"),
    }

    datos: dict[tuple[str, str], list[tuple[int, float, float]]] = {}
    for f in filas:
        clave = (f["caso"], f["estrategia"])
        datos.setdefault(clave, []).append(
            (int(f["porcentaje"]), float(f["componentes"]), float(f["lcc_relativa"]) * 100.0)
        )

    # Figura 3: LCC relativa (%)
    fig3, axes3 = plt.subplots(2, 2, figsize=(10.5, 7.2), sharex=True, sharey=True)
    for ax, caso in zip(axes3.flat, casos_panel):
        for est in ("aleatorio", "grado", "articulacion"):
            puntos = sorted(datos.get((caso, est), []), key=lambda p: p[0])
            if not puntos:
                continue
            color, fmt, etiqueta = estilos[est]
            ax.plot(
                [p[0] for p in puntos],
                [p[2] for p in puntos],
                fmt,
                color=color,
                label=etiqueta,
                markersize=3.8,
                linewidth=1.7,
                markevery=3,
            )
        ax.set_title(caso)
        ax.set_ylim(-3, 105)
        ax.set_xlim(0, 30)
    for ax in axes3[1, :]:
        ax.set_xlabel("Buses eliminados (%)")
    for ax in axes3[:, 0]:
        ax.set_ylabel("Tamaño componente mayor (%)")
    handles, labels = axes3[0, 0].get_legend_handles_labels()
    fig3.legend(handles, labels, loc="upper center", ncol=3, frameon=True, bbox_to_anchor=(0.5, 1.0))
    fig3.suptitle("Degradación de la componente principal (LCC) ante fallos múltiples", y=1.045, fontsize=12)
    fig3.tight_layout(rect=[0, 0, 1, 0.96])
    fig3.savefig(RESULTS_DIR / "fig3_fallos_acumulados_lcc.png", dpi=300, bbox_inches="tight")
    plt.close(fig3)

    # Figura 4: Número de componentes conexas
    fig4, axes4 = plt.subplots(2, 2, figsize=(10.5, 7.2), sharex=True)
    for ax, caso in zip(axes4.flat, casos_panel):
        for est in ("aleatorio", "grado", "articulacion"):
            puntos = sorted(datos.get((caso, est), []), key=lambda p: p[0])
            if not puntos:
                continue
            color, fmt, etiqueta = estilos[est]
            ax.plot(
                [p[0] for p in puntos],
                [p[1] for p in puntos],
                fmt,
                color=color,
                label=etiqueta,
                markersize=3.8,
                linewidth=1.7,
                markevery=3,
            )
        ax.set_title(caso)
        ax.set_xlim(0, 30)
    for ax in axes4[1, :]:
        ax.set_xlabel("Buses eliminados (%)")
    for ax in axes4[:, 0]:
        ax.set_ylabel("Componentes conexas (islas)")
    handles, labels = axes4[0, 0].get_legend_handles_labels()
    fig4.legend(handles, labels, loc="upper center", ncol=3, frameon=True, bbox_to_anchor=(0.5, 1.0))
    fig4.suptitle("Fragmentación de la red en componentes aisladas ante fallos múltiples", y=1.045, fontsize=12)
    fig4.tight_layout(rect=[0, 0, 1, 0.96])
    fig4.savefig(RESULTS_DIR / "fig4_fallos_acumulados_islas.png", dpi=300, bbox_inches="tight")
    plt.close(fig4)


def layout_fuerzas(n: int, pares_aristas: list[tuple[int, int]], semilla: int = 42, iteraciones: int = 400):
    """Posiciones 2D deterministas (Fruchterman-Reingold) solo para dibujar."""
    rng = random.Random(semilla)
    pos = [
        [
            math.cos(2 * math.pi * i / n) + rng.uniform(-0.08, 0.08),
            math.sin(2 * math.pi * i / n) + rng.uniform(-0.08, 0.08),
        ]
        for i in range(n)
    ]
    k = math.sqrt(4.0 / max(n, 1))
    t0 = 0.6

    for it in range(iteraciones):
        disp = [[0.0, 0.0] for _ in range(n)]
        # Repulsión entre todos los pares
        for i in range(n):
            xi, yi = pos[i]
            for j in range(i + 1, n):
                dx = xi - pos[j][0]
                dy = yi - pos[j][1]
                dist = math.hypot(dx, dy)
                if dist < 1e-4:
                    dx, dy, dist = 1e-4, 0.0, 1e-4
                fuerza = (k * k) / dist
                fx = (dx / dist) * fuerza
                fy = (dy / dist) * fuerza
                disp[i][0] += fx
                disp[i][1] += fy
                disp[j][0] -= fx
                disp[j][1] -= fy

        # Atracción a lo largo de las aristas
        for u, v in pares_aristas:
            dx = pos[u][0] - pos[v][0]
            dy = pos[u][1] - pos[v][1]
            dist = math.hypot(dx, dy)
            if dist < 1e-4:
                continue
            fuerza = (dist * dist) / k
            fx = (dx / dist) * fuerza
            fy = (dy / dist) * fuerza
            disp[u][0] -= fx
            disp[u][1] -= fy
            disp[v][0] += fx
            disp[v][1] += fy

        # Pequeña atracción al origen y enfriamiento
        temp = t0 * (1.0 - it / iteraciones)
        for i in range(n):
            disp[i][0] -= 0.08 * pos[i][0]
            disp[i][1] -= 0.08 * pos[i][1]
            mag = math.hypot(disp[i][0], disp[i][1])
            if mag > 1e-6:
                paso = min(mag, temp)
                pos[i][0] += (disp[i][0] / mag) * paso
                pos[i][1] += (disp[i][1] / mag) * paso

    return pos


def grafica_redes_pequenas() -> None:
    casos = ["case14", "case30"]
    fig, axes = plt.subplots(2, 2, figsize=(11.2, 9.6))

    for fila_idx, caso in enumerate(casos):
        buses = leer_csv(RESULTS_DIR / f"detalle_buses_{caso}.csv")
        lineas = leer_csv(RESULTS_DIR / f"detalle_lineas_{caso}.csv")

        id_a_idx = {int(b["bus_id"]): i for i, b in enumerate(buses)}
        pares = [(id_a_idx[int(l["bus_u"])], id_a_idx[int(l["bus_v"])]) for l in lineas]
        pos = layout_fuerzas(len(buses), pares, semilla=42 if caso == "case14" else 17)

        ax_crit = axes[fila_idx, 0]
        ax_mst = axes[fila_idx, 1]

        # Panel izquierdo: N-1 (buses y líneas críticas)
        for l, (u, v) in zip(lineas, pares):
            es_crit = int(l["critica"]) == 1
            ax_crit.plot(
                [pos[u][0], pos[v][0]],
                [pos[u][1], pos[v][1]],
                color="#c0392b" if es_crit else "#b2bec3",
                linewidth=2.6 if es_crit else 1.2,
                zorder=1 if not es_crit else 2,
            )

        # Panel derecho: MST vs líneas redundantes
        for l, (u, v) in zip(lineas, pares):
            en_mst = int(l["en_mst"]) == 1
            ax_mst.plot(
                [pos[u][0], pos[v][0]],
                [pos[u][1], pos[v][1]],
                color="#1e8449" if en_mst else "#b2bec3",
                linewidth=2.5 if en_mst else 1.1,
                linestyle="-" if en_mst else "--",
                zorder=2 if en_mst else 1,
            )

        tam_nodo = 240 if caso == "case14" else 155
        tam_txt = 7.2 if caso == "case14" else 5.8

        for i, b in enumerate(buses):
            x, y = pos[i]
            es_crit = int(b["critico"]) == 1
            es_gen = int(b["tipo"]) in (2, 3)

            ax_crit.scatter(
                [x],
                [y],
                s=tam_nodo,
                color="#e74c3c" if es_crit else ("#3498db" if es_gen else "#ecf0f1"),
                edgecolors="#1a252f",
                linewidths=1.2,
                zorder=3,
            )
            ax_crit.text(
                x,
                y,
                b["bus_id"],
                ha="center",
                va="center",
                fontsize=tam_txt,
                fontweight="bold" if es_crit else "normal",
                color="white" if (es_crit or es_gen) else "#1a252f",
                zorder=4,
            )

            ax_mst.scatter(
                [x],
                [y],
                s=tam_nodo,
                color="#3498db" if es_gen else "#ecf0f1",
                edgecolors="#1a252f",
                linewidths=1.1,
                zorder=3,
            )
            ax_mst.text(
                x,
                y,
                b["bus_id"],
                ha="center",
                va="center",
                fontsize=tam_txt,
                color="white" if es_gen else "#1a252f",
                zorder=4,
            )

        for ax in (ax_crit, ax_mst):
            ax.set_xticks([])
            ax.set_yticks([])
            ax.grid(False)
            for spine in ax.spines.values():
                spine.set_visible(True)
                spine.set_color("#dfe6e9")

        ax_crit.set_title(f"{caso}: elementos críticos (N-1)")
        ax_mst.set_title(f"{caso}: MST (Prim/Kruskal) vs. respaldo")

    leyenda_crit = [
        Line2D([0], [0], marker="o", color="w", markerfacecolor="#e74c3c", markeredgecolor="#1a252f", markersize=8, label="Bus crítico"),
        Line2D([0], [0], marker="o", color="w", markerfacecolor="#3498db", markeredgecolor="#1a252f", markersize=8, label="Generador / Ref."),
        Line2D([0], [0], marker="o", color="w", markerfacecolor="#ecf0f1", markeredgecolor="#1a252f", markersize=8, label="Bus carga"),
        Line2D([0], [0], color="#c0392b", lw=2.5, label="Línea crítica"),
    ]
    leyenda_mst = [
        Line2D([0], [0], color="#1e8449", lw=2.5, label="Línea en MST"),
        Line2D([0], [0], color="#b2bec3", lw=1.4, ls="--", label="Línea redundante"),
    ]
    axes[1, 0].legend(handles=leyenda_crit, loc="lower center", ncol=2, bbox_to_anchor=(0.5, -0.17), fontsize=8.5, frameon=True)
    axes[1, 1].legend(handles=leyenda_mst, loc="lower center", ncol=2, bbox_to_anchor=(0.5, -0.14), fontsize=8.5, frameon=True)

    fig.tight_layout(rect=[0, 0.05, 1, 1])
    fig.savefig(RESULTS_DIR / "fig5_grafos_pequenos.png", dpi=300, bbox_inches="tight")
    plt.close(fig)


def main() -> None:
    resumen = leer_csv(RESULTS_DIR / "resumen_redes.csv")
    fallos = leer_csv(RESULTS_DIR / "fallos_acumulados.csv")

    grafica_vulnerabilidad_n1(resumen)
    grafica_tiempos(resumen)
    graficas_fallos_acumulados(fallos)
    grafica_redes_pequenas()

    print("Verificaciones de exactitud registradas en resumen_redes.csv:")
    for r in resumen:
        print(
            f"  {r['caso']:<15} comp={r['comp_iniciales']} "
            f"| Tarjan==BFS: {r['coincide_tarjan_bfs']} "
            f"| Prim==Kruskal: {r['coincide_prim_kruskal']} "
            f"| Peor bus: {r['peor_bus_id']} ({r['peor_bus_aislados']} aisl.) "
            f"| Peor linea: ({r['peor_linea_u']}-{r['peor_linea_v']}, {r['peor_linea_aislados']} aisl.) "
            f"| Z_mst/Z_tot: {100.0 * float(r['impedancia_mst']) / float(r['impedancia_total']):.1f}%"
        )
    print(f"\n5 graficas PNG guardadas en: {RESULTS_DIR}")


if __name__ == "__main__":
    main()