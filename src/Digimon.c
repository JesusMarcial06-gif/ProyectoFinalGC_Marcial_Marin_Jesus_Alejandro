#include "raylib.h"
#include <stdlib.h>
#define TILE 40
#define MAX_SOLIDOS 600
#define MAX_PLAT 200
#define MAX_ENEMIGOS 50
#define MAX_ITEMS 100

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
"#######....,..##...............................................................#####################################################################################",
"#######...,...##..................................###..........................#####################################################################################",
"#######..,....##..................................###...====...................#####################################################################################",
"#######.,.o..###...#........o.....................###..........................#####################################################################################",
"#######......###...#.....E..........E.............###...................E......#####################################################################################",
"####################################################################################################################################################################"
};

static bool EsPiso(char c){ return c == '#' || c == '='; }

typedef enum {ESTADO_MENU, ESTADO_CINEMATICA, ESTADO_JUEGO, ESTADO_GAMEOVER, ESTADO_FINAL} EstadoJuego;

static void DibujarTextoCentrado(const char *texto, int y, int tam, Color color){
    DrawText(texto, (800 - MeasureText(texto, tam)) / 2, y, tam, color);
}

static void DibujarBurbuja(const char *texto, float t){
    Rectangle r = {50, 430, 700, 120};
    DrawRectangleRounded(r, 0.3f, 8, RAYWHITE);
    DrawText(TextSubtext(texto, 0, (int)(t * 30)), 75, 455, 20, BLACK);
}

//lista simple para las monedas (items)
typedef struct Node{
    Vector2 pos;
    struct Node *next;
}Node;

typedef struct Escena{
    const char *titulo;
    const char *dialogos[3];
    float duracion;
    struct Escena *next;
    struct Escena *prev;
} Escena;

Escena escenas[] = {
    {"Habitación", {"Hoy es igual que la noche anterior, que aburrido.....", "busquemos un poco algo en internet", "algo para matar el tiempo."}, 20},
    {"Foros", {"Foro de juegos.... ¿que es esto?", "Hay gente hablando sobre \nmounstruos salir de la pantalla", "la gente ya no sabe que inventar."}, 20},
    {"Archivo", {"Oye, ¿que es esto?", "Se instalo solo", "Esa cosa se esta iniciando", "Todo se mueve solo..."}, 20},
    {"Alertas", {"ALERTA: acceso no autorizado", "ALERTA: puerta trasera abierta", "¿Que rayos es esto?", "Por favor... apagate"}, 20},
    {"Absorcion", {"La pantalla me esta...", "AAAAH!...", "Ayudaaaaa", "...Donde estoy???"}, 20}
};

int numEscenas = sizeof(escenas) / sizeof(escenas[0]);

int main(void) {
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
                enemigos[numEnemigos++] = (Enemigo){{c * TILE, (f + 1) * TILE - 50, 40, 50}, 100, izq * TILE, der * TILE, false};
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

    float objetivoY = jugador.y + 10;
    float camY = objetivoY;

    Vector2 itemsIniciales[MAX_ITEMS];
    int numItemsIniciales = numItems;
    for (int i = 0; i < numItems; i++) itemsIniciales[i] = items[i];
    int opcionFin = 0; //0 = continuar, 1 = salir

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
                DibujarTextoCentrado("MI JUEGO", 120, 60, RAYWHITE);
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

            float parte = actual->duracion / 3; //tiempo de cada dialogo
            int d = (int)(tiempoEscena / parte);
            if (d > 2) d = 2;

            BeginDrawing();
                ClearBackground(BLACK);
                DibujarTextoCentrado(actual->titulo, 200, 40, SKYBLUE); //fondo de prueba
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
            if (IsKeyPressed(KEY_ENTER)){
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
                DibujarTextoCentrado("ANIMACION FINAL (pendiente)", 250, 30, RAYWHITE);
                DibujarTextoCentrado("Presiona ENTER", 330, 20, GRAY);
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

        if (IsKeyPressed(KEY_P)) pausado = !pausado;
        if (!pausado){

            jugador.x += dx;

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
                }
            }

            //que pasa si las vidas llegan a 0 (cambiar por una pantalla de game over)
            if (vidas <= 0 || vidaJefe <= 0){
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
                vidaJefe = 10;
                jefe.x = posJefe.x;
                jefe.y = posJefe.y - jefe.height;
                velYJefe = 0;
                esperaSalto = 0;
            }

            //recoger items
            for (int i = 0; i < numItems; i++){
                if (CheckCollisionCircleRec(items[i], 10, jugador)){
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
                    if (!enemigos[i].muerto) DrawRectangleRec(enemigos[i].caja, RED);
                }
                for (int i = 0; i < numItems; i++){
                    DrawCircleV(items[i], 10, GOLD);
                }
                if (vidaJefe > 0) DrawRectangleRec(jefe, PURPLE); //se encarga de dibujar al jefe
                if (invulnerable <= 0 || (int)(invulnerable * 10) % 2 == 0){ //parpadea si un enemigo colisiono con el jugador
                    DrawRectangleRec(jugador, BLUE);
                    if (ataqueActivo > 0) DrawRectangleRec(golpe, Fade(YELLOW, 0.6f));
                }
            EndMode2D(); //desde aquí dibujo "en la pantalla": coordenadas de la ventana (le pregunte a la IA que hace)
            DrawText("VIDAS", 10, 10, 20, BLACK);
            DrawRectangle(90, 12, vidasMax * 30, 16, LIGHTGRAY);
            DrawRectangle(90, 12, vidas * 30, 16, GREEN);
            DrawText(TextFormat("Monedas: %d", totalRecogidos), 10, 35, 20, BLACK);
            if (vidaJefe > 0 && jugador.x > posJefe.x - 600){ //se encarga de dibujar la barra de vida cuando el jugador esta cerca
                DrawText("JEFE", 200, 560, 20, BLACK);
                DrawRectangle(260, 562, vidaJefe * 30, 16, PURPLE);
            }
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
    
    CloseWindow();
    return 0;
}
