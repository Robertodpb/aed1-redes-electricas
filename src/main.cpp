#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using Id = long long;

struct Bus {
    Id id;
    int tipo;  // 1 = carga (PQ), 2 = generador (PV), 3 = referencia, 4 = aislado
};

struct Linea {
    int id_linea;
    int u;
    int v;
    double impedancia;
    double r;
    double x;
};

struct AristaAdy {
    int destino;
    int id_linea;
    double impedancia;
};

struct ResultadoComponentes {
    int num_componentes;
    int tam_lcc;
};

struct ImpactoBus {
    int indice_bus;
    Id id_bus;
    int componentes;
    int tam_lcc;
    int buses_aislados;
};

struct ImpactoLinea {
    int id_linea;
    Id id_u;
    Id id_v;
    int componentes;
    int tam_lcc;
    int buses_aislados;
};

struct ResultadoMST {
    double peso_total;
    int num_aristas;
    std::vector<int> ids_aristas;
};

struct PuntoAtaque {
    int porcentaje;
    int buses_eliminados;
    double componentes;
    double lcc_relativa;
};

class UnionFind {
public:
    explicit UnionFind(int n) : padre_(n), rango_(n, 0) {
        for (int i = 0; i < n; ++i) {
            padre_[i] = i;
        }
    }

    int encontrar(int x) {
        while (padre_[x] != x) {
            padre_[x] = padre_[padre_[x]];
            x = padre_[x];
        }
        return x;
    }

    bool unir(int a, int b) {
        int ra = encontrar(a);
        int rb = encontrar(b);
        if (ra == rb) return false;
        if (rango_[ra] < rango_[rb]) std::swap(ra, rb);
        padre_[rb] = ra;
        if (rango_[ra] == rango_[rb]) ++rango_[ra];
        return true;
    }

private:
    std::vector<int> padre_;
    std::vector<int> rango_;
};

class Grafo {
public:
    explicit Grafo(const std::string& nombre_archivo) {
        std::ifstream archivo(nombre_archivo);
        if (!archivo) {
            throw std::runtime_error("No se puede abrir " + nombre_archivo +
                                     ". Ejecuta primero el script de descarga.");
        }

        int cantidad_buses = 0;
        if (!(archivo >> cantidad_buses) || cantidad_buses <= 0) {
            throw std::runtime_error("Número de buses no válido en " + nombre_archivo);
        }

        buses_.reserve(cantidad_buses);
        adyacencia_.resize(cantidad_buses);

        for (int i = 0; i < cantidad_buses; ++i) {
            Bus bus{};
            if (!(archivo >> bus.id >> bus.tipo)) {
                throw std::runtime_error("Error leyendo un bus en " + nombre_archivo);
            }
            indice_[bus.id] = i;
            buses_.push_back(bus);
        }

        int cantidad_lineas = 0;
        if (!(archivo >> cantidad_lineas) || cantidad_lineas < 0) {
            throw std::runtime_error("Número de líneas no válido en " + nombre_archivo);
        }

        lineas_.reserve(cantidad_lineas);
        for (int i = 0; i < cantidad_lineas; ++i) {
            Id id_u = 0;
            Id id_v = 0;
            double z = 0.0;
            double r = 0.0;
            double x = 0.0;
            if (!(archivo >> id_u >> id_v >> z >> r >> x)) {
                throw std::runtime_error("Error leyendo una línea en " + nombre_archivo);
            }
            if (!indice_.count(id_u) || !indice_.count(id_v)) continue;
            const int u = indice_.at(id_u);
            const int v = indice_.at(id_v);
            if (u == v) continue;

            const int id_linea = static_cast<int>(lineas_.size());
            lineas_.push_back({id_linea, u, v, z, r, x});
            adyacencia_[u].push_back({v, id_linea, z});
            adyacencia_[v].push_back({u, id_linea, z});
        }
    }

    int num_buses() const { return static_cast<int>(buses_.size()); }
    int num_lineas() const { return static_cast<int>(lineas_.size()); }
    const Bus& bus(int idx) const { return buses_[idx]; }
    const Linea& linea(int idx) const { return lineas_[idx]; }

