#include "raylib.h"
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>

#define TILE 40
#define MAX_SOLIDOS 600
#define MAX_PLAT 200
#define MAX_ENEMIGOS 50
#define MAX_ITEMS 100
#define Total_puntos 63

//mapa
static const char *mapa[] = {
"####################################################################################################################################################################",
"####################################################################################################################################################################",
"####################################################################################################################################################################",
"####################################################################################################################################################################",
"####################################################################################################################################################################",
"####################################################################################################################################################################",
"####################################################################################################################################################################",
"####################################################################################################....................############################################",
"####################################################################################################....................############..............................##",
"####################################################################################################....................############..............................##",
"####################################################################################################....................############..............................##",
"#.................................................##################################################........o...o..............#####..............................##",
"#.................................................##################################################..........E................#####..............................##",
"#.................................................##################################################.......########............#####..............................##",
"#.................................................######################################...................########...............................................##",
"#.................................................######################################...................########.......................=====........=====......##",
"#.................................................######################################...................########...............................................##",
"#.................................................######################################..............====........................................................##",
"#.................................................######################################..........................................................................##",
"#.......................................................................................................................................=====............=====....##",
"#................=====..............................................................................====..........................................................##",
"#...............#...........................................................................................................o....o................................##",
"#...........E...#.............................................................................................E.............E......................J..............##",
"#..........====.#.............#.................................................................####################################################################",
"#...............#.............#.............................................................o...####################################################################",
"#...............#.............#.======..................................=====...#...............####################################################################",
"#...=====.......#.....=====...#.......................................o.........#..........====.####################################################################",
"#...............#.............#.........................o.......................#...............####################################################################",
"#........P......#...E.........#.........................................E.......#.....E.........####################################################################",
"############################################################........################################################################################################",
"############################################################====....################################################################################################",
"############################################################........################################################################################################",
"############################################################.o......################################################################################################",
"############################################################........################################################################################################",
"############################################################....====################################################################################################",
"############################################################........################################################################################################",
"############################################################.....o..################################################################################################",
"############################################################........################################################################################################",
"############################################################====....################################################################################################",
"#######.............................................................################################################################################################",
"#######.............................................................################################################################################################",
"#######...........................................................E.################################################################################################",
"#######.........................................................====...........#####################################################################################",
"#######........................................................................#####################################################################################",
"#######.......................o...............................o................#####################################################################################",
"#######.....................========..........E................................#####################################################################################",
"#######...................................========..........====...............#####################################################################################",
"#######........................................................................#####################################################################################",
"#######.......##...............................................................#####################################################################################",
"#######.......##..................................###..........................#####################################################################################",
"#######.......##..................................###...====...................#####################################################################################",
"#######...o..###...#........o.....................###..........................#####################################################################################",
"#######......###...#.....E..........E.............###...................E......#####################################################################################",
"####################################################################################################################################################################"
};

static bool EsPiso(char c){ return c == '#' || c == '='; }

typedef enum {ESTADO_MENU, ESTADO_CINEMATICA, ESTADO_JUEGO, ESTADO_GAMEOVER, ESTADO_FINAL, ESTADO_TIENDA} EstadoJuego;

typedef enum {SP_PARADA, SP_PASO1, SP_PASO2, SP_GOLPE, SP_SALTO, SP_TOTAL} SpriteProta;

typedef enum {EXP_NEUTRAL, EXP_FELIZ, EXP_ENOJADO, EXP_TRISTE} ExpresionTipo;

//estructuras y datos del rostro (adaptados a raylib)
enum {reg_piel, reg_ojo, reg_nariz, reg_boca, num_reg};
static int region[Total_puntos];

static void definir_regiones(void){
    for (int i = 0; i < Total_puntos; i++) region[i] = reg_piel;
    for (int i = 24; i <= 35; i++) region[i] = reg_ojo;
    for (int i = 36; i <= 43; i++) region[i] = reg_nariz;
    for (int i = 44; i <= 53; i++) region[i] = reg_boca;
}

static int region_triangulos(int a, int b, int c){
    if (region[a] == region[b] && region[b] == region[c]) return region[a];
    return reg_piel;
}

static const int ojo_izq[] = {24, 25, 26, 27, 28, 29};
static const int ojo_der[] = {30, 31, 32, 33, 34, 35};

typedef struct NodoAdyacencia{
    int destino;
    struct NodoAdyacencia *next;
} NodoAdyacencia;

typedef struct Vertice{
    float x;
    float y;
    NodoAdyacencia *adyacente;
} Vertice;

typedef struct ExpresionDelta{
    int id;
    float dx;
    float dy;
} ExpresionDelta;

static Vertice grafo[Total_puntos];

static void crear_punto(int idx, float x, float y){
    grafo[idx].x = x;
    grafo[idx].y = y;
    grafo[idx].adyacente = NULL;
}

static void conexion(int origen, int destino){
    NodoAdyacencia *newNode = (NodoAdyacencia*)malloc(sizeof(NodoAdyacencia));
    if (!newNode) return;
    newNode->destino = destino;
    newNode->next = grafo[origen].adyacente;
    grafo[origen].adyacente = newNode;
}

static void liberar_grafo(void){
    for (int i = 0; i < Total_puntos; i++){
        NodoAdyacencia *current = grafo[i].adyacente;
        while (current != NULL){
            NodoAdyacencia *sig = current->next;
            free(current);
            current = sig;
        }
        grafo[i].adyacente = NULL;
    }
}

