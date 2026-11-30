#include "raylib.h"

int main(void) {
    InitWindow(800, 600, "Digimon");
    SetTargetFPS(60);

    Rectangle jugador = {380, 1060, 40, 80};
    int vidas = 3;
    float vel_Y = 0, gravedad = 1800, fuerzaSalto = 850;
    bool enSuelo = false;

    float mundoAncho = 2000;
    float mundoAlto = 1200;

    //estructura del suelo y plataformas las cuales son rectangulos
    Rectangle plataformas[] = {
        {0, 1140, mundoAncho, 60}, //suelo real
        {150, 1020, 200, 20}, //plataforma 1
        {450, 900, 200, 20}, //plataforma 2
        {900,  1020, 200, 20}, //plataforma 3
        {1300, 920, 250, 20}, //plataforma 4
        {700,  780,  200, 20}, //plataforma 5
    };
    int numPlataformas = sizeof(plataformas) / sizeof(plataformas[0]); //cuenta cuántas plataformas hay

    //camara del mundo
    Camera2D camara = {0}; //declaracion de la camara, con un target el punto donde mira la camara
    camara.offset = (Vector2){400, 350}; //el punto de la pantalla donde se coloca el target
    camara.zoom = 1.0f; //zoom de la camara

    float objetivoY = jugador.y + 10;
    float camY = objetivoY;

    while (!WindowShouldClose()) {
        // 1) Input + lógica
        float dt = GetFrameTime(); //tiempo en segundos que tardo el frame aneterior (unos 0.016 a 60 FPS)
        if (IsKeyDown(KEY_LEFT))  jugador.x -= 300 * dt;
        if (IsKeyDown(KEY_RIGHT)) jugador.x += 300 * dt;

        //evita que el jugador salga de los limites del mapa
        if (jugador.x < 0) jugador.x = 0;
        if (jugador.x + jugador.width >mundoAncho) jugador.x = mundoAncho - jugador.width;

        if (((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP)) && enSuelo)){ //salta solo si estas en el piso
            vel_Y = -fuerzaSalto; //negativo = hacia arriba
        }

        float yAnterior = jugador.y + jugador.height; //revisa donde esta el personaje antes de moverse
        
        //gravedad
        vel_Y += gravedad *dt; //la gravedad aumenta la velocidad
        jugador.y += vel_Y * dt; //la velocidad mueve al jugador

        //revisa cada superficie (incluido el propio suelo)
        enSuelo = false;
        for (int i = 0; i < numPlataformas; i++){
            bool cayendo = vel_Y > 0; //solo es aterriza si estas cayendo, no debe frenarte si saltas debajo de ella
            bool veniaPorEncima = yAnterior <= plataformas[i].y; //¿en el frame anterior tus pies estan arriba de la plataforma?
            if (cayendo && veniaPorEncima && CheckCollisionRecs(jugador, plataformas[i])){ //eel jugador choca con el suelo y venia por encima???
                jugador.y = plataformas[i].y - jugador.height;
                vel_Y = 0; //deja de caer y queda sobre el suelo
                enSuelo = true; //esta sobre el suelo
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

        // 2) Dibujo
        BeginDrawing();
            ClearBackground(RAYWHITE);
            BeginMode2D(camara); //desde aquí dibujo "en el mundo": coordenadas del mapa. (le pregunte a la IA sobre que hace)
                for (int i = 0; i < numPlataformas; i++){ //dibujas las plataformas y el suelo
                    DrawRectangleRec(plataformas[i], DARKGRAY);
                }
                DrawRectangleRec(jugador, BLUE);
            EndMode2D(); //desde aquí dibujo "en la pantalla": coordenadas de la ventana (le pregunte a la IA que hace)
            DrawText(TextFormat("Vidas: %d", vidas), 10, 10, 20, BLACK);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