    double grado_medio() const {
        if (buses_.empty()) return 0.0;
        return (2.0 * static_cast<double>(lineas_.size())) /
               static_cast<double>(buses_.size());
    }

    double impedancia_total() const {
        double suma = 0.0;
        for (const auto& l : lineas_) {
            suma += l.impedancia;
        }
        return suma;
    }

    int contar_pares_paralelos() const {
        std::vector<std::pair<int, int>> pares;
        pares.reserve(lineas_.size());
        for (const auto& l : lineas_) {
            pares.emplace_back(std::min(l.u, l.v), std::max(l.u, l.v));
        }
        std::sort(pares.begin(), pares.end());
        int paralelos = 0;
        std::size_t i = 0;
        while (i < pares.size()) {
            std::size_t j = i + 1;
            while (j < pares.size() && pares[j] == pares[i]) ++j;
            if (j - i > 1) ++paralelos;
            i = j;
        }
        return paralelos;
    }

    // BFS para componentes conexas (permitiendo omitir un bus o una línea concreta).
    ResultadoComponentes componentes_bfs(int bus_bloqueado = -1,
                                         int linea_bloqueada = -1) const {
        const int n = num_buses();
        std::vector<char> visitado(n, 0);
        std::queue<int> cola;
        int num_comp = 0;
        int max_tam = 0;

        for (int inicio = 0; inicio < n; ++inicio) {
            if (inicio == bus_bloqueado || visitado[inicio]) continue;
            ++num_comp;
            int tam = 0;
            visitado[inicio] = 1;
            cola.push(inicio);

            while (!cola.empty()) {
                const int actual = cola.front();
                cola.pop();
                ++tam;
                for (const auto& ar : adyacencia_[actual]) {
                    if (ar.id_linea == linea_bloqueada) continue;
                    if (ar.destino == bus_bloqueado || visitado[ar.destino]) continue;
                    visitado[ar.destino] = 1;
                    cola.push(ar.destino);
                }
            }
            if (tam > max_tam) max_tam = tam;
        }
        return {num_comp, max_tam};
    }

    // DFS iterativo para componentes conexas (permite comparar frente a BFS).
    ResultadoComponentes componentes_dfs(int bus_bloqueado = -1,
                                         int linea_bloqueada = -1) const {
        const int n = num_buses();
        std::vector<char> visitado(n, 0);
        std::vector<int> pila;
        pila.reserve(n);
        int num_comp = 0;
        int max_tam = 0;

        for (int inicio = 0; inicio < n; ++inicio) {
            if (inicio == bus_bloqueado || visitado[inicio]) continue;
            ++num_comp;
            int tam = 0;
            visitado[inicio] = 1;
            pila.push_back(inicio);

            while (!pila.empty()) {
                const int actual = pila.back();
                pila.pop_back();
                ++tam;
                for (const auto& ar : adyacencia_[actual]) {
                    if (ar.id_linea == linea_bloqueada) continue;
                    if (ar.destino == bus_bloqueado || visitado[ar.destino]) continue;
                    visitado[ar.destino] = 1;
                    pila.push_back(ar.destino);
                }
            }
            if (tam > max_tam) max_tam = tam;
        }
        return {num_comp, max_tam};
    }

    // BFS para componentes conexas con un conjunto arbitrario de buses eliminados.
    ResultadoComponentes componentes_con_mascara(const std::vector<char>& eliminado) const {
        const int n = num_buses();
        std::vector<char> visitado(n, 0);
        std::queue<int> cola;
        int num_comp = 0;
        int max_tam = 0;

        for (int inicio = 0; inicio < n; ++inicio) {
            if (eliminado[inicio] || visitado[inicio]) continue;
            ++num_comp;
            int tam = 0;
            visitado[inicio] = 1;
            cola.push(inicio);

            while (!cola.empty()) {
                const int actual = cola.front();
                cola.pop();
                ++tam;
                for (const auto& ar : adyacencia_[actual]) {
                    if (eliminado[ar.destino] || visitado[ar.destino]) continue;
                    visitado[ar.destino] = 1;
                    cola.push(ar.destino);
                }
            }
            if (tam > max_tam) max_tam = tam;
        }
        return {num_comp, max_tam};
    }

