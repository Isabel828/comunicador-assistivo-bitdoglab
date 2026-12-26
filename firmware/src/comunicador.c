#include "comunicador.h"

#include <stdio.h>
#include <string.h>

// Ícones 5x5: cada número é uma linha, de cima para baixo; o bit 4 é a coluna da esquerda.
const pedido_t PEDIDOS[] = {
    {"AGUA", "AGUA", "Quero água", "droplet", 3,
     {0x04, 0x0E, 0x1F, 0x1F, 0x0E}, 0, 90, 255},
    {"COMIDA", "COMIDA", "Estou com fome", "fork_and_knife", 3,
     {0x15, 0x15, 0x1F, 0x04, 0x04}, 255, 120, 0},
    {"BANHEIRO", "BANHEIRO", "Preciso ir ao banheiro", "toilet", 4,
     {0x1C, 0x14, 0x1F, 0x0E, 0x0E}, 0, 200, 200},
    {"DOR", "DOR", "Estou com dor", "face_with_head_bandage", 4,
     {0x11, 0x0A, 0x04, 0x0A, 0x11}, 255, 0, 80},
    {"FRIO", "FRIO", "Estou com frio", "cold_face", 3,
     {0x15, 0x0E, 0x1F, 0x0E, 0x15}, 120, 200, 255},
    {"CALOR", "CALOR", "Estou com calor", "sunny", 3,
     {0x04, 0x0E, 0x1F, 0x0E, 0x04}, 255, 200, 0},
    {"POSICAO", "MUDAR POSICAO", "Quero mudar de posição", "arrows_counterclockwise", 3,
     {0x04, 0x0E, 0x15, 0x04, 0x04}, 160, 0, 255},
    {"BEM", "ESTOU BEM", "Estou bem, obrigado", "white_check_mark", 2,
     {0x0A, 0x0A, 0x00, 0x11, 0x0E}, 0, 255, 0},
    {"URGENTE", "AJUDA URGENTE", "AJUDA URGENTE! Venha agora.", "rotating_light", 5,
     {0x04, 0x04, 0x04, 0x00, 0x04}, 255, 0, 0},
};

const int TOTAL_PEDIDOS = (int)(sizeof(PEDIDOS) / sizeof(PEDIDOS[0]));

// ---------- Navegação ----------

int menu_mover(int atual, int delta, int total) {
    if (total <= 0) return 0;
    int novo = (atual + delta) % total;
    return novo < 0 ? novo + total : novo;
}

int joystick_direcao(uint16_t leitura, int zona_morta, bool inverter) {
    int desvio = (int)leitura - 2048;
    int direcao = 0;
    if (desvio > zona_morta) direcao = -1;        // Para cima: item anterior
    else if (desvio < -zona_morta) direcao = 1;   // Para baixo: próximo item
    return inverter ? -direcao : direcao;
}

void navegador_iniciar(navegador_t *n, uint32_t intervalo_repeticao_ms) {
    n->ultima_direcao = 0;
    n->ultimo_movimento_ms = 0;
    n->intervalo_repeticao_ms = intervalo_repeticao_ms;
}

int navegador_atualizar(navegador_t *n, int direcao, uint32_t agora_ms) {
    if (direcao == 0) {
        n->ultima_direcao = 0;
        return 0;
    }
    bool nova_inclinacao = direcao != n->ultima_direcao;
    bool hora_de_repetir = agora_ms - n->ultimo_movimento_ms >= n->intervalo_repeticao_ms;
    n->ultima_direcao = direcao;
    if (nova_inclinacao || hora_de_repetir) {
        n->ultimo_movimento_ms = agora_ms;
        return direcao;
    }
    return 0;
}

// ---------- Controle de envio ----------

void controle_iniciar(controle_envio_t *c, uint32_t intervalo_minimo_ms) {
    c->ultimo_pedido = -1;
    c->ultimo_envio_ms = 0;
    c->intervalo_minimo_ms = intervalo_minimo_ms;
    c->houve_envio = false;
}

bool controle_pode_enviar(controle_envio_t *c, int pedido, uint32_t agora_ms) {
    if (!c->houve_envio || pedido != c->ultimo_pedido) return true;
    return agora_ms - c->ultimo_envio_ms >= c->intervalo_minimo_ms;
}

void controle_registrar_envio(controle_envio_t *c, int pedido, uint32_t agora_ms) {
    c->ultimo_pedido = pedido;
    c->ultimo_envio_ms = agora_ms;
    c->houve_envio = true;
}

// ---------- Notificação ----------

