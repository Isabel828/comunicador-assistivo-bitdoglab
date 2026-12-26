#ifndef CONFIGURACAO_H
#define CONFIGURACAO_H

#include <stdbool.h>

#include "comunicador.h"

// Lê a configuração gravada na memória flash. Retorna false se não houver.
bool configuracao_carregar(configuracao_t *cfg);

// Grava a configuração no último setor da memória flash.
void configuracao_salvar(const configuracao_t *cfg);

// Apaga a configuração gravada.
void configuracao_apagar(void);

#endif
