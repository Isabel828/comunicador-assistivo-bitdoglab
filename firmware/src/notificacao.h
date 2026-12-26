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

typedef enum {
    WIFI_OK = 0,
    WIFI_SEM_CONFIGURACAO,
    WIFI_SENHA_INCORRETA,
    WIFI_REDE_NAO_ENCONTRADA,
    WIFI_FALHA
} resultado_wifi_t;

bool wifi_iniciar(void);

// Tenta os tipos de segurança mais comuns (WPA2, WPA2/WPA, WPA3/WPA2 e WPA).
// Depois da primeira conexão, usa direto o tipo que funcionou.
resultado_wifi_t wifi_conectar(const configuracao_t *cfg, uint32_t tempo_por_tentativa_ms);
bool wifi_conectado(void);
const char *nome_resultado_wifi(resultado_wifi_t r);

// Procura as redes ao alcance e chama "ao_encontrar" para cada uma.
// Retorna quantas redes foram encontradas.
typedef void (*rede_encontrada_t)(const char *ssid, int sinal_dbm, int canal, void *contexto);
int wifi_procurar_redes(rede_encontrada_t ao_encontrar, void *contexto, uint32_t tempo_limite_ms);

// Envia o pedido ao servidor ntfy, que repassa a notificação ao celular do cuidador.
resultado_envio_t notificacao_enviar(const configuracao_t *cfg, const pedido_t *pedido,
                                     uint32_t tempo_limite_ms);

const char *nome_resultado(resultado_envio_t r);

#endif
