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
## Controles
| Tecla | Acción |
| ← (flecha izquierda) | Mover a la izquierda |
| → (flecha derecha) | Mover a la derecha |
| Espacio o ↑ (flecha arriba) | Saltar (solo si estás en el suelo) |
| Esc | Cerrar el juego |
