#ifndef MATRIZ_LED_H
#define MATRIZ_LED_H

#include <stdint.h>

void matriz_iniciar(void);

// Acende todos os LEDs com a mesma cor.
void matriz_preencher(uint8_t r, uint8_t g, uint8_t b);

// Desenha um ícone 5x5: cada byte é uma linha, de cima para baixo; o bit 4 é a coluna da esquerda.
void matriz_icone(const uint8_t linhas[5], uint8_t r, uint8_t g, uint8_t b);

void matriz_enviar(void);

#endif
