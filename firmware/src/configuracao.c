#include "configuracao.h"

#include <string.h>

#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

// Último setor da flash: longe do programa, que fica no início da memória.
#define POSICAO_CONFIG (PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE)
#define MARCADOR 0x434F4D31u  // "COM1"

typedef struct {
    uint32_t marcador;
    configuracao_t cfg;
    uint32_t verificacao;
} registro_t;

static uint32_t calcular_verificacao(const configuracao_t *cfg) {
    const uint8_t *bytes = (const uint8_t *)cfg;
    uint32_t soma = 2166136261u;  // FNV-1a
    for (size_t i = 0; i < sizeof(*cfg); i++) {
        soma ^= bytes[i];
        soma *= 16777619u;
    }
    return soma;
}

bool configuracao_carregar(configuracao_t *cfg) {
    const registro_t *gravado = (const registro_t *)(XIP_BASE + POSICAO_CONFIG);
    if (gravado->marcador != MARCADOR) return false;
    if (gravado->verificacao != calcular_verificacao(&gravado->cfg)) return false;
    memcpy(cfg, &gravado->cfg, sizeof(*cfg));
    return true;
}

static void gravar_pagina(const uint8_t *pagina) {
    uint32_t estado = save_and_disable_interrupts();
    flash_range_erase(POSICAO_CONFIG, FLASH_SECTOR_SIZE);
    if (pagina) flash_range_program(POSICAO_CONFIG, pagina, FLASH_PAGE_SIZE);
    restore_interrupts(estado);
}

void configuracao_salvar(const configuracao_t *cfg) {
    static uint8_t pagina[FLASH_PAGE_SIZE];
    _Static_assert(sizeof(registro_t) <= FLASH_PAGE_SIZE, "configuracao maior que uma pagina");
    registro_t registro = {MARCADOR, *cfg, calcular_verificacao(cfg)};
    memset(pagina, 0xFF, sizeof(pagina));
    memcpy(pagina, &registro, sizeof(registro));
    gravar_pagina(pagina);
}

void configuracao_apagar(void) {
    gravar_pagina(NULL);
}