//Tabla de los puntos (x, y) con su ID IA
static const float rostro[][3] = {
    {0, -0.07f, 0.58f},
    {1, -0.33f, 0.52f},
    {2, -0.50f, 0.34f},
    {3, -0.55f, 0.12f},
    {4, -0.54f, -0.10f},
    {5, -0.50f, -0.30f},
    {6, -0.42f, -0.50f},
    {7, -0.25f, -0.66f},
    {8, -0.07f, -0.78f},
    {9, 0.12f, -0.66f},
    {10, 0.27f, -0.50f},
    {11, 0.36f, -0.30f},
    {12, 0.39f, -0.10f},
    {13, 0.38f, 0.12f},
    {14, 0.35f, 0.34f},
    {15, 0.19f, 0.52f},
    {16, -0.47f, 0.21f},
    {17, -0.38f, 0.25f},
    {18, -0.28f, 0.27f},
    {19, -0.16f, 0.26f},
    {20, 0.03f, 0.26f},
    {21, 0.13f, 0.28f},
    {22, 0.22f, 0.28f},
    {23, 0.30f, 0.24f},
    {24, -0.44f, 0.075f},
    {25, -0.38f, 0.12f},
    {26, -0.30f, 0.13f},
    {27, -0.215f, 0.09f},
    {28, -0.29f, 0.045f},
    {29, -0.37f, 0.04f},
    {30, 0.085f, 0.08f},
    {31, 0.15f, 0.125f},
    {32, 0.22f, 0.13f},
    {33, 0.275f, 0.085f},
    {34, 0.22f, 0.05f},
    {35, 0.15f, 0.045f},
    {36, -0.065f, 0.21f},
    {37, -0.07f, 0.03f},
    {38, -0.075f, -0.07f},
    {39, -0.08f, -0.155f},
    {40, -0.235f, -0.165f},
    {41, 0.08f, -0.16f},
    {42, -0.16f, -0.205f},
    {43, 0.00f, -0.20f},
    {44, -0.245f, -0.40f},
    {45, -0.16f, -0.375f},
    {46, -0.10f, -0.345f},
    {47, -0.06f, -0.40f},
    {48, -0.02f, -0.345f},
    {49, 0.05f, -0.375f},
    {50, 0.13f, -0.40f},
    {51, 0.05f, -0.45f},
    {52, -0.06f, -0.44f},
    {53, -0.16f, -0.45f},
    {54, -0.40f, -0.17f},
    {55, 0.26f, -0.17f},
    {56, -0.28f, -0.30f},
    {57, 0.16f, -0.30f},
    {58, -0.20f, -0.60f},
    {59, 0.06f, -0.60f},
    {60, -0.07f, 0.40f},
    {61, -0.28f, 0.42f},
    {62, 0.14f, 0.42f}
};
//aristas del rostro (conexiones entre los puntos) IA
static const int conexiones[][2] = {
    {0, 1}, {0, 15}, {0, 60}, {1, 2}, {1, 61}, {2, 3}, {2, 16}, {2, 61},
    {3, 4}, {3, 16}, {3, 24}, {4, 5}, {4, 54}, {5, 6}, {5, 54}, {5, 56},
    {6, 7}, {6, 56}, {7, 8}, {7, 58}, {8, 9}, {8, 58}, {8, 59}, {9, 10},
    {9, 59}, {10, 11}, {10, 57}, {11, 12}, {11, 55}, {11, 57}, {12, 13}, {12, 55},
    {13, 14}, {13, 23}, {13, 33}, {14, 15}, {14, 23}, {14, 62}, {15, 62}, {16, 17},
    {16, 24}, {17, 18}, {17, 25}, {17, 61}, {18, 19}, {18, 26}, {18, 61}, {19, 20},
    {19, 27}, {19, 36}, {19, 60}, {20, 21}, {20, 30}, {20, 36}, {20, 60}, {21, 22},
    {21, 31}, {21, 62}, {22, 23}, {22, 32}, {22, 62}, {23, 33}, {24, 25}, {24, 29},
    {24, 54}, {25, 26}, {26, 27}, {27, 28}, {27, 36}, {27, 37}, {28, 29}, {28, 37},
    {28, 40}, {28, 54}, {29, 54}, {30, 31}, {30, 35}, {30, 36}, {30, 37}, {31, 32},
    {32, 33}, {33, 34}, {33, 55}, {34, 35}, {34, 55}, {35, 37}, {35, 41}, {35, 55},
    {36, 37}, {37, 38}, {38, 39}, {38, 40}, {38, 41}, {39, 40}, {39, 41}, {39, 42},
    {39, 43}, {40, 42}, {40, 54}, {40, 56}, {41, 43}, {41, 55}, {41, 57}, {42, 43},
    {42, 46}, {42, 47}, {42, 56}, {43, 47}, {43, 48}, {43, 57}, {44, 45}, {44, 47},
    {44, 53}, {44, 56}, {44, 58}, {45, 46}, {46, 47}, {47, 48}, {47, 50}, {48, 49},
    {49, 50}, {50, 51}, {50, 57}, {50, 59}, {51, 52}, {51, 59}, {52, 53}, {52, 58},
    {52, 59}, {53, 58}, {54, 56}, {55, 57}, {58, 59}, {60, 62}, {61, 60}
};
//puntos que seran alterados para estar feliz
static const ExpresionDelta Feliz[] = {
    {19, 0.00f, 0.07f},
    {20, 0.00f, 0.07f},
    {18, 0.00f, 0.03f},
    {21, 0.00f, 0.03f},
    {16, 0.00f, -0.03f},
    {23, 0.00f, -0.03f},
    {44, 0.00f, 0.05f},
    {50, 0.00f, 0.05f},
    {56, 0.00f, 0.03f},
    {57, 0.00f, 0.03f},
    {45, 0.00f, 0.01f},
    {49, 0.00f, 0.01f},
    {47, 0.00f, -0.012f},
    {33, 0.00f, 0.022f},
    {24, 0.00f, 0.022f}
};
//puntos que seran alterados para estar enojado
static const ExpresionDelta Enojado[] = {
    {19, 0.00f, -0.088f},
    {20, 0.00f, -0.088f},
    {18, 0.00f, -0.044f},
    {21, 0.00f, -0.044f},
    {16, 0.00f, 0.04f},
    {23, 0.00f, 0.04f},
    {27, 0.00f, -0.015f},
    {30, 0.00f, -0.015f},
    {36, 0.00f, -0.02f},
    {50, 0.00f, -0.04f},
    {44, 0.00f, -0.04f},
    {56, 0.00f, -0.03f},
    {57, 0.00f, -0.03f}
};
//puntos que seran alterados para estar tristes
static const ExpresionDelta Triste[] = {
    {19, 0.00f, 0.07f},
    {20, 0.00f, 0.07f},
    {18, 0.00f, 0.03f},
    {21, 0.00f, 0.03f},
    {16, 0.00f, -0.03f},
    {23, 0.00f, -0.03f},
    {24, 0.00f, -0.04f},
    {27, 0.00f, -0.03f},
    {33, 0.00f, -0.04f},
    {30, 0.00f, -0.03f},
    {50, 0.00f, -0.06f},
    {44, 0.00f, -0.06f}
};
//triangulos para las texturas
static const int triangulos[][3] = {
    {2, 61, 1}, {61, 0, 1}, {17, 61, 2}, {59, 10, 50}, {59, 58, 8}, {58, 7, 8},
    {7, 58, 6}, {56, 5, 6}, {5, 56, 54}, {4, 5, 54}, {10, 57, 50}, {11, 57, 10},
    {9, 59, 8}, {59, 9, 10}, {51, 59, 50}, {40, 28, 54}, {40, 56, 42}, {56, 40, 54},
    {39, 40, 42}, {62, 14, 15}, {0, 62, 15}, {28, 29, 54}, {29, 4, 54}, {43, 57, 41},
    {43, 39, 42}, {55, 11, 12}, {55, 57, 11}, {57, 55, 41}, {55, 35, 41}, {16, 25, 17},
    {16, 2, 3}, {16, 17, 2}, {13, 33, 12}, {60, 62, 0}, {62, 60, 20}, {60, 0, 61},
    {19, 60, 61}, {25, 26, 17}, {26, 29, 28}, {29, 26, 25}, {51, 52, 59}, {59, 52, 58},
    {52, 53, 58}, {46, 43, 42}, {43, 46, 48}, {24, 29, 25}, {24, 16, 3}, {16, 24, 25},
    {4, 24, 3}, {29, 24, 4}, {49, 43, 48}, {43, 49, 57}, {57, 49, 50}, {49, 51, 50},
    {34, 55, 12}, {33, 34, 12}, {55, 34, 35}, {23, 13, 14}, {23, 33, 13}, {35, 30, 41},
    {60, 36, 20}, {36, 60, 19}, {36, 30, 20}, {30, 36, 37}, {40, 38, 28}, {38, 40, 39},
    {38, 43, 41}, {43, 38, 39}, {30, 38, 41}, {38, 30, 37}, {26, 18, 17}, {18, 26, 19},
    {17, 18, 61}, {18, 19, 61}, {56, 45, 42}, {45, 46, 42}, {21, 62, 20}, {36, 27, 37},
    {27, 26, 28}, {26, 27, 19}, {27, 36, 19}, {38, 27, 28}, {27, 38, 37}, {44, 45, 56},
    {45, 44, 53}, {44, 56, 6}, {58, 44, 6}, {53, 44, 58}, {45, 47, 46}, {46, 47, 48},
    {52, 47, 53}, {47, 45, 53}, {47, 49, 48}, {47, 52, 51}, {49, 47, 51}, {30, 31, 20},
    {31, 21, 20}, {31, 30, 35}, {34, 31, 35}, {32, 34, 33}, {32, 31, 34}, {23, 32, 33},
    {31, 22, 21}, {32, 22, 31}, {22, 32, 23}, {22, 23, 14}, {62, 22, 14}, {21, 22, 62}
};
//puntos de las cejas
static const int aristas_ceja[][2] = {
    {16, 17}, {17, 18}, {18, 19},
    {20, 21}, {21, 22}, {22, 23}
};
//puntos de la boca
static const int aristas_boca[][2] = {
    {44, 47}, {47, 50}
};
//cuernos
static const float cuernos[][6] = {
    {-0.27f, 0.50f, -0.14f, 0.54f, -0.42f, 0.90f},
    { 0.11f, 0.50f, -0.02f, 0.54f,  0.26f, 0.90f},
    {-0.49f, 0.36f, -0.53f, 0.08f, -0.90f, 0.68f},
    { 0.33f, 0.36f,  0.37f, 0.08f,  0.74f, 0.68f}
};

