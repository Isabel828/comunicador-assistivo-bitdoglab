#include "notificacao.h"

#include <string.h>

#include "config.h"
#include "lwip/dns.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"

typedef struct {
    struct tcp_pcb *pcb;
    const char *requisicao;
    int tamanho;
    char resposta[64];
    int recebido;
    ip_addr_t endereco;
    volatile int dns;          // 0: aguardando, 1: resolvido, -1: falhou
    volatile bool concluido;
    volatile bool erro;
} conexao_t;

static bool wifi_ativo = false;

bool wifi_iniciar(void) {
    if (cyw43_arch_init()) return false;
    cyw43_arch_enable_sta_mode();
    wifi_ativo = true;
    return true;
}

static const uint32_t TIPOS_SEGURANCA[] = {
    CYW43_AUTH_WPA2_AES_PSK,
    CYW43_AUTH_WPA2_MIXED_PSK,
    CYW43_AUTH_WPA3_WPA2_AES_PSK,
    CYW43_AUTH_WPA_TKIP_PSK,
};
static int tipo_que_funcionou = -1;

resultado_wifi_t wifi_conectar(const configuracao_t *cfg, uint32_t tempo_por_tentativa_ms) {
    if (!wifi_ativo || cfg->ssid[0] == '\0') return WIFI_SEM_CONFIGURACAO;

    if (cfg->senha[0] == '\0') {  // Rede aberta
        int r = cyw43_arch_wifi_connect_timeout_ms(cfg->ssid, NULL, CYW43_AUTH_OPEN, tempo_por_tentativa_ms);
        return r == 0 ? WIFI_OK : WIFI_FALHA;
    }

    const int total = (int)(sizeof(TIPOS_SEGURANCA) / sizeof(TIPOS_SEGURANCA[0]));
    bool senha_recusada = false;
    for (int i = 0; i < total; i++) {
        // Começa pelo tipo que já funcionou antes, se houver.
        int indice = tipo_que_funcionou >= 0 ? (tipo_que_funcionou + i) % total : i;
        int r = cyw43_arch_wifi_connect_timeout_ms(cfg->ssid, cfg->senha, TIPOS_SEGURANCA[indice],
                                                   tempo_por_tentativa_ms);
        if (r == 0) {
            tipo_que_funcionou = indice;
            return WIFI_OK;
        }
        if (r == PICO_ERROR_BADAUTH) senha_recusada = true;
        cyw43_arch_disable_sta_mode();  // Recomeça limpo antes da próxima tentativa
        cyw43_arch_enable_sta_mode();
    }
    if (senha_recusada) return WIFI_SENHA_INCORRETA;

    // Nenhuma tentativa chegou a testar a senha: verifica se a rede está ao alcance.
    typedef struct { const char *procurada; bool achou; } busca_t;
    busca_t busca = {cfg->ssid, false};
    wifi_procurar_redes(NULL, &busca, 8000);
    return busca.achou ? WIFI_FALHA : WIFI_REDE_NAO_ENCONTRADA;
}

const char *nome_resultado_wifi(resultado_wifi_t r) {
    switch (r) {
        case WIFI_OK: return "CONECTADO";
        case WIFI_SEM_CONFIGURACAO: return "SEM_CONFIGURACAO";
        case WIFI_SENHA_INCORRETA: return "SENHA_INCORRETA";
        case WIFI_REDE_NAO_ENCONTRADA: return "REDE_NAO_ENCONTRADA";
        default: return "FALHA";
    }
}

// ---------- Busca de redes ----------

typedef struct {
    rede_encontrada_t ao_encontrar;
    void *contexto;
    int total;
    char vistas[24][33];  // Evita repetir a mesma rede (vários roteadores ou canais)
} varredura_t;

static varredura_t varredura;

static int ao_receber_rede(void *env, const cyw43_ev_scan_result_t *resultado) {
    (void)env;
    if (!resultado || resultado->ssid_len == 0) return 0;
    char ssid[33];
    int n = resultado->ssid_len < 32 ? resultado->ssid_len : 32;
    memcpy(ssid, resultado->ssid, (size_t)n);
    ssid[n] = '\0';
    for (int i = 0; i < varredura.total && i < 24; i++)
        if (strcmp(varredura.vistas[i], ssid) == 0) return 0;
    if (varredura.total < 24) strcpy(varredura.vistas[varredura.total], ssid);
    varredura.total++;

    if (varredura.ao_encontrar) {
        varredura.ao_encontrar(ssid, resultado->rssi, resultado->channel, varredura.contexto);
    } else if (varredura.contexto) {
        // Uso interno: só verifica se a rede procurada apareceu.
        struct { const char *procurada; bool achou; } *busca = varredura.contexto;
        if (strcmp(busca->procurada, ssid) == 0) busca->achou = true;
    }
    return 0;
}

int wifi_procurar_redes(rede_encontrada_t ao_encontrar, void *contexto, uint32_t tempo_limite_ms) {
    if (!wifi_ativo) return 0;
    memset(&varredura, 0, sizeof(varredura));
    varredura.ao_encontrar = ao_encontrar;
    varredura.contexto = contexto;

    cyw43_wifi_scan_options_t opcoes = {0};
    if (cyw43_wifi_scan(&cyw43_state, &opcoes, NULL, ao_receber_rede) != 0) return 0;
    absolute_time_t fim = make_timeout_time_ms(tempo_limite_ms);
    while (cyw43_wifi_scan_active(&cyw43_state) && !time_reached(fim)) sleep_ms(50);
    return varredura.total;
}