    // Algoritmo de Tarjan para puntos de articulación en O(V + E).
    // Respeta líneas paralelas usando el id de la arista padre.
    std::vector<int> puntos_articulacion_tarjan(const std::vector<char>& eliminado) const {
        const int n = num_buses();
        std::vector<int> disc(n, 0);
        std::vector<int> low(n, 0);
        std::vector<char> es_art(n, 0);
        int tiempo = 0;

        for (int i = 0; i < n; ++i) {
            if (!eliminado[i] && disc[i] == 0) {
                dfs_tarjan(i, -1, eliminado, disc, low, es_art, tiempo);
            }
        }

        std::vector<int> resultado;
        for (int i = 0; i < n; ++i) {
            if (es_art[i]) resultado.push_back(i);
        }
        return resultado;
    }

    std::vector<int> puntos_articulacion_tarjan() const {
        const std::vector<char> ninguno(num_buses(), 0);
        return puntos_articulacion_tarjan(ninguno);
    }

    // Fuerza bruta con BFS para puntos de articulación en O(V * (V + E)).
    std::vector<int> puntos_articulacion_bfs(int comp_iniciales) const {
        const int n = num_buses();
        std::vector<int> criticos;
        for (int u = 0; u < n; ++u) {
            const auto res = componentes_bfs(u, -1);
            if (res.num_componentes > comp_iniciales) {
                criticos.push_back(u);
            }
        }
        return criticos;
    }

    // Problema 1: Líneas críticas probando fallo individual con BFS o DFS.
    std::vector<ImpactoLinea> analizar_lineas_criticas(int comp_iniciales,
                                                       bool usar_dfs = false) const {
        const int n = num_buses();
        std::vector<ImpactoLinea> criticas;
        for (const auto& l : lineas_) {
            const auto res = usar_dfs ? componentes_dfs(-1, l.id_linea)
                                      : componentes_bfs(-1, l.id_linea);
            if (res.num_componentes > comp_iniciales) {
                criticas.push_back({
                    l.id_linea,
                    buses_[l.u].id,
                    buses_[l.v].id,
                    res.num_componentes,
                    res.tam_lcc,
                    n - res.tam_lcc,
                });
            }
        }
        return criticas;
    }

    // Evalúa el impacto exacto de la caída de cada bus crítico.
    std::vector<ImpactoBus> evaluar_impacto_buses(const std::vector<int>& buses_criticos) const {
        const int n = num_buses();
        std::vector<ImpactoBus> impactos;
        impactos.reserve(buses_criticos.size());
        for (int u : buses_criticos) {
            const auto res = componentes_bfs(u, -1);
            impactos.push_back({
                u,
                buses_[u].id,
                res.num_componentes,
                res.tam_lcc,
                (n - 1) - res.tam_lcc,
            });
        }
        return impactos;
    }

    // Problema 4: Árbol de expansión mínimo con Prim (cola de prioridad, O(E log V)).
    ResultadoMST mst_prim() const {
        struct EstadoPrim {
            double peso;
            int id_linea;
            int destino;
            bool operator>(const EstadoPrim& otro) const {
                if (peso != otro.peso) return peso > otro.peso;
                return id_linea > otro.id_linea;
            }
        };

        const int n = num_buses();
        std::vector<char> en_mst(n, 0);
        std::priority_queue<EstadoPrim, std::vector<EstadoPrim>, std::greater<EstadoPrim>> cola;
        ResultadoMST res{0.0, 0, {}};
        res.ids_aristas.reserve(n > 0 ? static_cast<std::size_t>(n - 1) : 0);

        for (int inicio = 0; inicio < n; ++inicio) {
            if (en_mst[inicio]) continue;
            en_mst[inicio] = 1;
            for (const auto& ar : adyacencia_[inicio]) {
                if (!en_mst[ar.destino]) {
                    cola.push({ar.impedancia, ar.id_linea, ar.destino});
                }
            }
            while (!cola.empty()) {
                const EstadoPrim actual = cola.top();
                cola.pop();
                if (en_mst[actual.destino]) continue;
                en_mst[actual.destino] = 1;
                res.peso_total += actual.peso;
                ++res.num_aristas;
                res.ids_aristas.push_back(actual.id_linea);
                for (const auto& ar : adyacencia_[actual.destino]) {
                    if (!en_mst[ar.destino]) {
                        cola.push({ar.impedancia, ar.id_linea, ar.destino});
                    }
                }
            }
        }
        return res;
    }

