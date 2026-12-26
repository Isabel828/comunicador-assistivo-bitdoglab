#ifndef DISPLAY_OLED_H
#define DISPLAY_OLED_H

#include <stdbool.h>
#include <stdint.h>

void oled_iniciar(void);
void oled_limpar(void);

// Escreve texto ASCII na posição (x, y) em pixels; escala 1 = 6x8 pixels por caractere.
void oled_texto(int x, int y, const char *texto, int escala);

// Igual a oled_texto, mas permite escrever apagado (texto escuro sobre fundo aceso).
void oled_texto_cor(int x, int y, const char *texto, int escala, bool aceso);

void oled_retangulo(int x, int y, int largura, int altura, bool aceso);
void oled_linha_horizontal(int x, int y, int largura);

void oled_atualizar(void);

#endif
