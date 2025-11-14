#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <utility>
#include <string>

// --- INCLUDES NECESARIOS para FW-BW ---
#include <queue>          // Para el BFS
#include <unordered_set>  // Para los conjuntos FW, BW, SCC
#include <chrono>         // Para el perfilado (Avance 2)
#include <iomanip>        // Para std::setprecision (imprimir tiempos)

using namespace std;
namespace fs = std::filesystem;

// --- Alias para claridad ---
using Grafo = std::vector<std::vector<int>>;
using ConjuntoNodos = std::unordered_set<int>;
// Alias para el reloj de alta resolución
using Clock = std::chrono::high_resolution_clock;


// ===================================================================
//
// struct FW_BW: Versión con Cronómetros (Avance 2)
//
// ===================================================================
struct FW_BW {
    int n;
    Grafo G;  // Grafo Original
    Grafo GT; // Grafo Transpuesto
    
    std::vector<ConjuntoNodos> sccs;

    // --- Miembros para Perfilado ---
    double time_total_run = 0.0;
    double time_transponer = 0.0;
    double time_bfs_fw = 0.0;
    double time_bfs_bw = 0.0;
    double time_interseccion = 0.0;
    double time_overhead = 0.0;

    explicit FW_BW(int n) : n(n), G(n), GT(n) {}

    void add_edge(int u, int v) {
        G[u].push_back(v);
    }

private:
    /**
     * @brief Algoritmo 3 (interno): Llena GT a partir de G
     */
    void transponer_G() {
        auto t1 = Clock::now(); // [ CRONÓMETRO 1: INICIO ]
        
        for (int v = 0; v < n; ++v) {
            for (int w : G[v]) {
                GT[w].push_back(v);
            }
        }
        
        auto t2 = Clock::now(); // [ CRONÓMETRO 1: FIN ]
        time_transponer = std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(t2 - t1).count();
    }

    /**
     * @brief Algoritmo 2 (interno): BFS
     * @param grafo El grafo (G o GT) sobre el cual buscar
     * @param nodoInicio El nodo pivote
     * @param is_fw Flag para saber a qué cronómetro acumular
     */
    ConjuntoNodos BFS(const Grafo& grafo, int nodoInicio, bool is_fw) {
        auto t1 = Clock::now(); // [ CRONÓMETRO 2 o 3: INICIO ]
        
        ConjuntoNodos nodosAlcanzados;
        std::vector<bool> visitados(n, false);
        std::queue<int> cola;

        cola.push(nodoInicio);
        visitados[nodoInicio] = true;
        nodosAlcanzados.insert(nodoInicio);

        while (!cola.empty()) {
            int v = cola.front();
            cola.pop();
            for (int w : grafo[v]) {
                if (!visitados[w]) {
                    visitados[w] = true;
                    nodosAlcanzados.insert(w);
                    cola.push(w);
                }
            }
        }
        
        auto t2 = Clock::now(); // [ CRONÓMETRO 2 o 3: FIN ]
        double duracion_ms = std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(t2 - t1).count();

        // Acumula al cronómetro correcto
        if (is_fw) {
            time_bfs_fw += duracion_ms;
        } else {
            time_bfs_bw += duracion_ms;
        }

        return nodosAlcanzados;
    }

    /**
     * @brief Intersección de dos conjuntos
     */
    ConjuntoNodos interseccion(const ConjuntoNodos& A, const ConjuntoNodos& B) {
        auto t1 = Clock::now(); // [ CRONÓMETRO 4: INICIO ]
        
        ConjuntoNodos resultado;
        if (A.size() < B.size()) {
            for (int nodo : A) {
                if (B.count(nodo)) {
                    resultado.insert(nodo);
                }
            }
        } else {
            for (int nodo : B) {
                if (A.count(nodo)) {
                    resultado.insert(nodo);
                }
            }
        }
        
        auto t2 = Clock::now(); // [ CRONÓMETRO 4: FIN ]
        time_interseccion += std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(t2 - t1).count();
        return resultado;
    }

public:
    /**
     * @brief Algoritmo 1: Ejecuta el proceso FW-BW
     * @return Const ref a la lista de SCCs encontradas
     */
    const std::vector<ConjuntoNodos>& run() {
        auto t1_total = Clock::now(); // [ CRONÓMETRO 0: INICIO ]
        
        sccs.clear();
        std::vector<bool> nodosProcesados(n, false);

        // 1. Transponer (Cronómetro 1)
        transponer_G(); 

        // 2. Bucle principal
        for (int v = 0; v < n; ++v) {
            if (nodosProcesados[v]) {
                continue;
            }
            
            // 3. Pasos FW, BW, Intersect (Cronómetros 2, 3, 4)
            ConjuntoNodos FW = BFS(G, v, true);
            ConjuntoNodos BW = BFS(GT, v, false);
            ConjuntoNodos nuevaSCC = interseccion(FW, BW); 

            // 4. Guardar y marcar
            for (int nodo : nuevaSCC) {
                nodosProcesados[nodo] = true;
            }
            sccs.push_back(std::move(nuevaSCC)); 
        }
        
        auto t2_total = Clock::now(); // [ CRONÓMETRO 0: FIN ]
        time_total_run = std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(t2_total - t1_total).count();

        // Calcular tiempo no medido (overhead)
        double tiempo_medido = time_transponer + time_bfs_fw + time_bfs_bw + time_interseccion;
        time_overhead = time_total_run - tiempo_medido;

        return sccs;
    }