    // Problema 4: Árbol de expansión mínimo con Kruskal (Union-Find, O(E log E)).
    ResultadoMST mst_kruskal() const {
        const int n = num_buses();
        std::vector<int> orden(lineas_.size());
        for (std::size_t i = 0; i < lineas_.size(); ++i) {
            orden[i] = static_cast<int>(i);
        }
        std::sort(orden.begin(), orden.end(), [this](int a, int b) {
            if (lineas_[a].impedancia != lineas_[b].impedancia) {
                return lineas_[a].impedancia < lineas_[b].impedancia;
            }
            return lineas_[a].id_linea < lineas_[b].id_linea;
        });

        UnionFind uf(n);
        ResultadoMST res{0.0, 0, {}};
        res.ids_aristas.reserve(n > 0 ? static_cast<std::size_t>(n - 1) : 0);

        for (int idx : orden) {
            const auto& l = lineas_[idx];
            if (uf.unir(l.u, l.v)) {
                res.peso_total += l.impedancia;
                ++res.num_aristas;
                res.ids_aristas.push_back(l.id_linea);
                if (res.num_aristas == n - 1) break;
            }
        }
        return res;
    }

    // Problema 2: Simulación de fallos múltiples (0% a 30% de buses eliminados).
    // Estrategias: "aleatorio", "grado" y "articulacion".
    std::vector<PuntoAtaque> simular_fallos_acumulados(const std::string& estrategia,
                                                       int max_pct = 30,
                                                       int repeticiones = 30,
                                                       std::uint32_t semilla = 42) const {
        const int n = num_buses();
        std::vector<PuntoAtaque> curva;
        curva.reserve(static_cast<std::size_t>(max_pct + 1));

        if (estrategia == "aleatorio") {
            std::vector<double> sum_comp(static_cast<std::size_t>(max_pct + 1), 0.0);
            std::vector<double> sum_lcc(static_cast<std::size_t>(max_pct + 1), 0.0);
            std::vector<int> orden(n);

            for (int rep = 0; rep < repeticiones; ++rep) {
                for (int i = 0; i < n; ++i) orden[i] = i;
                std::mt19937 rng(semilla + static_cast<std::uint32_t>(rep) * 1009U);
                // Barajado Fisher-Yates determinista e independiente del compilador.
                for (int i = n - 1; i > 0; --i) {
                    const int j = static_cast<int>(rng() % static_cast<std::uint32_t>(i + 1));
                    std::swap(orden[i], orden[j]);
                }

                std::vector<char> eliminado(n, 0);
                int quitados = 0;
                for (int p = 0; p <= max_pct; ++p) {
                    const int objetivo = (n * p) / 100;
                    while (quitados < objetivo) {
                        eliminado[orden[quitados]] = 1;
                        ++quitados;
                    }
                    const auto res = componentes_con_mascara(eliminado);
                    sum_comp[p] += static_cast<double>(res.num_componentes);
                    sum_lcc[p] += static_cast<double>(res.tam_lcc) / static_cast<double>(n);
                }
            }

            for (int p = 0; p <= max_pct; ++p) {
                curva.push_back({
                    p,
                    (n * p) / 100,
                    sum_comp[p] / static_cast<double>(repeticiones),
                    sum_lcc[p] / static_cast<double>(repeticiones),
                });
            }
            return curva;
        }

        // Estrategias dirigidas adaptativas: "grado" o "articulacion".
        std::vector<char> eliminado(n, 0);
        std::vector<int> grado_actual(n, 0);
        for (int i = 0; i < n; ++i) {
            grado_actual[i] = static_cast<int>(adyacencia_[i].size());
        }

        int quitados = 0;
        for (int p = 0; p <= max_pct; ++p) {
            const int objetivo = (n * p) / 100;
            while (quitados < objetivo) {
                int elegido = -1;

                if (estrategia == "articulacion") {
                    const auto arts = puntos_articulacion_tarjan(eliminado);
                    int mejor_grado = -1;
                    for (int u : arts) {
                        if (grado_actual[u] > mejor_grado) {
                            mejor_grado = grado_actual[u];
                            elegido = u;
                        }
                    }
                }

                if (elegido == -1) {
                    int mejor_grado = -1;
                    for (int u = 0; u < n; ++u) {
                        if (!eliminado[u] && grado_actual[u] > mejor_grado) {
                            mejor_grado = grado_actual[u];
                            elegido = u;
                        }
                    }
                }

                if (elegido == -1) break;
                eliminado[elegido] = 1;
                grado_actual[elegido] = 0;
                for (const auto& ar : adyacencia_[elegido]) {
                    if (!eliminado[ar.destino]) {
                        --grado_actual[ar.destino];
                    }
                }
                ++quitados;
            }

            const auto res = componentes_con_mascara(eliminado);
            curva.push_back({
                p,
                quitados,
                static_cast<double>(res.num_componentes),
                static_cast<double>(res.tam_lcc) / static_cast<double>(n),
            });
        }
        return curva;
    }

private:
    void dfs_tarjan(int u, int arista_padre, const std::vector<char>& eliminado,
                    std::vector<int>& disc, std::vector<int>& low,
                    std::vector<char>& es_art, int& tiempo) const {
        disc[u] = low[u] = ++tiempo;
        int hijos = 0;

        for (const auto& ar : adyacencia_[u]) {
            const int v = ar.destino;
            if (eliminado[v] || ar.id_linea == arista_padre) continue;

            if (disc[v] == 0) {
                ++hijos;
                dfs_tarjan(v, ar.id_linea, eliminado, disc, low, es_art, tiempo);
                low[u] = std::min(low[u], low[v]);
                if (arista_padre != -1 && low[v] >= disc[u]) {
                    es_art[u] = 1;
                }
            } else {
                low[u] = std::min(low[u], disc[v]);
            }
        }

        if (arista_padre == -1 && hijos > 1) {
            es_art[u] = 1;
        }
    }