static void inicializar_rostro(void){
    int filas_tot = sizeof(rostro) / sizeof(rostro[0]);
    for (int i = 0; i < filas_tot; i++){
        int id = (int)rostro[i][0];
        crear_punto(id, rostro[i][1], rostro[i][2]);
    }
    int lineas_tot = sizeof(conexiones) / sizeof(conexiones[0]);
    for (int i = 0; i < lineas_tot; i++){
        conexion(conexiones[i][0], conexiones[i][1]);
    }
    definir_regiones();
}

static void aplicar_deltas(const ExpresionDelta *exp, int total_exp){
    int filas_tot = sizeof(rostro) / sizeof(rostro[0]);
    for (int i = 0; i < filas_tot; i++){
        int id = (int)rostro[i][0];
        grafo[id].x = rostro[i][1];
        grafo[id].y = rostro[i][2];
    }
    for (int i = 0; i < total_exp; i++){
        int id = exp[i].id;
        if (id >= 0 && id < Total_puntos){
            grafo[id].x += exp[i].dx;
            grafo[id].y += exp[i].dy;
        }
    }
}

static void actualizar_expresion_jefe(ExpresionTipo exp){
    if (exp == EXP_FELIZ){
        aplicar_deltas(Feliz, sizeof(Feliz) / sizeof(Feliz[0]));
    }else if (exp == EXP_ENOJADO){
        aplicar_deltas(Enojado, sizeof(Enojado) / sizeof(Enojado[0]));
    }else if (exp == EXP_TRISTE){
        aplicar_deltas(Triste, sizeof(Triste) / sizeof(Triste[0]));
    }else{
        aplicar_deltas(NULL, 0);
    }
}

//convierte coordenadas locales [-1, 1] del rostro al rectángulo del jefe en raylib
static Vector2 MapearPuntoJefe(Rectangle caja, float px, float py){
    //centra el rostro completo (incluyendo cuernos) dentro de la caja del jefe
    float nx = (px * 0.56f) + 0.50f; //mas ancho horizontalmente
    float ny = 0.56f - (py * 0.40f); //un poco menos estirado en vertical
    return (Vector2){
        caja.x + nx * caja.width,
        caja.y + ny * caja.height
    };
}

static void DibujarPupilaRaylib(Rectangle caja, const int *ids, int n, float radioLocal){
    float cx = 0.0f, cy = 0.0f;
    for (int i = 0; i < n; i++){
        cx += grafo[ids[i]].x;
        cy += grafo[ids[i]].y;
    }
    cx /= n;
    cy /= n;

    Vector2 centro = MapearPuntoJefe(caja, cx, cy);
    float radioPx = radioLocal * 0.48f * fminf(caja.width, caja.height);
    DrawCircleV(centro, radioPx, BLACK);
}

static void DibujarTrianguloMalla(Vector2 a, Vector2 b, Vector2 c, Color col){
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    //en espacio de pantalla de raylib (+y hacia abajo), cross < 0 es sentido antihorario
    if (cross > 0.0f){
        Vector2 tmp = b;
        b = c;
        c = tmp;
    }
    DrawTriangle(a, b, c, col);
}

static void DibujarRostroJefe(Rectangle caja, ExpresionTipo exp){
    actualizar_expresion_jefe(exp);

    Color colorPiel = (exp == EXP_ENOJADO) ? (Color){225, 135, 45, 255} :
                      (exp == EXP_TRISTE)  ? (Color){185, 165, 95, 255} :
                      (Color){212, 175, 55, 255};
    Color colorCuernos = (Color){20, 20, 31, 255};
    Color colorOjo = WHITE;
    Color colorNariz = (Color){184, 134, 11, 255};
    Color colorBocaRelleno = (Color){170, 40, 50, 255};
    Color colorCeja = (Color){0, 0, 140, 255};
    Color colorBocaLinea = (Color){90, 12, 20, 255};

    //cuernos
    int cuernos_tot = sizeof(cuernos) / sizeof(cuernos[0]);
    for (int i = 0; i < cuernos_tot; i++){
        Vector2 p1 = MapearPuntoJefe(caja, cuernos[i][0], cuernos[i][1]);
        Vector2 p2 = MapearPuntoJefe(caja, cuernos[i][2], cuernos[i][3]);
        Vector2 p3 = MapearPuntoJefe(caja, cuernos[i][4], cuernos[i][5]);
        DibujarTrianguloMalla(p1, p2, p3, colorCuernos);
    }

    //malla del rostro por regiones (sin mallado de líneas/puntos)
    int triangulos_tot = sizeof(triangulos) / sizeof(triangulos[0]);
    for (int i = 0; i < triangulos_tot; i++){
        int v0 = triangulos[i][0];
        int v1 = triangulos[i][1];
        int v2 = triangulos[i][2];

        int reg = region_triangulos(v0, v1, v2);
        Color col = colorPiel;
        if (reg == reg_ojo) col = colorOjo;
        else if (reg == reg_nariz) col = colorNariz;
        else if (reg == reg_boca) col = colorBocaRelleno;

        Vector2 a = MapearPuntoJefe(caja, grafo[v0].x, grafo[v0].y);
        Vector2 b = MapearPuntoJefe(caja, grafo[v1].x, grafo[v1].y);
        Vector2 c = MapearPuntoJefe(caja, grafo[v2].x, grafo[v2].y);

        DibujarTrianguloMalla(a, b, c, col);
    }

    //pupilas
    DibujarPupilaRaylib(caja, ojo_izq, 6, 0.035f);
    DibujarPupilaRaylib(caja, ojo_der, 6, 0.035f);

    //cejas
    int cejas_tot = sizeof(aristas_ceja) / sizeof(aristas_ceja[0]);
    for (int i = 0; i < cejas_tot; i++){
        Vector2 a = MapearPuntoJefe(caja, grafo[aristas_ceja[i][0]].x, grafo[aristas_ceja[i][0]].y);
        Vector2 b = MapearPuntoJefe(caja, grafo[aristas_ceja[i][1]].x, grafo[aristas_ceja[i][1]].y);
        DrawLineEx(a, b, 2.0f, colorCeja);
    }

    //boca
    int boca_tot = sizeof(aristas_boca) / sizeof(aristas_boca[0]);
    for (int i = 0; i < boca_tot; i++){
        Vector2 a = MapearPuntoJefe(caja, grafo[aristas_boca[i][0]].x, grafo[aristas_boca[i][0]].y);
        Vector2 b = MapearPuntoJefe(caja, grafo[aristas_boca[i][1]].x, grafo[aristas_boca[i][1]].y);
        DrawLineEx(a, b, 2.5f, colorBocaLinea);
    }
}

static void DibujarAristasGrafo(Rectangle caja, Color col){
    for (int i = 0; i < Total_puntos; i++){
        Vector2 a = MapearPuntoJefe(caja, grafo[i].x, grafo[i].y);
        for (NodoAdyacencia *n = grafo[i].adyacente; n != NULL; n = n->next){
            Vector2 b = MapearPuntoJefe(caja, grafo[n->destino].x, grafo[n->destino].y);
            DrawLineV(a, b, col);
        }
    }
}

static void DibujarTextoCentrado(const char *texto, int y, int tam, Color color){
    DrawText(texto, (800 - MeasureText(texto, tam)) / 2, y, tam, color);
}

