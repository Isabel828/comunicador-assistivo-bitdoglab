#include "matriz_led.h"

#include <stdbool.h>

#include "config.h"
#include "hardware/pio.h"
#include "ws2812.pio.h"

#define TOTAL_LEDS 25

static PIO pio = pio0;
static uint maquina;
static uint32_t pixels[TOTAL_LEDS];  // Cor no formato GRB

// Converte coordenada (coluna x, linha y; y = 0 no topo) para o índice do LED.
// A matriz da BitDogLab é ligada em zigue-zague a partir do canto inferior direito.
static int indice(int x, int y) {
    if (y % 2 == 0) {
        return 24 - (y * 5 + x);
    }
    return 24 - (y * 5 + (4 - x));
}

static uint32_t cor(uint8_t r, uint8_t g, uint8_t b) {
    r = (uint8_t)((r * BRILHO_MATRIZ) / 255);
    g = (uint8_t)((g * BRILHO_MATRIZ) / 255);
    b = (uint8_t)((b * BRILHO_MATRIZ) / 255);
    return ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;
}

void matriz_iniciar(void) {
    uint offset = pio_add_program(pio, &ws2812_program);
    maquina = pio_claim_unused_sm(pio, true);
    ws2812_program_init(pio, maquina, offset, PINO_MATRIZ, 800000.0f);
    matriz_preencher(0, 0, 0);
    matriz_enviar();
}

void matriz_preencher(uint8_t r, uint8_t g, uint8_t b) {
    uint32_t c = cor(r, g, b);
    for (int i = 0; i < TOTAL_LEDS; i++) pixels[i] = c;
}

void matriz_icone(const uint8_t linhas[5], uint8_t r, uint8_t g, uint8_t b) {
    uint32_t c = cor(r, g, b);
    for (int y = 0; y < 5; y++) {
        for (int x = 0; x < 5; x++) {
            bool aceso = linhas[y] & (1u << (4 - x));
            pixels[indice(x, y)] = aceso ? c : 0;
        }
    }
}

void matriz_enviar(void) {
    for (int i = 0; i < TOTAL_LEDS; i++) {
        pio_sm_put_blocking(pio, maquina, pixels[i] << 8u);
    }
}