    std::vector<Bus> buses_;
    std::vector<Linea> lineas_;
    std::vector<std::vector<AristaAdy>> adyacencia_;
    std::unordered_map<Id, int> indice_;
};

template <typename Funcion>
double medir_microsegundos(Funcion&& fn, int repeticiones) {
    const auto inicio = std::chrono::steady_clock::now();
    for (int i = 0; i < repeticiones; ++i) {
        fn();
    }
    const auto fin = std::chrono::steady_clock::now();
    const double total_us =
        std::chrono::duration<double, std::micro>(fin - inicio).count();
    return total_us / static_cast<double>(repeticiones);
}

void exportar_detalle_visual(const Grafo& g, const std::string& nombre_caso,
                             const std::vector<int>& buses_criticos,
                             const std::vector<ImpactoLinea>& lineas_criticas,
                             const ResultadoMST& mst, const std::string& dir_resultados) {
    std::vector<char> es_bus_crit(g.num_buses(), 0);
    for (int u : buses_criticos) es_bus_crit[u] = 1;

    std::vector<char> es_lin_crit(g.num_lineas(), 0);
    for (const auto& l : lineas_criticas) es_lin_crit[l.id_linea] = 1;

    std::vector<char> es_en_mst(g.num_lineas(), 0);
    for (int id_l : mst.ids_aristas) es_en_mst[id_l] = 1;

    std::ofstream fb(dir_resultados + "/detalle_buses_" + nombre_caso + ".csv");
    if (fb) {
        fb << "bus_id,tipo,critico\n";
        for (int i = 0; i < g.num_buses(); ++i) {
            fb << g.bus(i).id << ',' << g.bus(i).tipo << ','
               << static_cast<int>(es_bus_crit[i]) << '\n';
        }
    }

    std::ofstream fl(dir_resultados + "/detalle_lineas_" + nombre_caso + ".csv");
    if (fl) {
        fl << "id_linea,bus_u,bus_v,impedancia,critica,en_mst\n";
        fl << std::fixed << std::setprecision(6);
        for (int i = 0; i < g.num_lineas(); ++i) {
            const auto& l = g.linea(i);
            fl << l.id_linea << ',' << g.bus(l.u).id << ',' << g.bus(l.v).id << ','
               << l.impedancia << ',' << static_cast<int>(es_lin_crit[i]) << ','
               << static_cast<int>(es_en_mst[i]) << '\n';
        }
    }
}