    /**
     * @brief Imprime la planilla de tiempos del Avance 2
     */
    void imprimirPlanillaTiempos() {
        cout << "\n--- Perfil de Ejecución (Avance 2) ---\n";
        cout << fixed << setprecision(6); // Formato de 6 decimales para ms
        cout << "Tiempo Total run():\t\t" << time_total_run << " ms\n";
        cout << "-------------------------------------------\n";
        cout << "  1. transponer_G():\t\t" << time_transponer << " ms\n";
        cout << "  2. BFS(G) (Acum.):\t\t" << time_bfs_fw << " ms\n";
        cout << "  3. BFS(GT) (Acum.):\t\t" << time_bfs_bw << " ms\n";
        cout << "  4. interseccion() (Acum.):\t" << time_interseccion << " ms\n";
        cout << "  5. Overhead (bucles, etc.):\t" << time_overhead << " ms\n";
    }
};


// ===================================================================
//
// Tu framework de carga de archivos (sin cambios)
//
// ===================================================================
static vector<fs::directory_entry> listar_txt(const fs::path& dir) {
    vector<fs::directory_entry> files;
    if (fs::exists(dir) && fs::is_directory(dir)) {
        for (const auto& e : fs::directory_iterator(dir)) {
            if (e.is_regular_file()) {
                auto p = e.path();
                if (p.has_extension() && p.extension() == ".txt")
                    files.push_back(e);
            }
        }
        sort(files.begin(), files.end(),
             [](const auto& a, const auto& b) {
                 return a.path().filename() < b.path().filename();
             });
    }
    return files;
}

// ===================================================================
//
// Tu MAIN (Adaptado para el Avance 2)
//
// ===================================================================
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    fs::path dir = "digrafos";
    if (!(fs::exists(dir) && fs::is_directory(dir))) {
        fs::path alt = fs::path("..") / "digrafos";
        if (fs::exists(alt) && fs::is_directory(alt))
            dir = alt;
    }

    auto files = listar_txt(dir);
    if (files.empty()) {
        cerr << "No hay .txt en " << (fs::current_path() / "digrafos")
             << " ni en " << (fs::current_path().parent_path() / "digrafos") << "\n";
        return 1;
    }

    cout << "Archivos disponibles en " << dir.string() << ":\n";
    for (size_t i = 0; i < files.size(); ++i) {
        cout << i << ") " << files[i].path().filename().string() << "\n";
    }
    cout << "Elige indice: ";
    int k;
    if (!(cin >> k) || k < 0 || k >= (int)files.size()) {
        cerr << "Indice invalido.\n";
        return 1;
    }

    ifstream in(files[k].path());
    if (!in) {
        cerr << "No se pudo abrir: " << files[k].path() << "\n";
        return 1;
    }

    int n, m;
    if (!(in >> n >> m)) {
        cerr << "Formato invalido: falta n m.\n";
        return 1;
    }
    cout << "\nCargando grafo: " << files[k].path().filename().string() 
         << " (V=" << n << ", E=" << m << ")\n";

    FW_BW fwbw(n); // Se crea la struct

    for (int i = 0; i < m; ++i) {
        int u, v;
        if (!(in >> u >> v)) {
            cerr << "Formato invalido en arista " << i << ".\n";
            return 1;
        }
        if (u < 0 || u >= n || v < 0 || v >= n) {
            cerr << "Arista fuera de rango: " << u << " " << v << ".\n";
            return 1;
        }
        fwbw.add_edge(u, v);
    }
    in.close();


    // --- EJECUCIÓN Y PERFILADO (AVANCE 2) ---
    cout << "Ejecutando FW-BW Secuencial...\n";
    
    auto& comps = fwbw.run(); // Se ejecuta el algoritmo (y todos los cronos)
    
    // --- Impresión de Resultados (Según requisitos) ---
    cout << "\nTotal de componentes fuertemente conexas encontradas: "
         << comps.size() << "\n";

    // Se imprime la planilla de tiempos
    fwbw.imprimirPlanillaTiempos();

    return 0;
}