static void DibujarBurbuja(const char *texto, float t){
    Rectangle r = {50, 430, 700, 120};
    DrawRectangleRounded(r, 0.3f, 8, RAYWHITE);
    DrawText(TextSubtext(texto, 0, (int)(t * 30)), 75, 455, 20, BLACK);
}

static void DibujarSprite(Texture2D tex, float x, float y, float alto, bool espejo){
    float escala = alto / tex.height;
    float ancho = tex.width * escala;
    Rectangle origen = {0, 0, espejo ? -(float)tex.width : (float)tex.width, (float)tex.height};
    Rectangle destino = {x - ancho / 2, y - alto, ancho, alto};
    DrawTexturePro(tex, origen, destino, (Vector2){0, 0}, 0, WHITE);
}

static void DibujarHabitacion(Texture2D prota){
    DrawRectangle(0, 0, 800, 360, (Color){40, 40, 70, 255});     //pared
    DrawRectangle(0, 360, 800, 240, (Color){70, 50, 40, 255});   //piso
    DrawRectangle(60, 70, 150, 120, (Color){15, 20, 45, 255});   //ventana
    DrawRectangle(65, 75, 140, 110, (Color){25, 30, 70, 255});
    DrawRectangle(340, 285, 400, 20, BROWN);                     //escritorio
    DrawRectangle(425, 305, 15, 115, (Color){90, 60, 40, 255});
    DrawRectangle(710, 305, 15, 115, (Color){90, 60, 40, 255});
    DrawRectangle(520, 255, 60, 30, DARKGRAY);                   //monitor
    DrawRectangle(450, 125, 200, 135, DARKGRAY);
    DrawRectangle(460, 135, 180, 115, (Color){20, 120, 200, 255});
    DibujarSprite(prota, 320, 420, 300, false);
}

//función para dibujar el monitor (use IA para la parte matematica)
static void DibujarPantalla(int idx, float t){
    DrawRectangle(0, 0, 800, 600, DARKGRAY); //marco del monitor
    BeginScissorMode(20, 20, 760, 420);
    if (idx == 1){ //foros normales
        if (t < 12.0f){
            DrawRectangle(20, 20, 760, 420, RAYWHITE);
            DrawRectangle(20, 20, 760, 40, LIGHTGRAY);
            DrawRectangle(40, 30, 400, 20, WHITE);
            for (int i = 0; i < 12; i++){
                float y = 80 + i * 40 - fmodf(t * 30, 40);
                DrawRectangle(40, y, 300 + (i * 97) % 350, 14, BLACK);
                DrawRectangle(40, y + 20, 200 + (i * 53) % 400, 8, GRAY);
            }
        }else{
            float tr = t - 10.0f;
            DrawRectangle(20, 20, 760, 420, (Color){10, 0, 20, 255});
            for (int i = 0; i < 30; i++){
                float x = 40 + (i * 53) % 700 + sinf(tr * 2 + i) * 20;
                float y = 40 + (i * 37) % 380 + cosf(tr * 1.5f + i * 2) * 20;
                DrawRectangle(x, y, 16, 16, (i % 3 == 0) ? PURPLE : DARKPURPLE);
            }
        }
    }else if (idx == 2){ //archivo que se abre solo
        DrawRectangle(20, 20, 760, 420, (Color){10, 0, 20, 255});
        float k = fminf(t / 5, 1); //la ventana crece en 5 s
        float w = 200 + 400 * k, h = 120 + 200 * k;
        DrawRectangle(400 - w / 2, 230 - h / 2, w, h, RAYWHITE);
        DrawRectangle(400 - w / 2, 230 - h / 2, w, 30, PURPLE);
        DrawRectangle(370, 200, 60, 80, GRAY); //icono del archivo
        DrawRectangle(400 - w / 2 + 20, 230 + h / 2 - 40, w - 40, 16, LIGHTGRAY);
        DrawRectangle(400 - w / 2 + 20, 230 + h / 2 - 40, (w - 40) * fminf(t / 20, 1), 16, RED);
    }else if (idx == 3){ //alertas
        DrawRectangle(20, 20, 760, 420, ((int)(t * 4) % 2) ? (Color){60, 0, 0, 255} : (Color){120, 0, 0, 255});
        for (int i = 0; i < 5; i++){
            if (t > i * 3){
                DrawRectangle(60 + i * 60, 50 + i * 50, 360, 120, RAYWHITE);
                DrawRectangle(60 + i * 60, 50 + i * 50, 360, 28, RED);
                DrawText("!", 80 + i * 60, 90 + i * 50, 60, RED);
                DrawRectangle(160 + i * 60, 100 + i * 50, 240, 12, BLACK);
                DrawRectangle(160 + i * 60, 125 + i * 50, 180, 12, GRAY);
            }
        }
    }
    EndScissorMode();
}

//lista simple para las monedas (items)
typedef struct Node{
    Vector2 pos;
    struct Node *next;
}Node;

typedef struct Escena{
    const char *titulo;
    const char *dialogos[4];
    float duracion;
    struct Escena *next;
    struct Escena *prev;
} Escena;

Escena escenas[] = {
    {"Habitación", {"Hoy es igual que la noche anterior, que aburrido.....", "busquemos un poco algo en internet", "algo para matar el tiempo."}, 24},
    {"Foros", {"Foro de juegos.... ¿que es esto?", "Hay gente hablando sobre \nmounstruos salir de la pantalla", "la gente ya no sabe que inventar."}, 24},
    {"Archivo", {"Oye, ¿que es esto?", "Se instalo solo", "Esa cosa se esta iniciando", "Todo se mueve solo..."}, 24},
    {"Alertas", {"ALERTA: acceso no autorizado", "ALERTA: puerta trasera abierta", "¿Que rayos es esto?", "Por favor... apagate"}, 24},
    {"Absorcion", {"La pantalla me esta...", "AAAAH!...", "Ayudaaaaa", "...Donde estoy???"}, 24}
};

int numEscenas = sizeof(escenas) / sizeof(escenas[0]);