void imprimir_resumen_caso(const std::string& nombre_fichero) {
    const Grafo g(nombre_fichero);
    const auto base = g.componentes_bfs();
    const auto crit_buses = g.puntos_articulacion_tarjan();
    const auto crit_buses_bfs = g.puntos_articulacion_bfs(base.num_componentes);
    const auto impactos_b = g.evaluar_impacto_buses(crit_buses);
    const auto crit_lineas = g.analizar_lineas_criticas(base.num_componentes, false);
    const auto mst_p = g.mst_prim();
    const auto mst_k = g.mst_kruskal();

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "=== Resumen de " << nombre_fichero << " ===\n";
    std::cout << "Buses (V): " << g.num_buses()
              << " | Lineas activas (E): " << g.num_lineas()
              << " | Pares paralelos: " << g.contar_pares_paralelos() << '\n';
    std::cout << "Grado medio: " << g.grado_medio()
              << " | Componentes iniciales: " << base.num_componentes << '\n';
    std::cout << "Buses criticos (Tarjan): " << crit_buses.size()
              << " (" << (100.0 * crit_buses.size() / g.num_buses()) << "%)"
              << " | Coincide con BFS fuerza bruta: "
              << (crit_buses == crit_buses_bfs ? "SI" : "NO") << '\n';
    if (!impactos_b.empty()) {
        const auto peor = *std::max_element(
            impactos_b.begin(), impactos_b.end(),
            [](const ImpactoBus& a, const ImpactoBus& b) {
                return a.buses_aislados < b.buses_aislados;
            });
        std::cout << "  Peor bus critico: Bus " << peor.id_bus
                  << " -> " << peor.componentes << " componentes, "
                  << peor.buses_aislados << " buses aislados de la red principal\n";
    }
    std::cout << "Lineas criticas (BFS): " << crit_lineas.size()
              << " (" << (100.0 * crit_lineas.size() / g.num_lineas()) << "%)\n";
    if (!crit_lineas.empty()) {
        const auto peor = *std::max_element(
            crit_lineas.begin(), crit_lineas.end(),
            [](const ImpactoLinea& a, const ImpactoLinea& b) {
                return a.buses_aislados < b.buses_aislados;
            });
        std::cout << "  Peor linea critica: (" << peor.id_u << " - " << peor.id_v
                  << ") -> " << peor.buses_aislados << " buses aislados\n";
    }
    std::cout << "MST Prim: " << mst_p.num_aristas << " aristas, impedancia = "
              << mst_p.peso_total << '\n';
    std::cout << "MST Kruskal: " << mst_k.num_aristas << " aristas, impedancia = "
              << mst_k.peso_total
              << " | Coinciden: "
              << (std::fabs(mst_p.peso_total - mst_k.peso_total) < 1e-6 ? "SI" : "NO")
              << '\n';
    const double factor_red =
        mst_p.num_aristas > 0
            ? static_cast<double>(g.num_lineas()) / static_cast<double>(mst_p.num_aristas)
            : 0.0;
    std::cout << "Factor de redundancia E / (V-1): " << factor_red
              << " | Impedancia total red: " << g.impedancia_total() << '\n';
}

