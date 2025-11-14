#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>

typedef struct {
    int u;
    int v;
} Edge;

static Edge *edges = NULL;
static long long edge_count = 0;
static long long edge_cap = 0;

void add_edge(int u, int v) {
    if (u == v) return; // evita bucles propios; quita esto si los quieres
    if (edge_count == edge_cap) {
        long long new_cap = (edge_cap == 0) ? 1024 : edge_cap * 2;
        Edge *tmp = realloc(edges, new_cap * sizeof(Edge));
        if (!tmp) {
            fprintf(stderr, "Error: sin memoria al ampliar array de aristas.\n");
            exit(1);
        }
        edges = tmp;
        edge_cap = new_cap;
    }
    edges[edge_count].u = u;
    edges[edge_count].v = v;
    edge_count++;
}

void print_progress(long long current, long long total) {
    if (total <= 0) return;
    int pct = (int)(current * 100 / total);
    static int last_pct = -1;
    if (pct != last_pct) {
        last_pct = pct;
        printf("\rProgreso: %3d%%", pct);
        fflush(stdout);
    }
}

// --- Modos de Generación ---

void gen_sparse(int n) {
    for (int u = 0; u < n; ++u) {
        int outdeg = 2 + (rand() % 2); // 2 o 3 aristas por vértice
        for (int k = 0; k < outdeg; ++k) {
            int v;
            do {
                v = rand() % n;
            } while (v == u);
            add_edge(u, v);
        }
        print_progress(u + 1, n);
    }
}

void gen_medium(int n) {
    for (int u = 0; u < n; ++u) {
        int outdeg = 5 + (rand() % 4); // 5..8 aristas
        for (int k = 0; k < outdeg; ++k) {
            int v;
            do {
                v = rand() % n;
            } while (v == u);
            add_edge(u, v);
        }
        print_progress(u + 1, n);
    }
}

void gen_dense(int n) {
    const double p = 0.15; // probabilidad 15%
    for (int u = 0; u < n; ++u) {
        for (int v = 0; v < n; ++v) {
            if (u == v) continue;
            double r = (double)rand() / (double)RAND_MAX;
            if (r < p) {
                add_edge(u, v);
            }
        }
        print_progress(u + 1, n);
    }
}

/**
 * @brief NUEVA FUNCIÓN (Modo 4): Genera el caso patológico
 * Crea n/2 SCCs de 2 nodos cada una, conectadas en una larga cadena.
 * Esto fuerza al bucle principal de FW-BW a ejecutarse n/2 veces.
 */
void gen_pathological(int n) {
    printf("Generando cadena de %d pares (n/2 SCCs)...\n", n / 2);

    // Itera sobre los pares de nodos (0,1), (2,3), (4,5), ...
    for (int i = 0; i < n - 1; i += 2) {
        
        // 1. Crear la SCC {i, i+1}
        add_edge(i, i + 1);
        add_edge(i + 1, i);

        // 2. Conectar esta SCC con la anterior (si existe)
        //    Crea la arista (i-1) -> (i)
        //    Ej: (1)->(2), (3)->(4), (5)->(6), ...
        if (i > 0) {
            add_edge(i - 1, i);
        }
        print_progress(i + 2, n);
    }
}


// --- Resto del código (sin cambios) ---

void ensure_digraphs_dir(void) {
    struct stat st = {0};
    if (stat("digrafos", &st) == -1) {
        if (mkdir("digrafos", 0755) == 0)
            printf("Directorio 'digrafos' creado.\n");
        else
            fprintf(stderr, "Advertencia: no se pudo crear el directorio 'digrafos'.\n");
    }
}

int main(void) {
    int modo;
    int n;
    char fname[256];
    char path[512];

    printf("=== Generador de Dígrafos ===\n\n");
    printf("Seleccione tipo de interconexión:\n");
    printf("  1) Poca interconexión           (grafo disperso)\n");
    printf("  2) Interconexión normal         (densidad media)\n");
    printf("  3) Mucha interconexión          (grafo denso, O(n^2))\n");
    printf("  4) Caso Patológico (FW-BW)    (cadena de SCCs)\n"); // <-- NUEVO
    printf("Opción: ");
    
    // <-- CAMBIO: Se actualiza el límite a 4
    if (scanf("%d", &modo) != 1 || modo < 1 || modo > 4) {
        fprintf(stderr, "Entrada inválida.\n");
        return 1;
    }

    printf("Número de nodos (n): ");
    if (scanf("%d", &n) != 1 || n <= 0) {
        fprintf(stderr, "Número inválido.\n");
        return 1;
    }

    // Para el modo 4, es mejor tener n par
    if (modo == 4 && n % 2 != 0) {
        printf("Nota: n es impar, el último nodo (%d) será una SCC trivial.\n", n - 1);
    }

    printf("Nombre base del archivo (sin extensión): ");
    if (scanf("%255s", fname) != 1) {
        fprintf(stderr, "Nombre inválido.\n");
        return 1;
    }

    ensure_digraphs_dir();

    snprintf(path, sizeof(path), "digrafos/%s.txt", fname);

    srand((unsigned)time(NULL));
    printf("\nGenerando dígrafo...\n");

    // <-- CAMBIO: Se añade el case 4
    switch (modo) {
        case 1: gen_sparse(n); break;
        case 2: gen_medium(n); break;
        case 3: gen_dense(n); break;
        case 4: gen_pathological(n); break;
    }

    printf("\nEscribiendo archivo en %s...\n", path);

    FILE *f = fopen(path, "w");
    if (!f) {
        fprintf(stderr, "No se pudo abrir archivo de salida %s\n", path);
        free(edges);
        return 1;
    }

    fprintf(f, "%d %lld\n", n, edge_count);
    for (long long i = 0; i < edge_count; ++i) {
        fprintf(f, "%d %d\n", edges[i].u, edges[i].v);
    }

    fclose(f);
    free(edges);

    printf("Listo. Generado grafo: n = %d, m = %lld -> %s\n",
           n, edge_count, path);
    return 0;
}