int main(void) {
    inicializar_rostro();

    EstadoJuego estado = ESTADO_MENU;
    const char *opciones[] = {"Iniciar cinematica", "Jugar partida directa", "Salir"};
    int numOpciones = sizeof(opciones) / sizeof(opciones[0]);
    int opcionMenu = 0;
    bool salir = false, pausado = false;

    for (int i = 0; i < numEscenas; i++){
        escenas[i].prev = (i > 0) ? &escenas[i - 1] : NULL;
        escenas[i].next = (i < numEscenas - 1) ? &escenas[i + 1] : NULL;
    }
    Escena *actual = &escenas[0];
    float tiempoEscena = 0;
    bool pausaCine = false;

    Node *inventario = NULL;
    int totalRecogidos = 0;

    InitWindow(800, 600, "Digimon");
    SetTargetFPS(60);

    //structura de los enemigos
    typedef struct{
        Rectangle caja; //posicion y tamaño
        float VelX; //px/s el signo dice hacia donde camina
        float limiteIzq; //el menor valor que puede tener caja.x
        float limiteDer; //el mayor valor que puede tener caja.x
        bool muerto; //true cuando lo golpean y ya no cuenta
    }Enemigo;
    

    Rectangle jugador = {380, 1060, 40, 80}; //(x,y,width y height)
    const int vidasMax = 6;
    int vidas = vidasMax, plataformaActual = -1, plataformaIgnorada = -1;
    float vel_Y = 0, gravedad = 1800, fuerzaSalto = 850, invulnerable = 0;
    float ataqueActivo = 0, ataqueEspera = 0;
    bool enSuelo = false, mirandoDerecha = true;
   
    //camara del mundo
    Camera2D camara = {0}; //declaracion de la camara, con un target el punto donde mira la camara
    camara.offset = (Vector2){400, 350}; //el punto de la pantalla donde se coloca el target
    camara.zoom = 1.0f; //zoom de la camara

    int filas = sizeof(mapa) / sizeof(mapa[0]);
    int cols = (int)TextLength(mapa[0]);
    float mundoAncho = cols * TILE, mundoAlto = filas * TILE;

    Rectangle solidos[MAX_SOLIDOS];
    int numSolidos = 0;
    Rectangle plataformas[MAX_PLAT];
    int numPlataformas = 0;
    Enemigo enemigos[MAX_ENEMIGOS];
    int numEnemigos = 0;
    Vector2 items[MAX_ITEMS];
    int numItems = 0;
    Vector2 inicio = {300, 1060}, posJefe = {0};

    //mapeado del mapa del juego (pedi ayuda a la IA para esta parte)
    for (int f = 0; f < filas; f++){
        for (int c = 0; c < cols; c++){
            char ch = mapa[f][c];
            if (ch == '#' || ch == '='){
                int ini = c;
                while (c + 1 < cols && mapa[f][c + 1] == ch) c++; // une los bloques seguidos
                Rectangle r = {ini * TILE, f * TILE, (c - ini + 1) * TILE, (ch == '#') ? TILE : 20};
                if (ch == '#') solidos[numSolidos++] = r;
                else plataformas[numPlataformas++] = r;
            }
            else if (ch == 'E'){
                int izq = c, der = c;
                while (izq > 0 && c - izq < 5 && mapa[f][izq - 1] != '#' && EsPiso(mapa[f + 1][izq - 1])) izq--;
                while (der < cols - 1 && der - c < 5 && mapa[f][der + 1] != '#' && EsPiso(mapa[f + 1][der + 1])) der++;
                float anchoEnemigo = 70;
                float altoEnemigo = 85;
                enemigos[numEnemigos++] = (Enemigo){{c * TILE, (f + 1) * TILE - altoEnemigo, anchoEnemigo, altoEnemigo}, 100, izq * TILE, der * TILE, false};
            }
            else if (ch == 'o') items[numItems++] = (Vector2){c * TILE + 20, f * TILE + 20};
            else if (ch == 'P') inicio = (Vector2){c * TILE, (f + 1) * TILE - 80};
            else if (ch == 'J') posJefe = (Vector2){c * TILE, (f + 1) * TILE};
        }
    }
    jugador.x = inicio.x;
    jugador.y = inicio.y;

    float anchoJefe = 160;
    float altoJefe = 200;
    Rectangle jefe = {posJefe.x, posJefe.y - altoJefe, anchoJefe, altoJefe};
    int vidaJefe = 10;
    float velJefe = 120;
    bool golpeConectado = false; //evita que un ataque reste vida en varias ocasiones
    float velYJefe = 0;
    float esperaSalto = 0; //tiempo para el siguiente salto

    // Temporizadores de expresiones del jefe
    float timerEnojado = 0.0f;
    float timerFeliz = 0.0f;

    bool jefeIntroVista = false; //la entrada solo se muestra una vez
    bool derrotaVista = false;   //true cuando termina la animacion de derrota
    int escenaJefe = 0;          //0 = ninguna, 1 = entrada, 2 = derrota
    float tEscenaJefe = 0;       //reloj de la escena del jefe

    float objetivoY = jugador.y + 10;
    float camY = objetivoY;

    float tiempoFinal = 0;
    const char *dialogosFinal[3] = {"Qu.... Que rayos fue todo eso....", "Fue una pesadilla...", "Mi computadora ya no enciende"};

    Vector2 itemsIniciales[MAX_ITEMS];
    int numItemsIniciales = numItems;
    for (int i = 0; i < numItems; i++) itemsIniciales[i] = items[i];
    int opcionFin = 0; //0 = continuar, 1 = salir

    //cargar imagenes
    Texture2D texProta = LoadTexture("assets/Prota_sentada.png");
    Texture2D spProta[SP_TOTAL];
    const char *rutasProta[SP_TOTAL] = {
        "assets/Prota_quieta.png", "assets/Prota_paso1.png", "assets/Prota_paso2.png",
        "assets/Prota_golpe.png", "assets/Prota_salto.png",
    };

    for (int i = 0; i < SP_TOTAL; i++){
        spProta[i] = LoadTexture(rutasProta[i]);
    }
    float animTiempo = 0; //reloj de la caminata

    Texture2D spEnemigo[2];
    spEnemigo[0] = LoadTexture("assets/Enemigo_paso1.png");
    spEnemigo[1] = LoadTexture("assets/Enemigo_paso2.png");

    //sistema para la tienda
    const int costoVida = 3;
    int opcionTienda = 0; //0 = comprar vida, 1 = volver
    const char *msgTienda = "";

    while (!WindowShouldClose() && !salir) {
        //input + lógica
        //menu principal
        if (estado == ESTADO_MENU){
            if (IsKeyPressed(KEY_DOWN)) opcionMenu = (opcionMenu + 1) %numOpciones;
            if (IsKeyPressed(KEY_UP)) opcionMenu = (opcionMenu + numOpciones - 1) % numOpciones;

            if (IsKeyPressed(KEY_ENTER)){
                if (opcionMenu == 0){
                    estado = ESTADO_CINEMATICA;
                    actual = &escenas[0];
                    tiempoEscena = 0;
                    pausaCine = false;
                }
                if (opcionMenu == 1) estado = ESTADO_JUEGO;
                if (opcionMenu == 2) salir = true;
            }

            BeginDrawing();
                ClearBackground(BLACK);
                DibujarTextoCentrado("Digimon Eater", 120, 60, RAYWHITE);
                for (int i = 0; i < numOpciones; i++){
                    Color color = (i == opcionMenu) ? YELLOW : RAYWHITE;
                    const char *texto = TextFormat("%s%s", (i == opcionMenu) ? ">" : " ", opciones[i]);
                    DibujarTextoCentrado(texto, 280 + i * 55, 30, color);
                }
            EndDrawing();
            continue;
        }

        if (estado == ESTADO_CINEMATICA){
            if (IsKeyPressed(KEY_P)) pausaCine = !pausaCine;
            if (!pausaCine) tiempoEscena += GetFrameTime();

            if (IsKeyPressed(KEY_LEFT)){
                if (actual->prev != NULL) actual = actual->prev;
                tiempoEscena = 0;
            }
            if (IsKeyPressed(KEY_RIGHT) || tiempoEscena >= actual->duracion){
                if (actual->next != NULL){
                    actual = actual->next;
                    tiempoEscena = 0;
                }else {
                    estado = ESTADO_JUEGO;
                    tiempoEscena = 0;
                }
            }
            if (IsKeyPressed(KEY_ENTER)) estado = ESTADO_JUEGO;

            //cuenta cuantos dialogos tiene cada escena y reparte el tiempo entre ellas
            int numDialogos = 0;
            while (numDialogos < 4 && actual->dialogos[numDialogos] != NULL){
                numDialogos++;
            }
            float parte = actual->duracion / numDialogos;
            int d = (int)(tiempoEscena / parte);
            if (d > numDialogos - 1) d = numDialogos - 1;

            BeginDrawing();
                ClearBackground(BLACK);
                int idx = (int)(actual - escenas); //numero de escena: 0 a 4
                if (idx >= 1 && idx <= 3){
                    DibujarPantalla(idx, tiempoEscena);
                }else if (idx == 4){ //absorcion (habitacion con zoom hacia el monitor)
                    float k = tiempoEscena / actual->duracion; //avance de 0 a 1
                    float kz = fminf(k * 2.5f, 1.0f); //zoom 2.5 veces mas rapido
                    Camera2D cz = {0};
                    cz.offset = (Vector2){400, 300};
                    cz.target = (Vector2){400 + (550 - 400) * kz, 300 + (192 - 300) * k};
                    cz.zoom = 1.0f + 3.0f * kz;
                    BeginMode2D(cz);
                        DibujarHabitacion(texProta);
                    EndMode2D();
                    if (k > 0.8f) DrawRectangle(0, 0, 800, 600, Fade(WHITE, (k - 0.8f) / 0.2f)); //destello final
                }else {
                    DibujarHabitacion(texProta);
                }

                DibujarBurbuja(actual->dialogos[d], tiempoEscena - d * parte);
                if (pausaCine) DibujarTextoCentrado("PAUSA", 30, 30, YELLOW);
            EndDrawing();

            continue;
        }
        
        if (estado == ESTADO_GAMEOVER){
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) opcionFin = 1 -opcionFin;

            if (IsKeyPressed(KEY_ENTER)){
                if (opcionFin == 0) estado = ESTADO_JUEGO;
                else{
                    estado = ESTADO_MENU;
                    while (inventario != NULL){
                        Node *current = inventario;
                        inventario = inventario->next;
                        free(current);
                    }
                    totalRecogidos = 0;
                    numItems = numItemsIniciales;
                    for (int i = 0; i < numItems; i++){
                        items[i] = itemsIniciales[i];
                    }
                }
            }

            BeginDrawing();
                ClearBackground(BLACK);
                DibujarTextoCentrado("GAME OVER", 150, 60, RED);
                DibujarTextoCentrado("Continuar", 300, 30, opcionFin == 0 ? YELLOW : RAYWHITE);
                DibujarTextoCentrado("Salir", 355, 30, opcionFin == 1 ? YELLOW : RAYWHITE);
            EndDrawing();
            continue;
        }

        if (estado == ESTADO_FINAL){
            tiempoFinal += GetFrameTime();

            if(tiempoFinal >= 18 && IsKeyPressed(KEY_ENTER)){
                estado = ESTADO_MENU;
                while (inventario != NULL){
                    Node *current = inventario;
                    inventario = inventario->next;
                    free(current);
                }
                totalRecogidos = 0;
                numItems = numItemsIniciales;
                for (int i = 0; i < numItems; i++){
                    items[i] = itemsIniciales[i];
                }
            }
            BeginDrawing();
                ClearBackground(BLACK);
                if (tiempoFinal < 15){
                    DibujarHabitacion(texProta);
                    if (tiempoFinal >= 3){
                        int d = (int)((tiempoFinal - 3) / 4); //dialogo actual
                        if (d > 2) d = 2;
                        DibujarBurbuja(dialogosFinal[d], tiempoFinal - 3 - d * 4);
                    }
                    if (tiempoFinal < 3){
                        DrawRectangle(0, 0, 800, 600, Fade(WHITE, 1 - tiempoFinal / 3)); //destello
                    }
                }else {
                    DibujarTextoCentrado("FIN", 240, 80, RAYWHITE);
                    if (tiempoFinal >= 18){
                        DibujarTextoCentrado("o no?", 340, 30, GRAY);
                        DibujarTextoCentrado("Presiona ENTER", 540, 30, DARKGRAY);
                    }
                }
            EndDrawing();

            continue;
        }

        if (estado == ESTADO_TIENDA){
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) opcionTienda = 1 -opcionTienda;
            if (IsKeyPressed(KEY_S)) estado = ESTADO_JUEGO;

            if (IsKeyPressed(KEY_ENTER)){
                if (opcionTienda == 0){
                    if (vidas >= vidasMax){
                        msgTienda = "Ya tienes la vida al maximo";
                    }else if (totalRecogidos < costoVida){
                        msgTienda = "No te alcanzan las monedas";
                    }else {
                        for (int i = 0; i < costoVida; i++){
                            Node *current = inventario;
                            inventario = inventario->next;
                            free(current);
                        }
                        totalRecogidos -= costoVida;
                        vidas++;
                        msgTienda = "Compraste una vida";
                    }
                }else {
                    estado = ESTADO_JUEGO;
                }
            }

            BeginDrawing();
                ClearBackground(BLACK);
                DibujarTextoCentrado("TIENDA", 80, 60,  GOLD);
                DibujarTextoCentrado(TextFormat("Monedas: %d", totalRecogidos), 170, 30, RAYWHITE);
                DibujarTextoCentrado(TextFormat("Vidas: %d / %d", vidas, vidasMax), 210, 30, GREEN);
                DibujarTextoCentrado(TextFormat("Comprar vida (%d monedas)", costoVida), 300, 30, opcionTienda == 0 ? YELLOW : RAYWHITE);
                DibujarTextoCentrado("Volver", 355, 30, opcionTienda == 1 ? YELLOW : RAYWHITE);
                DibujarTextoCentrado(msgTienda, 450, 24, SKYBLUE);
            EndDrawing();
            continue;
        }

        //incio del sistema del juego
        float dt = GetFrameTime(); //tiempo en segundos que tardo el frame aneterior (unos 0.016 a 60 FPS)
        float dx = 0; //cuanto me muevo en este frame
        Rectangle golpe = {0};
        if (IsKeyDown(KEY_LEFT)){
            dx -= 300 * dt;
            mirandoDerecha = false;
        }
        if (IsKeyDown(KEY_RIGHT)){
            dx += 300 * dt;
            mirandoDerecha = true;
        }

        if (!pausado && IsKeyPressed(KEY_T) && escenaJefe == 0){
            estado = ESTADO_TIENDA;
            opcionTienda = 0;
            msgTienda = "";
            continue;
        }

        //primera aparición del jefe
        Rectangle vista = {camara.target.x - camara.offset.x, camara.target.y - camara.offset.y, 800, 600};
        if (!pausado && escenaJefe == 0 && !jefeIntroVista && vidaJefe > 0 && CheckCollisionRecs(vista, jefe)){
            jefeIntroVista = true;
            escenaJefe = 1;
            tEscenaJefe = 0;
        }

        if (IsKeyPressed(KEY_P)) pausado = !pausado;
        if (!pausado && escenaJefe == 0){
            if (timerEnojado > 0.0f) timerEnojado = fmaxf(0.0f, timerEnojado - dt);
            if (timerFeliz > 0.0f) timerFeliz = fmaxf(0.0f, timerFeliz - dt);

            jugador.x += dx;

            //solo avanza si caminas en el suelo
            if (dx != 0 && enSuelo){
                animTiempo += dt;
            }else {
                animTiempo = 0;
            }

            //evita que el jugador salga de los limites del mapa
            if (jugador.x < 0) jugador.x = 0;
            if (jugador.x + jugador.width >mundoAncho) jugador.x = mundoAncho - jugador.width;

            for (int i = 0; i < numSolidos; i++){
                if (CheckCollisionRecs(jugador, solidos[i])){
                    if (dx > 0){
                        jugador.x = solidos[i].x - jugador.width; //iba a la derecha, me pego por su lado izquierdo
                    }else if(dx < 0){
                        jugador.x = solidos[i].x + solidos[i].width; //iba por la izquierda, me pego a su lado derecho
                    }
                }  
            }
        

            if (IsKeyDown(KEY_DOWN) && IsKeyPressed(KEY_SPACE) && enSuelo && plataformaActual >= 0){ //apaga la colision de la plataforma
                plataformaIgnorada = plataformaActual; //bajar, deja de detectar la plataforma
            }else if (((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP)) && enSuelo)){ //salta solo si estas en el piso
                vel_Y = -fuerzaSalto; //negativo = hacia arriba
            }

            float yAnterior = jugador.y + jugador.height; //revisa donde esta el personaje antes de moverse
        
            //gravedad
            vel_Y += gravedad *dt; //la gravedad aumenta la velocidad
            jugador.y += vel_Y * dt; //la velocidad mueve al jugador

        
            enSuelo = false;
            plataformaActual = -1; //asumimos que no estamos en ninguna plataforma

            //revisa las colisiones en y de los solidos
            for (int i = 0; i < numSolidos; i++){
                if (CheckCollisionRecs(jugador, solidos[i])){
                    if (vel_Y > 0){
                        jugador.y =solidos[i].y - jugador.height; //cayendo aterriza encima
                        enSuelo = true;
                    }else if (vel_Y < 0){
                        jugador.y = solidos[i].y + solidos[i].height; //subiendo pega con la cabeza
                    }
                    vel_Y = 0;
                }
            }

            //revisa cada superficie (incluido el propio suelo)
            for (int i = 0; i < numPlataformas; i++){
                if (i == plataformaIgnorada) continue; //salto esta plataforma, no choco con ella
                bool cayendo = vel_Y > 0; //solo es aterriza si estas cayendo, no debe frenarte si saltas debajo de ella
                bool veniaPorEncima = yAnterior <= plataformas[i].y; //¿en el frame anterior tus pies estan arriba de la plataforma?
                if (cayendo && veniaPorEncima && CheckCollisionRecs(jugador, plataformas[i])){ //eel jugador choca con el suelo y venia por encima???
                    jugador.y = plataformas[i].y - jugador.height;
                    vel_Y = 0; //deja de caer y queda sobre el suelo
                    enSuelo = true; //esta sobre el suelo
                    plataformaActual = i; //guardo la plataforma en la que cai
                }
            }

            if (plataformaIgnorada != -1 && !CheckCollisionRecs(jugador, plataformas[plataformaIgnorada])){
                plataformaIgnorada = -1; //ya la atravese completa, vuelve a funcionar (vuelve a encender la plataforma)
            }

            //sistema de ataque del jugador
            if (ataqueActivo > 0) ataqueActivo -= dt;
            if (ataqueEspera > 0) ataqueEspera -= dt;

            if (IsKeyPressed(KEY_Z) && ataqueEspera <= 0){
                ataqueActivo = 0.15f; //el golpe existe 0.15s
                ataqueEspera = 0.40f; //no puede golpear otra vez hasta despues de 0.4s
                golpeConectado = false;
            }

            if (ataqueActivo > 0){
                golpe = (Rectangle){
                    mirandoDerecha ? jugador.x + jugador.width : jugador.x - 50, //pegado al lado hacia donde mira
                    jugador.y + 15, //a la altura del torso
                    50, 50
                };
                for (int i = 0; i < numEnemigos; i++){
                    if (!enemigos[i].muerto && CheckCollisionRecs(golpe, enemigos[i].caja)){
                        enemigos[i].muerto = true;
                    }
                }
                if (vidaJefe > 0 && !golpeConectado && CheckCollisionRecs(golpe, jefe)){ //se encarga de hacer daño al jefe
                    vidaJefe--; //le quita vidas al jefe
                    golpeConectado = true; //cambia el estado del golpe
                    timerEnojado = 0.6f;
                    timerFeliz = 0.0f;
                }
            }

            //movimiento de los enemigos de lado a lado
            for (int i = 0; i < numEnemigos; i++){
                Enemigo *e = &enemigos[i]; //atajo/puntero para no escribir enemigos[i] en cada ocasion
                if (e->muerto) continue; //si el enemigo esta muerto no hace falta moverlo
                e->caja.x += e->VelX *dt;

                if (e->caja.x < e->limiteIzq){
                    e->caja.x = e->limiteIzq; //lo regreso al limite para que no se pase
                    e->VelX = -e->VelX; //y le doy la vuelta
                }

                if (e->caja.x > e->limiteDer){
                    e->caja.x = e->limiteDer; //lo regreso al limite para que no se pase
                    e->VelX = -e->VelX; //y le doy la vuelta
                }
            }

            //sistema de colision y daño de los enemigos al jugador
            if (invulnerable > 0) invulnerable -= dt; //el tiempo corre

            for (int i = 0; i < numEnemigos; i++){
                if (!enemigos[i].muerto && invulnerable <= 0 && CheckCollisionRecs(jugador, enemigos[i].caja)){
                    vidas--; //si colisiono con un enemigo pierdo vidas
                    invulnerable = 1.5f; //deben pasar 1.5s sin poder recibir más daño
                }
            }

            //comportamiento del jefe
            if (vidaJefe > 0){
                float multiplicador = (vidaJefe <= 5) ? 1.8f : 1.0f; //desplazamiento del jefe
                jefe.x += velJefe * multiplicador * dt; //aumeenta poco a poco la velocidad
                if (jefe.x < posJefe.x - 200){
                    jefe.x = posJefe.x - 200;
                    velJefe = 120;
                }
                if (jefe.x > posJefe.x + 200){
                    jefe.x = posJefe.x + 200;
                    velJefe = -120;
                }
                
                float sueloJefe = posJefe.y - jefe.height; //"y" del jefe cuando esta en el suelo

                if (vidaJefe <= 5){
                    esperaSalto -= dt;
                    if (esperaSalto <= 0 && jefe.y >= sueloJefe){
                        velYJefe = -950; //mas negativo = salto mas alto
                        esperaSalto = 2.0f;
                    }
                }

                velYJefe += gravedad * dt;
                jefe.y += velYJefe * dt;

                if (jefe.y >= sueloJefe){ //aterrizar
                    jefe.y = sueloJefe;
                    velYJefe = 0;
                }

                if (invulnerable <= 0 && CheckCollisionRecs(jugador, jefe)){ //daña al jugador
                    vidas--;
                    invulnerable = 1.5f;
                    timerFeliz = 0.7f;
                    timerEnojado = 0.0f;
                }
            }

            //detecta la derrota del jefe
            if (vidaJefe <= 0 && !derrotaVista && escenaJefe == 0){
                escenaJefe = 2;
                tEscenaJefe = 0;
            }

            //que pasa si las vidas llegan a 0 (cambiar por una pantalla de game over)
            if (vidas <= 0 || (vidaJefe <= 0 && derrotaVista)){ //la vistoria solo reinicia cuando la animación ya termino
                estado = (vidaJefe <= 0) ? ESTADO_FINAL : ESTADO_GAMEOVER;
                opcionFin = 0;
                vidas = vidasMax;
                jugador.x = inicio.x;
                jugador.y = inicio.y;
                vel_Y = 0;
                invulnerable = 0;
                ataqueActivo = 0;
                ataqueEspera = 0;
                plataformaIgnorada = -1;
                objetivoY = jugador.y + 10;
                camY = objetivoY;
                for (int i = 0; i < numEnemigos; i++){
                    enemigos[i].muerto = false;
                }
                if (vidaJefe <= 0) jefeIntroVista = false; //nueva partida: la entrada vuelve a verse
                vidaJefe = 10;
                escenaJefe = 0;
                derrotaVista = false;
                jefe.x = posJefe.x;
                jefe.y = posJefe.y - jefe.height;
                velYJefe = 0;
                esperaSalto = 0;
                timerEnojado = 0.0f;
                timerFeliz = 0.0f;
                tiempoFinal = 0;
            }

            //recoger items
            for (int i = 0; i < numItems; i++){
                if (CheckCollisionCircleRec(items[i], 20, jugador)){
                    Node * newNode = (Node*) malloc(sizeof(Node));
                    if (!newNode) break;
                    newNode->pos = items[i];
                    newNode->next = inventario;
                    inventario = newNode;
                    totalRecogidos++; //suma al total de items recogidos
                    items[i] = items[--numItems];
                    i--; //revisa el que aca de llegar a esta posicion
                }
            }  

            //la camara vertical solo cambia de altura cuando estoy parado en algo
            if (enSuelo) objetivoY = jugador.y + 10;
            //o cuando caiga tanto que me acerco al borde de abajo de la pantalla
            if (jugador.y + jugador.height > camY + (600 - camara.offset.y) - 60) objetivoY = jugador.y + 10;

            camY += (objetivoY - camY) * 6 * dt; //se desliza hacia objetivoY (6 = rapidez)

            camara.target = (Vector2){
                jugador.x + jugador.width / 2, //en x sigue siempre al jugador
                camY //en y sigue a camY, no al jugador
            };

            //evita que la camara muestre cosas que esten fuera del mundo
            float minX = camara.offset.x;
            float maxX = mundoAncho - (800 - camara.offset.x);
            float minY = camara.offset.y;
            float maxY = mundoAlto - (600 - camara.offset.y);
            if (camara.target.x  < minX) camara.target.x = minX;
            if (camara.target.x  > maxX) camara.target.x = maxX;
            if (camara.target.y  < minY) camara.target.y = minY;
            if (camara.target.y  > maxY) camara.target.y = maxY;
        }

        if (escenaJefe != 0 && !pausado){
            tEscenaJefe += GetFrameTime();
            if (escenaJefe == 1 && tEscenaJefe >= 2.0f) escenaJefe = 0; //termina la entrada
            if (escenaJefe == 2 && tEscenaJefe >= 3.0f){
                escenaJefe = 0;
                derrotaVista = true; //el siguiente frame activa el reinicio y pasa a la escena final
            }
        }

        if (escenaJefe != 0){
            float dtc = GetFrameTime();
            //el centro del jefe es el punto que queremos ver
            float objX = jefe.x + jefe.width / 2;
            float objY = jefe.y + jefe.height / 2;

            //desliza la camara suavemente hacia el jefe (4 = rapidez)
            camara.target.x += (objX - camara.target.x) * 4 * dtc;
            camara.target.y += (objY - camara.target.y) * 4 * dtc;

            //acerca un poco la camara para que el jefe se vea mas grande
            camara.zoom += (1.3f - camara.zoom) * 4 * dtc;
        }else if (camara.zoom != 1.0f){
            camara.zoom += (1.0f - camara.zoom) * 6 * GetFrameTime();
            if (fabsf(camara.zoom - 1.0f) < 0.01f) camara.zoom = 1.0f;
        }

        //dibujo
        BeginDrawing();
            ClearBackground(RAYWHITE);
            BeginMode2D(camara); //desde aquí dibujo "en el mundo": coordenadas del mapa. (le pregunte a la IA sobre que hace)
                for (int i = 0; i < numPlataformas; i++){ //dibujas las plataformas
                    DrawRectangleRec(plataformas[i], DARKGRAY);
                }
                for (int i = 0; i < numSolidos; i++){ //dibujas las solidos y el suelo
                    DrawRectangleRec(solidos[i], BROWN);
                }
                for (int i = 0; i < numEnemigos; i++){
                    if (!enemigos[i].muerto){
                        int cuadro = ((int)(GetTime() * 6) + i) % 2; //6 cambios por segundo
                        Rectangle c = enemigos[i].caja;
                        DibujarSprite(spEnemigo[cuadro], c.x + c.width / 2, c.y + c.height, c.height, enemigos[i].VelX < 0);
                    }
                }
                for (int i = 0; i < numItems; i++){
                    DrawCircleV(items[i], 20, GOLD);
                    DrawCircleLines((int)items[i].x, (int)items[i].y, 16, ORANGE);
                    DrawCircleLines((int)items[i].x, (int)items[i].y, 17, ORANGE);
                    DrawCircleLines((int)items[i].x, (int)items[i].y, 18, ORANGE);
                    DrawCircleLines((int)items[i].x, (int)items[i].y, 19, ORANGE);
                    DrawCircleLines((int)items[i].x, (int)items[i].y, 20, ORANGE);
                }
                if (vidaJefe > 0 || escenaJefe == 2){ //se encarga de dibujar al jefe
                    ExpresionTipo expActual = EXP_NEUTRAL;
                    if (timerEnojado > 0.0f){
                        expActual = EXP_ENOJADO;
                    }else if (timerFeliz > 0.0f){
                        expActual = EXP_FELIZ;
                    }else if (vidaJefe <= 3){
                        expActual = EXP_TRISTE;
                    }

                    Rectangle cajaJefe = jefe;
                    bool visible = true;
                    if (escenaJefe == 1){
                        expActual = EXP_ENOJADO;
                        cajaJefe.x += sinf(tEscenaJefe * 60) * 4; //tiembla
                    }
                    if (escenaJefe == 2){
                        expActual = EXP_TRISTE;
                        float escala = 1.0f - tEscenaJefe / 3.0f; //se encoge hasta desaparecer
                        cajaJefe.width = jefe.width * escala;
                        cajaJefe.height = jefe.height * escala;
                        cajaJefe.x = jefe.x + (jefe.width - cajaJefe.width) / 2;
                        cajaJefe.y = jefe.y + jefe.height - cajaJefe.height;
                        visible = ((int)(tEscenaJefe * 10) % 2 == 0); //parpadea
                    }

                    if (visible){
                        DibujarRostroJefe(cajaJefe, expActual);
                        if (vidaJefe <= 5) DibujarAristasGrafo(cajaJefe, Fade(BLACK, 0.35f));
                    }
                }
                if (invulnerable <= 0 || (int)(invulnerable * 10) % 2 == 0){ //parpadea si un enemigo colisiono con el jugador
                    //dibuja al jugador
                    SpriteProta frame = SP_PARADA;
                    if (ataqueActivo > 0){
                        frame = SP_GOLPE;
                    }else if (!enSuelo){
                        frame = SP_SALTO;
                    }else if (dx != 0){
                        frame = ((int)(animTiempo * 8) % 2 == 0) ? SP_PASO1 : SP_PASO2; //alterna los pasos de personaje
                    }
                    DibujarSprite(spProta[frame], jugador.x + jugador.width / 2, jugador.y + jugador.height, 120, !mirandoDerecha);
                }
            EndMode2D(); //desde aquí dibujo "en la pantalla": coordenadas de la ventana (le pregunte a la IA que hace)
            DrawText("VIDAS", 10, 10, 20, BLACK);
            DrawRectangle(90, 12, vidasMax * 30, 16, LIGHTGRAY);
            DrawRectangle(90, 12, vidas * 30, 16, GREEN);
            DrawText(TextFormat("Monedas: %d", totalRecogidos), 10, 35, 20, BLACK);
            DrawText("T: tienda", 10, 60, 16, DARKGRAY);
            //DrawText(TextFormat("intro:%d  escena:%d", jefeIntroVista, escenaJefe), 10, 80, 16, RED);
            if (vidaJefe > 0 && jefeIntroVista && jugador.x > posJefe.x - 600){ //se encarga de dibujar la barra de vida cuando el jugador esta cerca
                float llenado = (escenaJefe == 1) ? fminf(tEscenaJefe / 1.5f, 1.0f) : 1.0f;
                DrawText("JEFE", 200, 560, 20, BLACK);
                DrawRectangle(260, 562, (int)(vidaJefe * 30 * llenado), 16, PURPLE);
            }
            if (escenaJefe == 1 && (int)(tEscenaJefe * 6) % 2 == 0) DibujarTextoCentrado("JEFE", 120, 60, RED);
            if (pausado){
                DrawRectangle(0, 0, 800, 600, Fade(BLACK, 0.5f));
                DibujarTextoCentrado("PAUSA", 260, 50, RAYWHITE);
            }
        EndDrawing();
    }
    //liberar memoria de la lista
    while (inventario != NULL){
        Node *current = inventario;
        inventario = inventario->next;
        free(current);
    }

    liberar_grafo();

    //liberar texturas de la animaciion
    UnloadTexture(texProta);

    //liberar textura de la protagonista
    for (int i = 0; i < SP_TOTAL; i++){
        UnloadTexture(spProta[i]);
    }
    
    //liberar textura de los enemigos comunes
    UnloadTexture(spEnemigo[0]);
    UnloadTexture(spEnemigo[1]);

    CloseWindow();
    return 0;
}
