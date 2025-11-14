#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <utility>

// --- INCLUDES NECESARIOS para FW-BW ---
#include <queue>          // Para el BFS
#include <unordered_set>  // Para los conjuntos FW, BW, SCC
#include <chrono>         // Para tu perfilado (Avance 2)

using namespace std;
namespace fs = std::filesystem;

// --- Alias para claridad ---
using Grafo = std::vector<std::vector<int>>;
using ConjuntoNodos = std::unordered_set<int>;


// ===================================================================
//
// struct FW_BW: Reemplazo para 'struct Tarjan'
//
// ===================================================================
struct FW_BW {
    int n;
    Grafo G;  // Grafo Original
    Grafo GT; // Grafo Transpuesto
    
    // Resultados
    std::vector<ConjuntoNodos> sccs;

    explicit FW_BW(int n) : n(n), G(n), GT(n) {}

    void add_edge(int u, int v) {
        G[u].push_back(v);
    }

    // --- Métodos privados (Lógica del algoritmo) ---
private:
    /**
     * @brief Algoritmo 3 (interno): Llena GT a partir de G
     */
    void transponer_G() {
        // [ INICIAR CRONÓMETRO 1: transponerGrafo() ]
        // (Mide el tiempo de esta función. Se llama 1 vez)
        
        for (int v = 0; v < n; ++v) {
            for (int w : G[v]) {
                // Si la arista es v -> w en G,
                // añadimos la arista w -> v en GT.
                GT[w].push_back(v);
            }
        }
        
        // [ DETENER CRONÓMETRO 1 ]
    }

    /**
     * @brief Algoritmo 2 (interno): BFS
     */
    ConjuntoNodos BFS(const Grafo& grafo, int nodoInicio) {
        // [ INICIAR CRONÓMETRO 2 (si grafo==G) ]
        // [ INICIAR CRONÓMETRO 3 (si grafo==GT) ]
        // (Acumula los tiempos de estas llamadas)
        
        ConjuntoNodos nodosAlcanzados;
        std::vector<bool> visitados(n, false); // Usa 'n' (miembro de la struct)
        std::queue<int> cola;

        cola.push(nodoInicio);
        visitados[nodoInicio] = true;
        nodosAlcanzados.insert(nodoInicio);

        while (!cola.empty()) {
            int v = cola.front();
            cola.pop();
            for (int w : grafo[v]) { // Usar 'grafo' (G o GT)
                if (!visitados[w]) {
                    visitados[w] = true;
                    nodosAlcanzados.insert(w);
                    cola.push(w);
                }
            }
        }
        // [ DETENER CRONÓMETRO 2 o 3 ]
        return nodosAlcanzados;
    }

    /**
     * @brief Intersección de dos conjuntos
     */
    ConjuntoNodos interseccion(const ConjuntoNodos& A, const ConjuntoNodos& B) {
        // [ INICIAR CRONÓMETRO 4: interseccion() ]
        // (Acumula los tiempos de estas llamadas)
        
        ConjuntoNodos resultado;
        // Iterar sobre el conjunto más pequeño para eficiencia
        if (A.size() < B.size()) {
            for (int nodo : A) {
                if (B.count(nodo)) { // .count() es O(1)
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
        
        // [ DETENER CRONÓMETRO 4 ]
        return resultado;
    }

public:
    /**
     * @brief Algoritmo 1: Ejecuta el proceso FW-BW
     * @return Const ref a la lista de SCCs encontradas
     */
    const std::vector<ConjuntoNodos>& run() {
        // [ INICIAR CRONÓMETRO 0: Tiempo Total run() ]
        // (Mide el tiempo total de esta función)
        
        sccs.clear(); // Limpiar resultados de ejecuciones anteriores
        std::vector<bool> nodosProcesados(n, false);

        // 1. Transponer el grafo (se mide internamente)
        transponer_G(); // Llama al CRONÓMETRO 1

        // 2. Bucle principal
        for (int v = 0; v < n; ++v) {
            if (nodosProcesados[v]) {
                continue;
            }
            
            // 3. Pasos FW, BW, Intersect (medidos internamente)
            ConjuntoNodos FW = BFS(G, v);  // Llama al CRONÓMETRO 2
            ConjuntoNodos BW = BFS(GT, v); // Llama al CRONÓMETRO 3
            ConjuntoNodos nuevaSCC = interseccion(FW, BW); // Llama al CRONÓMETRO 4

            // 4. Guardar y marcar
            for (int nodo : nuevaSCC) {
                nodosProcesados[nodo] = true;
            }
            // Usamos std::move para transferir la propiedad (más eficiente)
            sccs.push_back(std::move(nuevaSCC)); 
        }
        
        // [ DETENER CRONÓMETRO 0 ]
        return sccs;
    }
};

// ===================================================================
//
// Tu framework de carga de archivos (sin cambios)
//
// ===================================================================

// Listar archivos .txt en el directorio de dígrafos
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
// Tu MAIN (Adaptado mínimamente para FW_BW)
//
// ===================================================================

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Buscar carpeta ./digrafos o ../digrafos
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
        cerr << "Crea 'digrafos/' y agrega archivos con formato:\n";
        cerr << "n m\\n u v\\n ...\n";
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

    // Lectura del grafo (n, m y aristas)
    int n, m;
    if (!(in >> n >> m)) {
        cerr << "Formato invalido: falta n m.\n";
        return 1;
    }

    // <-- CAMBIO 1: Usamos FW_BW en lugar de Tarjan
    FW_BW fwbw(n);

    for (int i = 0; i < m; ++i) {
        int u, v;
        if (!(in >> u >> v)) {
            cerr << "Formato invalido en arista " << i << ".\n";
            return 1;
        }
        // Si los datos son 1-index, descomentar:
        // --u; --v;
        if (u < 0 || u >= n || v < 0 || v >= n) {
            cerr << "Arista fuera de rango: " << u << " " << v << ".\n";
            return 1;
        }
        // <-- CAMBIO 2: Usamos el add_edge de fwbw
        fwbw.add_edge(u, v);
    }
    in.close();


    // --- AQUÍ EMPIEZA TU PERFILADO (AVANCE 2) ---
    cout << "\nEjecutando FW-BW Secuencial...\n";
    
    // <-- CAMBIO 3: Ejecutamos fwbw.run()
    // [ INICIAR CRONÓMETRO 0: Tiempo Total ]
    auto& comps = fwbw.run(); 
    // [ DETENER CRONÓMETRO 0 ]


    cout << "Total de componentes fuertemente conexas encontradas: "
         << comps.size() << "\n\n";

    // <-- CAMBIO 4: El bucle de impresión se adapta a ConjuntoNodos (unordered_set)
    for (size_t i = 0; i < comps.size(); ++i) {
        cout << "Componente " << i + 1 << " ("
             << comps[i].size() << " vértice(s)):\n  ";
        
        // Un set no tiene índices [j], así que usamos un bucle 'for-each'
        for (int nodo : comps[i]) { 
            cout << nodo << ' ';
        }
        cout << "\n\n";
    }



    return 0;
}