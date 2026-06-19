#ifndef DISENO_H
#define DISENO_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include "player.h"

void dibujar_hud(ALLEGRO_FONT *font, Jugador jugador, int segundos, int camara_x, int camara_y, bool modo_debug, int cooldown_disparo, int proyectiles_activos);
void dibujar_jugador(Jugador jugador, ALLEGRO_BITMAP *player_image, float camara_x, float camara_y);

#endif
