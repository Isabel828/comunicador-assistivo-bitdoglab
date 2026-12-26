#ifndef COMUNICADOR_H
#define COMUNICADOR_H

// Lógica do comunicador independente do hardware (testável no computador):
// lista de pedidos, navegação pelo joystick, controle de repetição,
// montagem da notificação e leitura da configuração recebida pela USB.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char *codigo;      // Identificador curto, usado no registro (ex.: AGUA)
    const char *rotulo;      // Texto do display (sem acentos: a fonte é ASCII)
    const char *mensagem;    // Texto da notificação no celular (UTF-8)
    const char *etiqueta;    // Etiqueta do ntfy, exibida como ícone na notificação
    uint8_t prioridade;      // 1 (mínima) a 5 (urgente), escala do ntfy
    uint8_t icone[5];        // Desenho 5x5 da matriz, linha de cima primeiro (bit 4 = coluna 0)
    uint8_t r, g, b;         // Cor do ícone
} pedido_t;

extern const pedido_t PEDIDOS[];
extern const int TOTAL_PEDIDOS;

// ---------- Navegação ----------

// Avança "delta" posições na lista, voltando ao início ou ao fim (lista circular).
int menu_mover(int atual, int delta, int total);

// Converte a leitura do ADC do joystick (0 a 4095) em -1 (cima), 0 (centro) ou +1 (baixo).
int joystick_direcao(uint16_t leitura, int zona_morta, bool inverter);

typedef struct {
    int ultima_direcao;
    uint32_t ultimo_movimento_ms;
    uint32_t intervalo_repeticao_ms;
} navegador_t;

void navegador_iniciar(navegador_t *n, uint32_t intervalo_repeticao_ms);

// Retorna quantas posições mover: move ao inclinar e repete enquanto o joystick fica inclinado.
int navegador_atualizar(navegador_t *n, int direcao, uint32_t agora_ms);

// ---------- Controle de envio ----------

typedef struct {
    int ultimo_pedido;
    uint32_t ultimo_envio_ms;
    uint32_t intervalo_minimo_ms;
    bool houve_envio;
} controle_envio_t;

void controle_iniciar(controle_envio_t *c, uint32_t intervalo_minimo_ms);

// Evita enviar o mesmo pedido duas vezes seguidas por toque duplo.
bool controle_pode_enviar(controle_envio_t *c, int pedido, uint32_t agora_ms);

void controle_registrar_envio(controle_envio_t *c, int pedido, uint32_t agora_ms);

// ---------- Notificação ----------

// Copia o texto escapando aspas, barras e caracteres de controle para JSON.
// Retorna o tamanho escrito ou -1 se não couber.
int json_escapar(char *destino, size_t tamanho, const char *origem);

// Monta a requisição HTTP completa (cabeçalho e corpo JSON) para o servidor ntfy.
// Retorna o tamanho da requisição ou -1 se não couber no buffer.
int montar_requisicao_ntfy(char *buffer, size_t tamanho, const char *servidor,
                           const char *topico, const char *nome, const pedido_t *pedido);

// Verifica se a resposta HTTP indica sucesso (código 2xx).
bool resposta_http_sucesso(const char *resposta);

// ---------- Configuração ----------

#define TAM_SSID   33
#define TAM_SENHA  65
#define TAM_TOPICO 65
#define TAM_NOME   33

typedef struct {
    char ssid[TAM_SSID];
    char senha[TAM_SENHA];
    char topico[TAM_TOPICO];
    char nome[TAM_NOME];
} configuracao_t;

typedef enum {
    LINHA_IGNORADA = 0,
    LINHA_CAMPO_ACEITO,
    LINHA_CAMPO_INVALIDO,
    LINHA_SALVAR,
    LINHA_APAGAR
} resultado_linha_t;

// Interpreta uma linha recebida pela USB: CFG_SSID=..., CFG_SENHA=..., CFG_TOPICO=...,
// CFG_NOME=..., CFG_SALVAR ou CFG_APAGAR.
resultado_linha_t configuracao_aplicar_linha(configuracao_t *cfg, const char *linha);

// O tópico do ntfy só pode ter letras, números, "-" e "_".
bool topico_valido(const char *topico);

bool configuracao_completa(const configuracao_t *cfg);

#endif
