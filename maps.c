#include <math.h>
#include <stdio.h>

#include "config.h"
#include "maps.h"
#include "player.h"

// Indica que caracteres del archivo de mapa cuentan como paredes o piso.
static bool es_bloque_solido(char bloque) {
    return bloque == '1' || bloque == '2' || bloque == '3' || bloque == '4';
}

// Revisa si un rectangulo del jugador toca algun bloque solido del mapa.
bool hay_colision(float x, float y, int w, int h, char mapa[MAP_HEIGHT][MAP_WIDTH]) {
    // Margen pequeno para que la hitbox no se sienta demasiado cuadrada.
    int margen = 2;
    int izq = (int)x + margen;
    int der = (int)x + w - 1 - margen;
    int arr = (int)y + margen;
    int aba = (int)y + h - 1;
    int num_px = (int)ceil((double)w / PIXELS_BLOCKS) + 1;
    int num_py = (int)ceil((double)h / PIXELS_BLOCKS) + 1;
    int px[20];
    int py[20];

    // Crea puntos de revision horizontales entre izquierda y derecha.
    px[0] = izq;
    for (int i = 1; i < num_px - 1; i++) {
        px[i] = izq + (i * w / (num_px - 1));
    }
    px[num_px - 1] = der;

    // Crea puntos de revision verticales entre arriba y abajo.
    py[0] = arr;
    for (int i = 1; i < num_py - 1; i++) {
        py[i] = arr + (i * h / (num_py - 1));
    }
    py[num_py - 1] = aba;

    // Convierte cada punto a fila/columna del mapa y revisa si hay choque.
    for (int i = 0; i < num_px; i++) {
        for (int j = 0; j < num_py; j++) {
            int col = px[i] / (PIXELS_BLOCKS * SCALE_FACTOR);
            int fila = py[j] / (PIXELS_BLOCKS * SCALE_FACTOR);

            if (fila < 0 || fila >= MAP_HEIGHT || col < 0 || col >= MAP_WIDTH) {
                return true;
            }

            if (es_bloque_solido(mapa[fila][col])) {
                return true;
            }
        }
    }

    return false;
}

// Lee el archivo del mapa y llena la matriz map.
int leer_mapa(const char* ruta_archivo, char map[MAP_HEIGHT][MAP_WIDTH], Jugador *j) {
    FILE* archivo = fopen(ruta_archivo, "r");
    if (archivo == NULL) {
        printf("Error: No se pudo abrir el archivo de mapa en %s\n", ruta_archivo);
        return 1;
    }

    int x = 0;
    int y = 0;
    int c;

    // Rellena el mapa con aire antes de cargar el archivo.
    for (int f = 0; f < MAP_HEIGHT; f++) {
        for (int c_idx = 0; c_idx < MAP_WIDTH; c_idx++) {
            map[f][c_idx] = '0';
        }
    }

    while ((c = fgetc(archivo)) != EOF && y < MAP_HEIGHT) {
        if (c == '\n') {
            y++;
            x = 0;
            continue;
        }

        if (x >= MAP_WIDTH) {
            continue;
        }

        // K o P marcan la posicion inicial del jugador.
        if (c == 'K' || c == 'P') {
            j->x = x * (PIXELS_BLOCKS * SCALE_FACTOR);
            j->y = y * (PIXELS_BLOCKS * SCALE_FACTOR) - j->h;
            map[y][x] = '0';
        } else if (c == 'D' || c == 'E' || c == 'S') {
            // Letras reservadas para futuros enemigos u objetos.
            map[y][x] = (char)c;
        } else if (c >= '0' && c <= '9') {
            // Numeros del mapa: 0 es aire, 1-4 son bloques dibujables.
            map[y][x] = (char)c;
        } else {
            map[y][x] = '0';
        }

        x++;
    }

    fclose(archivo);
    printf("Mapa cargado correctamente. Posicion inicial King: %.2f, %.2f\n", j->x, j->y);
    return 0;
}
