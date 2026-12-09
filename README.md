# ProyectoFinalGC_Marcial_Marin_Jesus_Alejandro
Juego 2D hecho en C con raylib (proyecto "Digimon").
## Clonar el repositorio
Para clonar el repositorio, escribe en consola:
```bash
git clone https://github.com/JesusMarcial06-gif/ProyectoFinalGC_Marcial_Marin_Jesus_Alejandro/
```
## Actualizar el repositorio local
Para descargar y aplicar los cambios nuevos:
```bash
git pull
```
Para descargar la versión más reciente del repositorio remoto **sin alterar** los archivos locales:
```bash
git fetch origin
```
## Descartar cambios locales
Sobrescribe los archivos locales y descarta cualquier modificación o commit local para que queden iguales a los del repositorio remoto. **Esto borra todos los cambios hechos localmente.**
```bash
git reset --hard origin/main
```
-----------------------------------------------------------------
## Dependencias

Compilador de C (GCC / MinGW-w64)
[raylib](https://www.raylib.com/) (biblioteca gráfica)
Git

> En Windows, la forma más sencilla es instalar raylib con su instalador oficial, que ya incluye el compilador (w64devkit) y VS Code configurado.

## Estructura
- `Digimon.c`: código fuente del juego.
- `assets/`: sprites de la protagonista y los enemigos.

## Compilación
Desde la carpeta raíz del proyecto:
**Windows (MinGW):**
```bash
gcc Digimon.c -o Digimon.exe -lraylib -lopengl32 -lgdi32 -lwinmm && .\Digimon.exe
```
**Linux:**
```bash
gcc Digimon.c -o Digimon  -lraylib && ./Digimon
```
Para ejecutar:
```bash
./bin/Digimon.exe
```
# Digimon Eater
Juego de plataformas 2D hecho en C con [raylib](https://www.raylib.com/).
Proyecto final de Graficación por Computadora – Jesús Alejandro Marcial Marín.

## Descripción
Una noche aburrida, la protagonista busca algo en internet y descubre un
archivo que se instala solo. La pantalla la absorbe y debe abrirse paso por
el mundo digital, recolectando monedas, esquivando o derrotando enemigos y
enfrentando a un jefe final.

## Mecánicas
- Golpea a los enemigos comunes para eliminarlos de un golpe.
- Recoge monedas y gástalas en la tienda: 3 monedas = 1 vida (máximo 6).
- El jefe tiene 10 de vida; al llegar a 5 se vuelve más rápido y empieza a saltar.
- Perdiste todas las vidas → Game Over.

## Controles
| Tecla | Acción |
|---|---|
| ← / → | Mover |
| Espacio o ↑ | Saltar (solo en el suelo) |
| ↓ + Espacio | Bajar de una plataforma |
| Z | Atacar |
| T | Abrir la tienda (S o "Volver" para salir) |
| P | Pausar |
| Enter | Confirmar en menús / saltar cinemática |
| ← / → (cinemática) | Escena anterior / siguiente |
| Esc | Cerrar el juego |