void ejecutar_bateria_completa(const std::string& dir_datos,
                               const std::string& dir_resultados) {
    const std::vector<std::string> casos = {
        "case14",
        "case30",
        "case118",
        "case300",
        "case1354pegase",
        "case2869pegase",
    };

    std::ofstream f_resumen(dir_resultados + "/resumen_redes.csv");
    if (!f_resumen) {
        throw std::runtime_error("No se puede crear " + dir_resultados + "/resumen_redes.csv");
    }
    f_resumen << "caso,buses,lineas,pares_paralelos,grado_medio,comp_iniciales,"
                 "buses_criticos,pct_buses_criticos,peor_bus_id,peor_bus_aislados,"
                 "lineas_criticas,pct_lineas_criticas,peor_linea_u,peor_linea_v,"
                 "peor_linea_aislados,aristas_mst,factor_redundancia,"
                 "impedancia_total,impedancia_mst,coincide_tarjan_bfs,coincide_prim_kruskal,"
                 "tiempo_tarjan_us,tiempo_bfs_buses_us,tiempo_bfs_lineas_us,"
                 "tiempo_dfs_lineas_us,tiempo_prim_us,tiempo_kruskal_us\n";

    std::ofstream f_ataques(dir_resultados + "/fallos_acumulados.csv");
    if (!f_ataques) {
        throw std::runtime_error("No se puede crear " + dir_resultados +
                                 "/fallos_acumulados.csv");
    }
    f_ataques << "caso,estrategia,porcentaje,buses_eliminados,componentes,lcc_relativa\n";

    std::cout << "Ejecutando experimentos reproducibles sobre los 6 casos de MATPOWER...\n\n";
    std::cout << std::left << std::setw(16) << "Caso"
              << std::right << std::setw(6) << "V"
              << std::setw(7) << "E"
              << std::setw(10) << "BusCrit"
              << std::setw(10) << "LinCrit"
              << std::setw(9) << "Redund."
              << std::setw(11) << "Tarjan(us)"
              << std::setw(12) << "BFSbus(us)"
              << std::setw(10) << "Prim(us)"
              << std::setw(11) << "Krusk(us)" << '\n';
    std::cout << std::string(102, '-') << '\n';

    for (const auto& caso : casos) {
        const Grafo g(dir_datos + "/" + caso + ".graph");
        const auto base = g.componentes_bfs();

        // 1. Puntos de articulación: Tarjan vs fuerza bruta BFS
        const auto crit_tarjan = g.puntos_articulacion_tarjan();
        const auto crit_bfs = g.puntos_articulacion_bfs(base.num_componentes);
        const bool ok_tarjan = (crit_tarjan == crit_bfs);
        const auto impactos_b = g.evaluar_impacto_buses(crit_tarjan);

        Id peor_bus_id = -1;
        int peor_bus_aislados = 0;
        for (const auto& imp : impactos_b) {
            if (imp.buses_aislados > peor_bus_aislados) {
                peor_bus_aislados = imp.buses_aislados;
                peor_bus_id = imp.id_bus;
            }
        }

        // 2. Líneas críticas: BFS vs DFS
        const auto crit_lin_bfs = g.analizar_lineas_criticas(base.num_componentes, false);
        const auto crit_lin_dfs = g.analizar_lineas_criticas(base.num_componentes, true);
        if (crit_lin_bfs.size() != crit_lin_dfs.size()) {
            throw std::runtime_error("Discrepancia entre BFS y DFS en " + caso);
        }

        Id peor_lin_u = -1;
        Id peor_lin_v = -1;
        int peor_lin_aislados = 0;
        for (const auto& imp : crit_lin_bfs) {
            if (imp.buses_aislados > peor_lin_aislados) {
                peor_lin_aislados = imp.buses_aislados;
                peor_lin_u = imp.id_u;
                peor_lin_v = imp.id_v;
            }
        }

        // 3. Árbol de expansión mínimo: Prim vs Kruskal
        const auto mst_p = g.mst_prim();
        const auto mst_k = g.mst_kruskal();
        const bool ok_mst = (mst_p.num_aristas == mst_k.num_aristas) &&
                            (std::fabs(mst_p.peso_total - mst_k.peso_total) < 1e-6);

        // 4. Medición de tiempos en microsegundos
        const int reps_rapido = (g.num_buses() < 500) ? 300 : 40;
        const int reps_lento = (g.num_buses() < 200) ? 20 : 2;

        volatile std::size_t sumidero = 0;
        const double t_tarjan = medir_microsegundos(
            [&]() { sumidero += g.puntos_articulacion_tarjan().size(); }, reps_rapido);
        const double t_bfs_buses = medir_microsegundos(
            [&]() { sumidero += g.puntos_articulacion_bfs(base.num_componentes).size(); },
            reps_lento);
        const double t_bfs_lineas = medir_microsegundos(
            [&]() { sumidero += g.analizar_lineas_criticas(base.num_componentes, false).size(); },
            reps_lento);
        const double t_dfs_lineas = medir_microsegundos(
            [&]() { sumidero += g.analizar_lineas_criticas(base.num_componentes, true).size(); },
            reps_lento);
        const double t_prim = medir_microsegundos(
            [&]() { sumidero += static_cast<std::size_t>(g.mst_prim().num_aristas); },
            reps_rapido);
        const double t_kruskal = medir_microsegundos(
            [&]() { sumidero += static_cast<std::size_t>(g.mst_kruskal().num_aristas); },
            reps_rapido);
        (void)sumidero;

        const double pct_buses = 100.0 * static_cast<double>(crit_tarjan.size()) /
                                 static_cast<double>(g.num_buses());
        const double pct_lineas = 100.0 * static_cast<double>(crit_lin_bfs.size()) /
                                  static_cast<double>(g.num_lineas());
        const double factor_red =
            mst_p.num_aristas > 0
                ? static_cast<double>(g.num_lineas()) / static_cast<double>(mst_p.num_aristas)
                : 0.0;

        f_resumen << std::fixed << std::setprecision(4)
                  << caso << ',' << g.num_buses() << ',' << g.num_lineas() << ','
                  << g.contar_pares_paralelos() << ',' << g.grado_medio() << ','
                  << base.num_componentes << ',' << crit_tarjan.size() << ','
                  << pct_buses << ',' << peor_bus_id << ',' << peor_bus_aislados << ','
                  << crit_lin_bfs.size() << ',' << pct_lineas << ','
                  << peor_lin_u << ',' << peor_lin_v << ',' << peor_lin_aislados << ','
                  << mst_p.num_aristas << ',' << factor_red << ','
                  << g.impedancia_total() << ',' << mst_p.peso_total << ','
                  << (ok_tarjan ? 1 : 0) << ',' << (ok_mst ? 1 : 0) << ','
                  << std::setprecision(2)
                  << t_tarjan << ',' << t_bfs_buses << ',' << t_bfs_lineas << ','
                  << t_dfs_lineas << ',' << t_prim << ',' << t_kruskal << '\n';

        std::cout << std::left << std::setw(16) << caso
                  << std::right << std::setw(6) << g.num_buses()
                  << std::setw(7) << g.num_lineas()
                  << std::setw(10) << crit_tarjan.size()
                  << std::setw(10) << crit_lin_bfs.size()
                  << std::fixed << std::setprecision(2)
                  << std::setw(9) << factor_red
                  << std::setw(11) << t_tarjan
                  << std::setw(12) << t_bfs_buses
                  << std::setw(10) << t_prim
                  << std::setw(11) << t_kruskal << '\n';

        // 5. Simulación de fallos múltiples (0% a 30%)
        const std::vector<std::string> estrategias = {"aleatorio", "grado", "articulacion"};
        for (const auto& est : estrategias) {
            const auto curva = g.simular_fallos_acumulados(est, 30, 30, 42);
            for (const auto& pt : curva) {
                f_ataques << caso << ',' << est << ',' << pt.porcentaje << ','
                          << pt.buses_eliminados << ','
                          << std::fixed << std::setprecision(4)
                          << pt.componentes << ',' << pt.lcc_relativa << '\n';
            }
        }

        // 6. Exportar detalle para dibujar el grafo de los casos pequeños
        if (caso == "case14" || caso == "case30") {
            exportar_detalle_visual(g, caso, crit_tarjan, crit_lin_bfs, mst_p, dir_resultados);
        }
    }

    std::cout << "\nResultados guardados en " << dir_resultados << "/resumen_redes.csv y "
              << dir_resultados << "/fallos_acumulados.csv\n";
}

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--ayuda") {
        std::cout << "Uso:\n"
                     "  ./redes FICHERO.graph               Analiza un caso individual\n"
                     "  ./redes --todo DIR_DATOS DIR_RES    Ejecuta toda la bateria experimental\n"
                     "Ejemplo:\n"
                     "  ./redes data/case14.graph\n"
                     "  ./redes --todo data results\n";
        return 0;
    }

    try {
        if (argc == 2) {
            imprimir_resumen_caso(argv[1]);
            return 0;
        }
        if (argc == 4 && std::string(argv[1]) == "--todo") {
            ejecutar_bateria_completa(argv[2], argv[3]);
            return 0;
        }
        std::cerr << "Argumentos incorrectos. Usa --ayuda para ver el uso.\n";
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}