bool wifi_conectado(void) {
    return wifi_ativo && cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP;
}

// ---------- Cliente HTTP mínimo (lwIP, API "raw") ----------

static void fechar(conexao_t *c) {
    if (c->pcb) {
        tcp_arg(c->pcb, NULL);
        tcp_recv(c->pcb, NULL);
        tcp_err(c->pcb, NULL);
        if (tcp_close(c->pcb) != ERR_OK) tcp_abort(c->pcb);
        c->pcb = NULL;
    }
}

static void ao_resolver_dns(const char *nome, const ip_addr_t *endereco, void *arg) {
    (void)nome;
    conexao_t *c = (conexao_t *)arg;
    if (endereco) {
        c->endereco = *endereco;
        c->dns = 1;
    } else {
        c->dns = -1;
    }
}

static err_t ao_receber(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    conexao_t *c = (conexao_t *)arg;
    if (!c) {
        if (p) pbuf_free(p);
        return ERR_OK;
    }
    if (p == NULL || err != ERR_OK) {  // Servidor encerrou a conexão
        c->concluido = true;
        fechar(c);
        if (p) pbuf_free(p);
        return ERR_OK;
    }
    int espaco = (int)sizeof(c->resposta) - 1 - c->recebido;
    if (espaco > 0) {
        int n = p->tot_len < espaco ? p->tot_len : espaco;
        pbuf_copy_partial(p, c->resposta + c->recebido, (u16_t)n, 0);
        c->recebido += n;
        c->resposta[c->recebido] = '\0';
    }
    tcp_recved(pcb, p->tot_len);
    pbuf_free(p);
    if (strstr(c->resposta, "\r\n")) {  // A linha de status já chegou
        c->concluido = true;
        fechar(c);
    }
    return ERR_OK;
}

static void ao_errar(void *arg, err_t err) {
    (void)err;
    conexao_t *c = (conexao_t *)arg;
    if (c) {
        c->pcb = NULL;  // O lwIP já liberou a conexão
        c->erro = true;
    }
}

static err_t ao_conectar(void *arg, struct tcp_pcb *pcb, err_t err) {
    conexao_t *c = (conexao_t *)arg;
    if (err != ERR_OK) {
        c->erro = true;
        return err;
    }
    if (tcp_write(pcb, c->requisicao, (u16_t)c->tamanho, TCP_WRITE_FLAG_COPY) != ERR_OK) {
        c->erro = true;
        return ERR_OK;
    }
    tcp_output(pcb);
    return ERR_OK;
}

static bool aguardar(volatile bool *a, volatile bool *b, uint32_t limite_ms) {
    absolute_time_t fim = make_timeout_time_ms(limite_ms);
    while (!*a && !*b) {
        if (time_reached(fim)) return false;
        sleep_ms(10);
    }
    return true;
}

resultado_envio_t notificacao_enviar(const configuracao_t *cfg, const pedido_t *pedido,
                                     uint32_t tempo_limite_ms) {
    if (!wifi_conectado()) return ENVIO_SEM_WIFI;

    static char requisicao[1024];
    int tamanho = montar_requisicao_ntfy(requisicao, sizeof(requisicao), SERVIDOR_NTFY,
                                         cfg->topico, cfg->nome, pedido);
    if (tamanho < 0) return ENVIO_FALHA;

    static conexao_t c;
    memset(&c, 0, sizeof(c));
    c.requisicao = requisicao;
    c.tamanho = tamanho;

    // 1. Descobre o endereço IP do servidor.
    cyw43_arch_lwip_begin();
    err_t r = dns_gethostbyname(SERVIDOR_NTFY, &c.endereco, ao_resolver_dns, &c);
    cyw43_arch_lwip_end();
    if (r == ERR_OK) c.dns = 1;
    else if (r != ERR_INPROGRESS) return ENVIO_FALHA;

    absolute_time_t fim_dns = make_timeout_time_ms(tempo_limite_ms);
    while (c.dns == 0 && !time_reached(fim_dns)) sleep_ms(10);
    if (c.dns != 1) return ENVIO_FALHA;

    // 2. Abre a conexão TCP na porta 80 e envia a requisição.
    cyw43_arch_lwip_begin();
    c.pcb = tcp_new_ip_type(IP_GET_TYPE(&c.endereco));
    if (c.pcb) {
        tcp_arg(c.pcb, &c);
        tcp_recv(c.pcb, ao_receber);
        tcp_err(c.pcb, ao_errar);
        r = tcp_connect(c.pcb, &c.endereco, 80, ao_conectar);
    }
    cyw43_arch_lwip_end();
    if (!c.pcb || r != ERR_OK) {
        cyw43_arch_lwip_begin();
        fechar(&c);
        cyw43_arch_lwip_end();
        return ENVIO_FALHA;
    }

    // 3. Aguarda a resposta do servidor.
    bool terminou = aguardar(&c.concluido, &c.erro, tempo_limite_ms);
    cyw43_arch_lwip_begin();
    if (!terminou && c.pcb) {
        tcp_arg(c.pcb, NULL);
        tcp_abort(c.pcb);
        c.pcb = NULL;
    }
    cyw43_arch_lwip_end();

    return (terminou && !c.erro && resposta_http_sucesso(c.resposta)) ? ENVIO_OK : ENVIO_FALHA;
}

const char *nome_resultado(resultado_envio_t r) {
    switch (r) {
        case ENVIO_OK: return "OK";
        case ENVIO_SEM_WIFI: return "SEM_WIFI";
        default: return "FALHA";
    }
}
