// Comunicador Assistivo - BitDogLab (Raspberry Pi Pico W)
//
// Permite que uma pessoa com dificuldade para falar escolha um pedido
// (água, dor, banheiro, ajuda urgente...) com o joystick e o envie ao
// celular do cuidador pelo Wi-Fi, por meio do serviço de notificações ntfy.
//
// Joystick: navega pela lista.     Botão A ou clique no joystick: envia o pedido.
// Botão B segurado por 1 segundo: atalho direto para AJUDA URGENTE.
//
// A rede Wi-Fi e o tópico de notificação são configurados pela USB
// (painel/configurar.py) e guardados na memória flash da placa.

#include <stdio.h>
#include <string.h>

#include "buzzer.h"
#include "comunicador.h"
#include "config.h"
#include "configuracao.h"
#include "display_oled.h"
#include "hardware/watchdog.h"
#include "joystick.h"
#include "matriz_led.h"
#include "notificacao.h"
#include "pico/stdlib.h"

#define TEMPO_SEGURAR_B_MS 1000
#define INDICE_URGENTE (TOTAL_PEDIDOS - 1)

static configuracao_t cfg;
static bool configurado = false;
static int selecionado = 0;
static uint32_t total_enviados = 0;

static uint32_t agora_ms(void) { return to_ms_since_boot(get_absolute_time()); }

// ---------- Saídas ----------

static void led_rgb(bool r, bool g, bool b) {
    gpio_put(PINO_LED_VERMELHO, r);
    gpio_put(PINO_LED_VERDE, g);
    gpio_put(PINO_LED_AZUL, b);
}

static void bipes(int quantidade, int duracao_ms, int pausa_ms) {
    for (int i = 0; i < quantidade; i++) {
        buzzer_ligar(true);
        sleep_ms(duracao_ms);
        buzzer_ligar(false);
        sleep_ms(pausa_ms);
    }
}

static void mostrar_icone(int indice) {
    const pedido_t *p = &PEDIDOS[indice];
    matriz_icone(p->icone, p->r, p->g, p->b);
    matriz_enviar();
}

static void tela_lista(void) {
    oled_limpar();
    oled_texto(0, 0, "ESCOLHA O PEDIDO", 1);
    oled_texto(110, 0, wifi_conectado() ? "W" : (configurado ? "x" : "?"), 1);
    oled_linha_horizontal(0, 9, 128);

    // Quatro itens visíveis, com o selecionado destacado.
    int primeiro = selecionado - 1;
    if (primeiro < 0) primeiro = 0;
    if (primeiro > TOTAL_PEDIDOS - 4) primeiro = TOTAL_PEDIDOS - 4;
    for (int i = 0; i < 4; i++) {
        int indice = primeiro + i;
        int y = 12 + i * 11;
        if (indice == selecionado) {
            oled_retangulo(0, y - 1, 128, 10, true);
            oled_texto_cor(4, y, PEDIDOS[indice].rotulo, 1, false);
        } else {
            oled_texto(4, y, PEDIDOS[indice].rotulo, 1);
        }
    }
    oled_texto(0, 56, "A:enviar  B:urgente", 1);
    oled_atualizar();
    mostrar_icone(selecionado);
}

static void tela_mensagem(const char *titulo, const char *linha1, const char *linha2) {
    oled_limpar();
    oled_texto(0, 0, titulo, 1);
    oled_linha_horizontal(0, 9, 128);
    oled_texto(0, 20, linha1, 1);
    oled_texto(0, 32, linha2, 1);
    oled_atualizar();
}

// ---------- Envio ----------

static void enviar_pedido(int indice, controle_envio_t *controle) {
    const pedido_t *pedido = &PEDIDOS[indice];
    uint32_t instante = agora_ms();

    if (!controle_pode_enviar(controle, indice, instante)) {
        tela_mensagem(pedido->rotulo, "Pedido ja enviado.", "Aguarde um pouco.");
        sleep_ms(1500);
        return;
    }
    controle_registrar_envio(controle, indice, instante);
    total_enviados++;

    bool urgente = pedido->prioridade >= 5;
    tela_mensagem(pedido->rotulo, "Enviando ao", "cuidador...");
    led_rgb(0, 0, 1);
    bipes(1, 80, 0);

    resultado_envio_t resultado = ENVIO_SEM_WIFI;
    if (configurado) {
        if (!wifi_conectado()) wifi_conectar(&cfg, 5000);
        resultado = notificacao_enviar(&cfg, pedido, TEMPO_LIMITE_ENVIO_MS);
    }
    printf("PEDIDO;%lu;%lu;%s;%u;%s\n", (unsigned long)total_enviados, (unsigned long)instante,
           pedido->codigo, pedido->prioridade, nome_resultado(resultado));

    if (resultado == ENVIO_OK) {
        led_rgb(0, 1, 0);
        tela_mensagem(pedido->rotulo, "Cuidador avisado", "no celular.");
        bipes(2, 60, 80);
    } else {
        led_rgb(1, 0, 0);
        tela_mensagem(pedido->rotulo, "Sem internet:", "alerta so na placa.");
        bipes(3, 200, 150);
    }

    // Ajuda urgente sempre aciona o alarme local, para quem estiver por perto ouvir.
    if (urgente) {
        uint32_t fim = agora_ms() + DURACAO_ALARME_URGENTE_MS;
        bool aceso = false;
        while (agora_ms() < fim) {
            aceso = !aceso;
            buzzer_ligar(aceso);
            if (aceso) matriz_icone(pedido->icone, 255, 0, 0);
            else matriz_preencher(0, 0, 0);
            matriz_enviar();
            led_rgb(aceso, 0, 0);
            sleep_ms(200);
        }
        buzzer_ligar(false);
    } else {
        sleep_ms(1500);
    }
    led_rgb(0, 0, 0);
}

