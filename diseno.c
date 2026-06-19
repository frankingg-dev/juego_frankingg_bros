#include <allegro5/allegro_primitives.h>

#include "config.h"
#include "diseno.h"

// Dibuja la interfaz: nombre del jugador, nivel, vida, tiempo y datos debug.
void dibujar_hud(ALLEGRO_FONT *font, Jugador jugador, int segundos, int camara_x, int camara_y, bool modo_debug, int cooldown_disparo, int proyectiles_activos) {
    // Nombre sobre la cabeza del jugador.
    al_draw_text(font, al_map_rgb(255, 255, 255),
                 jugador.x - camara_x + (jugador.w / 2),
                 jugador.y - camara_y - 30,
                 ALLEGRO_ALIGN_CENTER,
                 jugador.nombre);

    al_draw_textf(font, al_map_rgb(255, 255, 255), SCREEN_WIDTH - 15, 15,
                  ALLEGRO_ALIGN_RIGHT, "NIVEL: %d", jugador.nivel);
    al_draw_textf(font, al_map_rgb(255, 50, 50), SCREEN_WIDTH - 15, 35,
                  ALLEGRO_ALIGN_RIGHT, "VIDA: %d HP", jugador.salud);
    al_draw_textf(font, al_map_rgb(255, 255, 0), 15, 15, 0,
                  "TIEMPO: %02d:%02d", segundos / 60, segundos % 60);

    // Informacion extra para probar movimiento, colisiones y animacion.
    if (modo_debug) {

        //A LA IZQUIERDA DE LA PANTALLA SE MUESTRA ESTA INFORMACION SI EL MODO DEBUG ESTA ACTIVADO
        al_draw_textf(font, al_map_rgb(255, 0, 0), 15, 35, 0,
            "X: %.2f Y: %.2f", jugador.x, jugador.y);
        al_draw_textf(font, al_map_rgb(255, 0, 0), 15, 55, 0,
            "VelX: %.2f VelY: %.2f", jugador.vel_x, jugador.vel_y);
        al_draw_textf(font, al_map_rgb(255, 0, 0), 15, 75, 0,
            "En Suelo: %s", jugador.en_suelo ? "Si" : "No");
        al_draw_textf(font, al_map_rgb(255, 0, 0), 15, 95, 0,
            "Frame: %d", jugador.frame_actual);
        al_draw_textf(font, al_map_rgb(255, 0, 0), 15, 115, 0,
            "Timer Anim: %d", jugador.timer_animacion);
        al_draw_textf(font, al_map_rgb(255, 0, 0), 15, 135, 0,
            "Timer Cooldown: %d", cooldown_disparo);
        al_draw_textf(font, al_map_rgb(255, 0, 0), 15, 155, 0,
            "Disparos Activos: %d", proyectiles_activos);   
        //-----------------------------------------------------------------------------



        al_draw_textf(font, al_map_rgb(0, 0, 255), SCREEN_WIDTH - 15, 55, 
                      ALLEGRO_ALIGN_RIGHT, "MODO DEBUG ACTIVADO"); //A LA DERECHA DE LA PANTALLA SE MUESTRA ESTE TEXTO SI EL MODO DEBUG ESTA ACTIVADO
    }
}

// Dibuja al jugador usando el frame actual y la camara.
void dibujar_jugador(Jugador jugador, ALLEGRO_BITMAP *player_image, float camara_x, float camara_y) {
    al_draw_scaled_bitmap(player_image,
                          jugador.frame_actual * 16, 0, 16, 32,
                          jugador.x - camara_x, jugador.y - camara_y,
                          jugador.w, jugador.h,
                          jugador.flags);
}
