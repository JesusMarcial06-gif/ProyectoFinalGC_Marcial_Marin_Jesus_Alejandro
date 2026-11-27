#include "raylib.h"

int main(void) {
    InitWindow(800, 600, "Digimon");
    SetTargetFPS(60);

    Rectangle jugador = {380, 520, 40, 80};
    int vidas = 3;
    float vel_Y = 0, suelo = 540, gravedad = 1800, fuerzaSalto = 850;
    bool enSuelo = false;

    while (!WindowShouldClose()) {
        // 1) Input + lógica
        float dt = GetFrameTime(); //tiempo en segundos que tardo el frame aneterior (unos 0.016 a 60 FPS)
        if (IsKeyDown(KEY_LEFT))  jugador.x -= 300 * dt;
        if (IsKeyDown(KEY_RIGHT)) jugador.x += 300 * dt;

        if (((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP)) && enSuelo)){ //salta solo si estas en el piso
            vel_Y = -fuerzaSalto; //negativo = hacia arriba
        }
        
        //gravedad
        vel_Y += gravedad *dt; //la gravedad aumenta la velocidad
        jugador.y += vel_Y * dt; //la velocidad mueve al jugador

        //suelo del mundo
        enSuelo = false;
        if (jugador.y + jugador.height > suelo){ //los pies pasaron el piso
            jugador.y = suelo - jugador.height; //lo colocan justo encima
            vel_Y = 0; //deja de caer y queda sobre el suelo
            enSuelo = true; //esta sobre el suelo
        }
        
        // 2) Dibujo
        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawRectangle(0, suelo, 800, 60, DARKGRAY); //dibuja el piso
            DrawRectangleRec(jugador, BLUE);
            DrawText(TextFormat("Vidas: %d", vidas), 10, 10, 20, BLACK);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
