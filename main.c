#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "config.h"
#include "diseno.h"
#include "maps.h"
#include "player.h"

// Cantidad maxima de disparos que pueden existir al mismo tiempo.
#define MAX_PROYECTILES 7

// 30 frames equivalen a medio segundo si el juego corre cerca de 60 FPS.
#define COOLDOWN_DISPARO_FRAMES 30

// Margen extra: el disparo vive un poco mas alla de la camara antes de borrarse.
#define MARGEN_CAMARA_DISPARO (SCREEN_WIDTH * 0.10f)

// Estructura simple para guardar la informacion de cada disparo.
typedef struct {
    // Posicion del proyectil en el mundo, no en la pantalla.
    float x;
    float y;

    // Velocidad en X e Y. Permite disparar recto o en diagonal hacia el mouse.
    float vel_x;
    float vel_y;

    // Tamano del rectangulo amarillo que se dibuja.
    int w;
    int h;

    // Si activo es false, este espacio del arreglo queda disponible para otro disparo.
    bool activo;

    // Guarda si el disparo va principalmente a la izquierda o derecha.
    int direccion;
} Proyectil;

int main() {
    // Inicializa Allegro y los addons que usa el juego.
    al_init();
    al_install_keyboard();
    al_install_mouse();
    al_init_primitives_addon();
    al_init_image_addon();
    al_init_font_addon();
    al_init_ttf_addon();

    // Crea la ventana principal del juego.
    // SCREEN_WIDTH y SCREEN_HEIGHT estan definidos en config.h.
    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP);
    ALLEGRO_DISPLAY *display = al_create_display(SCREEN_WIDTH, SCREEN_HEIGHT);
    al_set_window_title(display, "Kingg Bros - FranKingg");

    // Crea la cola de eventos para recibir cierre de ventana y teclado.
    ALLEGRO_EVENT_QUEUE *event_queue = al_create_event_queue();
    al_register_event_source(event_queue, al_get_display_event_source(display));
    al_register_event_source(event_queue, al_get_keyboard_event_source());
    al_register_event_source(event_queue, al_get_mouse_event_source());

    // Carga imagenes y fuente desde las carpetas del proyecto.
    ALLEGRO_BITMAP *player_image  = al_load_bitmap("images/player.png");
    ALLEGRO_BITMAP *tileset_image = al_load_bitmap("images/blocks.png");
    ALLEGRO_FONT *font = al_load_ttf_font("fonts/pixel.ttf", 14, 0);

    // Hace que las imagenes escaladas se vean mas suaves.
    al_set_new_bitmap_flags(ALLEGRO_MAG_LINEAR | ALLEGRO_MIN_LINEAR);

    // Crea el jugador y define sus valores iniciales.
    Jugador jugador;
    strcpy(jugador.nombre, "FranKingg");
    jugador.x = 0;
    jugador.y = 0;
    jugador.w = 16 * SCALE_FACTOR;
    jugador.h = 32 * SCALE_FACTOR;
    jugador.vel_x = 5;
    jugador.vel_y = 0;
    jugador.salud = 100;
    jugador.en_suelo = false;
    jugador.direccion = 1;
    jugador.flags = 0;
    jugador.frame_actual = 0;
    jugador.timer_animacion = 0;
    jugador.vel_animacion = 10;
    jugador.nivel = 1;

    // Proyectiles del jugador. Maximo 7 activos al mismo tiempo.
    // En vez de crear memoria dinamica, usamos un arreglo fijo para mantenerlo simple.
    Proyectil proyectiles[MAX_PROYECTILES];

    // Mientras este contador sea mayor que 0, no se puede disparar.
    int cooldown_disparo = 0;

    // Inicializa todos los espacios del arreglo como proyectiles apagados.
    for (int i = 0; i < MAX_PROYECTILES; i++) {
        proyectiles[i].x = 0;
        proyectiles[i].y = 0;
        proyectiles[i].vel_x = 12;
        proyectiles[i].vel_y = 0;
        proyectiles[i].w = 12;
        proyectiles[i].h = 6;
        proyectiles[i].activo = false;
        proyectiles[i].direccion = 1;
    }

    // Carga el nivel 1 y coloca al jugador donde el mapa tenga K o P.
    char map_1[MAP_HEIGHT][MAP_WIDTH];
    leer_mapa("maps/level_1.txt", map_1, &jugador);

    // Variables principales del juego.
    bool running = true;
    bool modo_debug = false;

    // Posicion de la camara dentro del mapa.
    float camara_x = 0;
    float camara_y = 0;

    // Posiciones temporales usadas para probar colisiones antes de mover.
    float next_x;
    float next_y;

    // Tamano del bloque ya escalado y dimensiones totales del mapa en pixeles.
    float tam_bloque;
    int mapa_ancho_pixeles = MAP_WIDTH * PIXELS_BLOCKS * SCALE_FACTOR;
    int mapa_alto_pixeles  = MAP_HEIGHT * PIXELS_BLOCKS * SCALE_FACTOR;

    // Contador simple de tiempo basado en 60 frames por segundo.
    int frames_contador = 0;
    int segundos_transcurridos = 0;

    // Bucle principal: leer entrada, actualizar logica y dibujar.
    while (running) {
        // event guarda eventos como cerrar ventana; state guarda teclas presionadas.
        ALLEGRO_EVENT event;
        ALLEGRO_KEYBOARD_STATE state;

        // mouse_state guarda la posicion actual del mouse dentro de la ventana.
        ALLEGRO_MOUSE_STATE mouse_state;

        // Revisa eventos pendientes, por ejemplo cerrar la ventana.
        while (al_get_next_event(event_queue, &event)) {
            if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
                running = false;
            }
        }

        // Lee el estado actual del teclado.
        al_get_keyboard_state(&state);
        al_get_mouse_state(&mouse_state);
        if (al_key_down(&state, ALLEGRO_KEY_ESCAPE)) {
            running = false;
        }

        // F1 activa o desactiva informacion de depuracion en pantalla.
        if (al_key_down(&state, ALLEGRO_KEY_F1)) {
            modo_debug = !modo_debug;
            al_rest(0.2);
        }

        // Baja el cooldown: al llegar a 0 se puede disparar otra vez. Por Frame que se mantenga presionada la tecla J, solo se dispara un proyectil cada 30 frames (medio segundo).
        if (cooldown_disparo > 0) {
            cooldown_disparo--;
        }

        // J dispara un proyectil hacia donde esta el mouse, maximo 1 por segundo.
        if (al_key_down(&state, ALLEGRO_KEY_J) && cooldown_disparo == 0) {
            // Busca el primer espacio libre dentro del arreglo de 7 proyectiles.
            for (int i = 0; i < MAX_PROYECTILES; i++) {
                if (!proyectiles[i].activo) {
                    // El disparo nace desde el centro del jugador.
                    float origen_x = jugador.x + (jugador.w / 2);
                    float origen_y = jugador.y + (jugador.h / 2);

                    // El mouse esta en coordenadas de pantalla.
                    // Sumamos la camara para convertirlo a coordenadas del mundo.
                    float mouse_mundo_x = mouse_state.x + camara_x;
                    float mouse_mundo_y = mouse_state.y + camara_y;

                    // Vector desde el jugador hasta el mouse.
                    float dir_x = mouse_mundo_x - origen_x;
                    float dir_y = mouse_mundo_y - origen_y;

                    // Largo del vector. Sirve para normalizar la direccion.
                    float distancia = sqrt((dir_x * dir_x) + (dir_y * dir_y)); //RAIZ (X * X + Y * Y) FORMULA DE LOS VECTORES PARA SACAR LA DISTANCIA ENTRE DOS PUNTOS EN UN PLANO, EN ESTE CASO ENTRE EL JUGADOR Y EL MOUSE. SI LA DISTANCIA ES 0, EL PROYECTIL NO SABRIA HACIA DONDE IR.

                    // Evita dividir por cero si el mouse esta justo encima del jugador.
                    if (distancia < 1) {
                        distancia = 1;
                    }

                    // Activa el proyectil y le da posicion inicial.
                    proyectiles[i].activo = true;
                    proyectiles[i].direccion = dir_x < 0 ? -1 : 1;
                    proyectiles[i].x = origen_x;
                    proyectiles[i].y = origen_y;

                    // Normalizar: dir_x / distancia y dir_y / distancia dejan la direccion
                    // con largo 1. Luego multiplicamos por 12 para darle velocidad.
                    proyectiles[i].vel_x = (dir_x / distancia) * 12;
                    proyectiles[i].vel_y = (dir_y / distancia) * 12;

                    // Reinicia el tiempo de espera antes del siguiente disparo.
                    cooldown_disparo = COOLDOWN_DISPARO_FRAMES;
                    break;
                }
            }
        }

        // Actualiza el cronometro del HUD.
        frames_contador++;
        if (frames_contador >= 60) {
            segundos_transcurridos++;
            frames_contador = 0;
        }

        // Movimiento horizontal: primero calcula, despues pregunta si choca.
        next_x = jugador.x;

        // A mueve a la izquierda y cambia el sprite para que mire a la izquierda.
        if (al_key_down(&state, ALLEGRO_KEY_A)) {
            next_x -= jugador.vel_x;
            jugador.direccion = -1;
            jugador.flags = ALLEGRO_FLIP_HORIZONTAL;
        }

        // D mueve a la derecha y deja el sprite mirando normal.
        if (al_key_down(&state, ALLEGRO_KEY_D)) {
            next_x += jugador.vel_x;
            jugador.direccion = 1;
            jugador.flags = 0;
        }

        // Solo mueve al jugador si la nueva posicion no toca bloques solidos.
        if (!hay_colision(next_x, jugador.y, jugador.w - 2, jugador.h - 2, map_1)) {
            jugador.x = next_x;
        }

        // Movimiento vertical: gravedad y salto.
        // La gravedad aumenta vel_y en cada frame, haciendo caer al jugador.
        jugador.vel_y += GRAVITY;

        // SPACE solo salta si el jugador esta tocando el suelo.
        if (al_key_down(&state, ALLEGRO_KEY_SPACE) && jugador.en_suelo) {
            jugador.vel_y = -10;
            jugador.en_suelo = false;
        }

        // Prueba la posicion vertical antes de aplicarla definitivamente.
        next_y = jugador.y + jugador.vel_y;
        if (!hay_colision(jugador.x, next_y, jugador.w - 2, jugador.h - 2, map_1)) {
            jugador.y = next_y;
            jugador.en_suelo = false;
        } else {
            // Si venia cayendo y choca, significa que aterrizo.
            if (jugador.vel_y > 0) {
                jugador.en_suelo = true;
            }

            // Detiene el movimiento vertical al chocar con piso o techo.
            jugador.vel_y = 0;
        }

        // Cambia el frame del sprite cuando el jugador camina.
        if (al_key_down(&state, ALLEGRO_KEY_A) || al_key_down(&state, ALLEGRO_KEY_D)) {
            // timer_animacion cuenta frames hasta que toca cambiar de dibujo.
            jugador.timer_animacion++;
            if (jugador.timer_animacion >= jugador.vel_animacion) {
                jugador.frame_actual = (jugador.frame_actual + 1) % 3;
                jugador.timer_animacion = 0;
            }
        } else {
            // Si no camina, vuelve al primer frame.
            jugador.frame_actual = 0;
        }

        // La camara sigue al jugador con un pequeno desplazamiento.
        // camara_x/camara_y indican que parte del mapa se esta mostrando.
        camara_x = jugador.x - (SCREEN_WIDTH / 2) + (jugador.w * 3);
        camara_y = jugador.y - (SCREEN_HEIGHT / 2) - 96;

        // Evita que la camara muestre fuera de los limites del mapa.
        if (camara_x < 0) camara_x = 0;
        if (camara_y < 0) camara_y = 0;
        if (camara_x > mapa_ancho_pixeles - SCREEN_WIDTH) camara_x = mapa_ancho_pixeles - SCREEN_WIDTH;
        if (camara_y > mapa_alto_pixeles - SCREEN_HEIGHT) camara_y = mapa_alto_pixeles - SCREEN_HEIGHT;

        // Mueve proyectiles y elimina los que chocan o salen 10% mas alla de la camara.
        for (int i = 0; i < MAX_PROYECTILES; i++) {
            if (proyectiles[i].activo) {
                // Suma velocidad a la posicion. Asi avanza cada frame.
                proyectiles[i].x += proyectiles[i].vel_x;
                proyectiles[i].y += proyectiles[i].vel_y;

                // Si el proyectil sale de la zona visible con margen, deja de existir.
                // Tambien se elimina si toca un bloque solido del mapa.
                if (proyectiles[i].x < camara_x - MARGEN_CAMARA_DISPARO ||
                    proyectiles[i].x > camara_x + SCREEN_WIDTH + MARGEN_CAMARA_DISPARO ||
                    proyectiles[i].y < camara_y - MARGEN_CAMARA_DISPARO ||
                    proyectiles[i].y > camara_y + SCREEN_HEIGHT + MARGEN_CAMARA_DISPARO ||
                    hay_colision(proyectiles[i].x, proyectiles[i].y, proyectiles[i].w, proyectiles[i].h, map_1)) {
                    proyectiles[i].activo = false;
                }
            }
        }

        // Limpia pantalla con color de cielo.
        al_clear_to_color(al_map_rgb(135, 206, 235));

        // Dibuja todos los bloques del mapa.
        tam_bloque = (float)PIXELS_BLOCKS * SCALE_FACTOR;
        for (int j = 0; j < MAP_HEIGHT; j++) {
            for (int i = 0; i < MAP_WIDTH; i++) {
                int ox = -1; // Indica que parte del tileset usar para cada bloque. -1 significa no dibujar nada.
                char valor = map_1[j][i];

                // Cada numero usa una parte distinta de images/blocks.png.
                if (valor == '1') ox = 0;
                else if (valor == '2') ox = 16;
                else if (valor == '3') ox = 32;
                else if (valor == '4') ox = 48;

                // Si el caracter representa un bloque, lo dibuja desde el tileset.
                if (ox != -1 && tileset_image) {
                    al_draw_scaled_bitmap(tileset_image, ox, 0, 16, 16,
                                          (i * tam_bloque) - camara_x,
                                          (j * tam_bloque) - camara_y,
                                          tam_bloque, tam_bloque, 0);
                }
            }
        }

        // Dibuja jugador e interfaz encima del mapa.
        dibujar_jugador(jugador, player_image, camara_x, camara_y);

        // Dibuja los proyectiles activos como rectangulos amarillos.
        for (int i = 0; i < MAX_PROYECTILES; i++) {
            if (proyectiles[i].activo) {
                // Restamos la camara porque Allegro dibuja en pantalla,
                // pero el proyectil guarda su posicion real dentro del mapa.
                al_draw_filled_rectangle(proyectiles[i].x - camara_x,
                                         proyectiles[i].y - camara_y,
                                         proyectiles[i].x - camara_x + proyectiles[i].w,
                                         proyectiles[i].y - camara_y + proyectiles[i].h,
                                         al_map_rgb(255, 255, 0));
            }
        }
        
        // Cuenta cuantos proyectiles activos hay para mostrarlo en el HUD.
        int proyectiles_activos = 0;
        for (int i = 0; i < MAX_PROYECTILES; i++) {
            if (proyectiles[i].activo) {
                proyectiles_activos++;
            }
        }

        dibujar_hud(font, jugador, segundos_transcurridos, camara_x, camara_y, modo_debug, cooldown_disparo, proyectiles_activos);

        // Muestra el frame terminado y espera un poco para aproximar 60 FPS.
        al_flip_display();
        al_rest(0.016);
    }

    // Libera memoria de Allegro antes de cerrar.
    al_destroy_bitmap(player_image);
    al_destroy_bitmap(tileset_image);
    al_destroy_event_queue(event_queue);
    al_destroy_display(display);

    return 0;
}
