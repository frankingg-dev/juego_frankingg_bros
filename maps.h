#ifndef MAPS_H
#define MAPS_H

#include <stdbool.h>

#include "config.h"
#include "player.h"

int leer_mapa(const char* ruta_archivo, char map[MAP_HEIGHT][MAP_WIDTH], Jugador *j);
bool hay_colision(float x, float y, int w, int h, char mapa[MAP_HEIGHT][MAP_WIDTH]);

#endif
