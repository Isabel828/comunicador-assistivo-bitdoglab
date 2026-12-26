#ifndef NOTIFICACAO_H
#define NOTIFICACAO_H

#include <stdbool.h>
#include <stdint.h>

#include "comunicador.h"

typedef enum {
    ENVIO_OK = 0,
    ENVIO_SEM_WIFI,
    ENVIO_FALHA
} resultado_envio_t;

bool wifi_iniciar(void);
bool wifi_conectar(const configuracao_t *cfg, uint32_t tempo_limite_ms);
bool wifi_conectado(void);

// Envia o pedido ao servidor ntfy, que repassa a notificação ao celular do cuidador.
resultado_envio_t notificacao_enviar(const configuracao_t *cfg, const pedido_t *pedido,
                                     uint32_t tempo_limite_ms);

const char *nome_resultado(resultado_envio_t r);

#endif