// ---------- Wi-Fi: mensagens e diagnóstico ----------

static void mostrar_resultado_wifi(resultado_wifi_t r) {
    switch (r) {
        case WIFI_OK:
            tela_mensagem("WI-FI", "Conectado.", "Pronto para uso.");
            break;
        case WIFI_SENHA_INCORRETA:
            tela_mensagem("WI-FI", "Senha incorreta.", "Rode configurar.py");
            break;
        case WIFI_REDE_NAO_ENCONTRADA:
            tela_mensagem("WI-FI", "Rede nao encontrada", "(use rede 2,4 GHz)");
            break;
        default:
            tela_mensagem("WI-FI", "Falha ao conectar.", "Alerta so na placa.");
            break;
    }
}

static void ao_encontrar_rede(const char *ssid, int sinal_dbm, int canal, void *contexto) {
    (void)contexto;
    printf("EVENTO;DIAG;REDE;%s;%d;%d\n", ssid, sinal_dbm, canal);
}

static const pedido_t PEDIDO_TESTE = {
    "TESTE", "TESTE", "Teste do comunicador: a conexão está funcionando.", "white_check_mark", 3,
    {0x00, 0x01, 0x02, 0x14, 0x08}, 0, 255, 0};

static void executar_diagnostico(void) {
    tela_mensagem("DIAGNOSTICO", "Procurando redes", "Wi-Fi...");
    printf("EVENTO;DIAG;INICIO\n");
    printf("EVENTO;DIAG;CONFIGURADA;%s;%d\n", configurado ? cfg.ssid : "", cfg.senha[0] ? 1 : 0);

    int total = wifi_procurar_redes(ao_encontrar_rede, NULL, 10000);
    printf("EVENTO;DIAG;TOTAL_REDES;%d\n", total);

    if (configurado) {
        tela_mensagem("DIAGNOSTICO", "Testando conexao", cfg.ssid);
        resultado_wifi_t r = wifi_conectado() ? WIFI_OK : wifi_conectar(&cfg, 8000);
        printf("EVENTO;DIAG;CONEXAO;%s\n", nome_resultado_wifi(r));
        mostrar_resultado_wifi(r);
        if (r == WIFI_OK) {
            resultado_envio_t envio = notificacao_enviar(&cfg, &PEDIDO_TESTE, TEMPO_LIMITE_ENVIO_MS);
            printf("EVENTO;DIAG;NOTIFICACAO;%s\n", nome_resultado(envio));
        }
    }
    printf("EVENTO;DIAG;FIM\n");
    sleep_ms(2500);
    tela_lista();
}

// ---------- Configuração pela USB ----------

static void processar_linha(const char *linha) {
    static configuracao_t nova;
    static bool editando = false;
    if (strncmp(linha, "CFG_", 4) != 0) return;
    if (strncmp(linha, "CFG_DIAGNOSTICO", 15) == 0) {
        executar_diagnostico();
        return;
    }
    if (!editando) {
        nova = cfg;  // Parte da configuração atual
        editando = true;
    }

    switch (configuracao_aplicar_linha(&nova, linha)) {
        case LINHA_CAMPO_ACEITO:
            printf("EVENTO;CFG_OK\n");
            break;
        case LINHA_CAMPO_INVALIDO:
            printf("EVENTO;CFG_ERRO\n");
            break;
        case LINHA_SALVAR:
            if (configuracao_completa(&nova)) {
                configuracao_salvar(&nova);
                printf("EVENTO;CONFIG_SALVA\n");
                tela_mensagem("CONFIGURACAO", "Salva. Reiniciando", "a placa...");
                sleep_ms(1000);
                watchdog_reboot(0, 0, 100);
                while (true) tight_loop_contents();
            }
            printf("EVENTO;CONFIG_INCOMPLETA\n");
            break;
        case LINHA_APAGAR:
            configuracao_apagar();
            printf("EVENTO;CONFIG_APAGADA\n");
            watchdog_reboot(0, 0, 100);
            while (true) tight_loop_contents();
        default:
            break;
    }
}