int json_escapar(char *destino, size_t tamanho, const char *origem) {
    size_t j = 0;
    for (const unsigned char *p = (const unsigned char *)origem; *p; p++) {
        char extra[7] = {0};
        size_t n;
        if (*p == '"' || *p == '\\') {
            extra[0] = '\\';
            extra[1] = (char)*p;
            n = 2;
        } else if (*p < 0x20) {
            n = (size_t)snprintf(extra, sizeof(extra), "\\u%04x", *p);
        } else {
            extra[0] = (char)*p;
            n = 1;
        }
        if (j + n >= tamanho) return -1;
        memcpy(destino + j, extra, n);
        j += n;
    }
    if (j >= tamanho) return -1;
    destino[j] = '\0';
    return (int)j;
}

int montar_requisicao_ntfy(char *buffer, size_t tamanho, const char *servidor,
                           const char *topico, const char *nome, const pedido_t *pedido) {
    char nome_json[2 * TAM_NOME + 8];
    char mensagem_json[160];
    if (json_escapar(nome_json, sizeof(nome_json), (nome && nome[0]) ? nome : "Paciente") < 0) return -1;
    if (json_escapar(mensagem_json, sizeof(mensagem_json), pedido->mensagem) < 0) return -1;

    char corpo[512];
    int tam_corpo = snprintf(corpo, sizeof(corpo),
        "{\"topic\":\"%s\",\"title\":\"%s\",\"message\":\"%s\",\"priority\":%u,\"tags\":[\"%s\"]}",
        topico, nome_json, mensagem_json, pedido->prioridade, pedido->etiqueta);
    if (tam_corpo < 0 || (size_t)tam_corpo >= sizeof(corpo)) return -1;

    int tam = snprintf(buffer, tamanho,
        "POST / HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        servidor, tam_corpo, corpo);
    if (tam < 0 || (size_t)tam >= tamanho) return -1;
    return tam;
}

bool resposta_http_sucesso(const char *resposta) {
    // Formato esperado: "HTTP/1.1 200 OK"
    if (strncmp(resposta, "HTTP/1.", 7) != 0) return false;
    const char *espaco = strchr(resposta, ' ');
    return espaco != NULL && espaco[1] == '2';
}

// ---------- Configuração ----------

static bool copiar_campo(char *destino, size_t tamanho, const char *valor, bool obrigatorio) {
    size_t n = strlen(valor);
    while (n > 0 && (valor[n - 1] == '\r' || valor[n - 1] == '\n')) n--;
    if (n >= tamanho || (obrigatorio && n == 0)) return false;
    memcpy(destino, valor, n);
    destino[n] = '\0';
    return true;
}

bool topico_valido(const char *topico) {
    size_t n = strlen(topico);
    if (n < 6 || n >= TAM_TOPICO) return false;
    for (size_t i = 0; i < n; i++) {
        char c = topico[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '-' || c == '_';
        if (!ok) return false;
    }
    return true;
}

resultado_linha_t configuracao_aplicar_linha(configuracao_t *cfg, const char *linha) {
    if (strncmp(linha, "CFG_", 4) != 0) return LINHA_IGNORADA;
    if (strncmp(linha, "CFG_SALVAR", 10) == 0) return LINHA_SALVAR;
    if (strncmp(linha, "CFG_APAGAR", 10) == 0) return LINHA_APAGAR;

    if (strncmp(linha, "CFG_SSID=", 9) == 0)
        return copiar_campo(cfg->ssid, TAM_SSID, linha + 9, true) ? LINHA_CAMPO_ACEITO : LINHA_CAMPO_INVALIDO;
    if (strncmp(linha, "CFG_SENHA=", 10) == 0)
        return copiar_campo(cfg->senha, TAM_SENHA, linha + 10, false) ? LINHA_CAMPO_ACEITO : LINHA_CAMPO_INVALIDO;
    if (strncmp(linha, "CFG_NOME=", 9) == 0)
        return copiar_campo(cfg->nome, TAM_NOME, linha + 9, false) ? LINHA_CAMPO_ACEITO : LINHA_CAMPO_INVALIDO;
    if (strncmp(linha, "CFG_TOPICO=", 11) == 0) {
        char temporario[TAM_TOPICO];
        if (!copiar_campo(temporario, TAM_TOPICO, linha + 11, true) || !topico_valido(temporario))
            return LINHA_CAMPO_INVALIDO;
        strcpy(cfg->topico, temporario);
        return LINHA_CAMPO_ACEITO;
    }
    return LINHA_CAMPO_INVALIDO;
}

bool configuracao_completa(const configuracao_t *cfg) {
    return cfg->ssid[0] != '\0' && topico_valido(cfg->topico);
}
