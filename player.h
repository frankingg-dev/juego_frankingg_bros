#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

typedef struct {
    char nombre[16];
    float x;
    float y;
    int w;
    int h;
    float vel_x;
    float vel_y;
    int salud;
    bool en_suelo;
    bool saltando;
    int direccion;
    int flags;
    int timer_invencible;
    bool parpadeo;
    int nivel;
    int frame_actual;
    int timer_animacion;
    int vel_animacion;
} Jugador;

#endif