static void ler_usb(void) {
    static char linha[160];
    static size_t tamanho = 0;
    int c;
    while ((c = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT) {
        if (c == '\n' || c == '\r') {
            if (tamanho > 0) {
                linha[tamanho] = '\0';
                processar_linha(linha);
                tamanho = 0;
            }
        } else if (tamanho < sizeof(linha) - 1) {
            linha[tamanho++] = (char)c;
        }
    }
}

// ---------- Inicialização ----------

static void iniciar_entrada(uint pino) {
    gpio_init(pino);
    gpio_set_dir(pino, GPIO_IN);
    gpio_pull_up(pino);
}

static void iniciar_saida(uint pino) {
    gpio_init(pino);
    gpio_set_dir(pino, GPIO_OUT);
    gpio_put(pino, 0);
}

int main(void) {
    stdio_init_all();
    sleep_ms(1500);

    iniciar_entrada(PINO_BOTAO_A);
    iniciar_entrada(PINO_BOTAO_B);
    iniciar_entrada(PINO_JOYSTICK_BOTAO);
    iniciar_saida(PINO_LED_VERMELHO);
    iniciar_saida(PINO_LED_VERDE);
    iniciar_saida(PINO_LED_AZUL);

    joystick_iniciar();
    matriz_iniciar();
    oled_iniciar();
    buzzer_iniciar(2500);

    printf("# Comunicador Assistivo BitDogLab v1.0\n");
    printf("# PEDIDO;numero;tempo_ms;codigo;prioridade;entrega\n");

    configurado = configuracao_carregar(&cfg);
    if (!configurado) memset(&cfg, 0, sizeof(cfg));

    bool wifi_ok = wifi_iniciar();
    if (configurado && wifi_ok) {
        tela_mensagem("COMUNICADOR", "Conectando ao", "Wi-Fi...");
        matriz_preencher(0, 0, 120);
        matriz_enviar();
        resultado_wifi_t r = wifi_conectar(&cfg, TEMPO_LIMITE_WIFI_MS);
        printf("EVENTO;WIFI;%s\n", nome_resultado_wifi(r));
        mostrar_resultado_wifi(r);
    } else {
        printf("EVENTO;SEM_CONFIGURACAO\n");
        tela_mensagem("COMUNICADOR", "Wi-Fi nao configurado.", "Use configurar.py");
    }
    sleep_ms(1500);

    navegador_t navegador;
    navegador_iniciar(&navegador, INTERVALO_REPETICAO_MS);
    controle_envio_t controle;
    controle_iniciar(&controle, INTERVALO_MINIMO_MS);

    bool estado_anterior_enviar = false;
    uint32_t inicio_b = 0;
    bool b_disparado = false;
    uint32_t proxima_reconexao = agora_ms() + 60000;
    tela_lista();

    while (true) {
        ler_usb();
        uint32_t agora = agora_ms();

        // Navegação pelo joystick
        int direcao = joystick_direcao(joystick_ler_y(), ZONA_MORTA_JOYSTICK, INVERTER_EIXO_Y);
        int passo = navegador_atualizar(&navegador, direcao, agora);
        if (passo != 0) {
            selecionado = menu_mover(selecionado, passo, TOTAL_PEDIDOS);
            tela_lista();
        }

        // Botão A ou clique no joystick: envia o pedido selecionado
        bool enviar = !gpio_get(PINO_BOTAO_A) || !gpio_get(PINO_JOYSTICK_BOTAO);
        if (enviar && !estado_anterior_enviar) {
            enviar_pedido(selecionado, &controle);
            tela_lista();
        }
        estado_anterior_enviar = enviar;

        // Botão B segurado: atalho para ajuda urgente
        if (!gpio_get(PINO_BOTAO_B)) {
            if (inicio_b == 0) inicio_b = agora;
            if (!b_disparado && agora - inicio_b >= TEMPO_SEGURAR_B_MS) {
                b_disparado = true;
                selecionado = INDICE_URGENTE;
                enviar_pedido(INDICE_URGENTE, &controle);
                tela_lista();
            }
        } else {
            inicio_b = 0;
            b_disparado = false;
        }

        // Tenta reconectar ao Wi-Fi a cada minuto, se tiver caído
        if (configurado && wifi_ok && agora >= proxima_reconexao) {
            proxima_reconexao = agora + 60000;
            if (!wifi_conectado()) {
                resultado_wifi_t r = wifi_conectar(&cfg, 5000);
                printf("EVENTO;WIFI;%s\n", r == WIFI_OK ? "RECONECTADO" : nome_resultado_wifi(r));
                tela_lista();
            }
        }

        sleep_ms(20);
    }
}
