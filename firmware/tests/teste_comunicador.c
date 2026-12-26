// Testes da lógica do comunicador, executados no computador (sem a placa).
// Compilar: gcc -Wall -Isrc tests/teste_comunicador.c src/comunicador.c -o teste && ./teste
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "comunicador.h"

static int falhas = 0, total = 0;
#define VERIFICA(cond, desc) do { total++; if (cond) printf("ok   - %s\n", desc); \
    else { falhas++; printf("FALHA - %s\n", desc); } } while (0)

static const pedido_t *pedido_por_codigo(const char *codigo) {
    for (int i = 0; i < TOTAL_PEDIDOS; i++)
        if (strcmp(PEDIDOS[i].codigo, codigo) == 0) return &PEDIDOS[i];
    return NULL;
}

int main(void) {
    // ---------- Lista de pedidos ----------
    VERIFICA(TOTAL_PEDIDOS == 9, "lista tem 9 pedidos");
    VERIFICA(pedido_por_codigo("URGENTE") && pedido_por_codigo("URGENTE")->prioridade == 5,
             "ajuda urgente tem prioridade máxima (5)");
    int rotulos_ok = 1;
    for (int i = 0; i < TOTAL_PEDIDOS; i++)
        if (strlen(PEDIDOS[i].rotulo) > 18) rotulos_ok = 0;
    VERIFICA(rotulos_ok, "todos os rótulos cabem numa linha do display (18 caracteres)");

    // ---------- Navegação ----------
    VERIFICA(menu_mover(0, 1, 9) == 1, "avança um item");
    VERIFICA(menu_mover(8, 1, 9) == 0, "depois do último volta ao primeiro");
    VERIFICA(menu_mover(0, -1, 9) == 8, "antes do primeiro vai para o último");

    VERIFICA(joystick_direcao(2048, 700, false) == 0, "joystick no centro não move");
    VERIFICA(joystick_direcao(2600, 700, false) == 0, "pequena inclinação fica na zona morta");
    VERIFICA(joystick_direcao(4000, 700, false) == -1, "joystick para cima vai ao item anterior");
    VERIFICA(joystick_direcao(100, 700, false) == 1, "joystick para baixo vai ao próximo item");
    VERIFICA(joystick_direcao(4000, 700, true) == 1, "eixo invertido troca o sentido");

    navegador_t nav;
    navegador_iniciar(&nav, 450);
    int passos = navegador_atualizar(&nav, 1, 1000);
    passos += navegador_atualizar(&nav, 1, 1100);
    passos += navegador_atualizar(&nav, 1, 1300);
    VERIFICA(passos == 1, "inclinar e segurar por menos de 450 ms move só uma vez");
    passos += navegador_atualizar(&nav, 1, 1460);
    VERIFICA(passos == 2, "segurando o joystick, repete após 450 ms");
    navegador_atualizar(&nav, 0, 1500);
    VERIFICA(navegador_atualizar(&nav, 1, 1510) == 1, "soltar e inclinar de novo move na hora");

    // ---------- Controle de envio ----------
    controle_envio_t ctl;
    controle_iniciar(&ctl, 4000);
    VERIFICA(controle_pode_enviar(&ctl, 0, 100), "primeiro pedido é sempre enviado");
    controle_registrar_envio(&ctl, 0, 100);
    VERIFICA(!controle_pode_enviar(&ctl, 0, 1500), "toque duplo no mesmo pedido é ignorado");
    VERIFICA(controle_pode_enviar(&ctl, 3, 1500), "pedido diferente pode ser enviado logo em seguida");
    VERIFICA(controle_pode_enviar(&ctl, 0, 4200), "mesmo pedido volta a ser aceito após 4 s");

    // ---------- JSON e requisição ----------
    char esc[64];
    json_escapar(esc, sizeof(esc), "Dona \"Maria\"\\ok\n");
    VERIFICA(strcmp(esc, "Dona \\\"Maria\\\"\\\\ok\\u000a") == 0, "escapa aspas, barra e quebra de linha");
    VERIFICA(json_escapar(esc, 5, "texto longo") == -1, "recusa texto maior que o buffer");

    char req[1024];
    int tam = montar_requisicao_ntfy(req, sizeof(req), "ntfy.sh", "casa-maria-7f3k", "Dona Maria",
                                     pedido_por_codigo("AGUA"));
    VERIFICA(tam > 0 && (size_t)tam == strlen(req), "monta a requisição e informa o tamanho");
    VERIFICA(strncmp(req, "POST / HTTP/1.1\r\nHost: ntfy.sh\r\n", 32) == 0, "linha inicial e servidor corretos");
    VERIFICA(strstr(req, "\"topic\":\"casa-maria-7f3k\"") != NULL, "corpo contém o tópico");
    VERIFICA(strstr(req, "\"message\":\"Quero água\"") != NULL, "mensagem com acento em UTF-8");
    VERIFICA(strstr(req, "\"priority\":3") != NULL, "prioridade do pedido no corpo");

    const char *corpo = strstr(req, "\r\n\r\n") + 4;
    char cabecalho[64];
    snprintf(cabecalho, sizeof(cabecalho), "Content-Length: %d\r\n", (int)strlen(corpo));
    VERIFICA(strstr(req, cabecalho) != NULL, "Content-Length bate com o tamanho real do corpo");

    montar_requisicao_ntfy(req, sizeof(req), "ntfy.sh", "casa-maria-7f3k", "", pedido_por_codigo("URGENTE"));
    VERIFICA(strstr(req, "\"title\":\"Paciente\"") != NULL && strstr(req, "\"priority\":5") != NULL,
             "sem nome usa 'Paciente' e urgente sai com prioridade 5");
    VERIFICA(montar_requisicao_ntfy(req, 50, "ntfy.sh", "casa-maria-7f3k", "Ana", &PEDIDOS[0]) == -1,
             "recusa buffer pequeno demais");

    VERIFICA(resposta_http_sucesso("HTTP/1.1 200 OK\r\n"), "resposta 200 é sucesso");
    VERIFICA(!resposta_http_sucesso("HTTP/1.1 429 Too Many Requests"), "resposta 429 é falha");
    VERIFICA(!resposta_http_sucesso("lixo"), "resposta inválida é falha");

    // ---------- Configuração ----------
    configuracao_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    VERIFICA(configuracao_aplicar_linha(&cfg, "DADOS;1;2") == LINHA_IGNORADA, "ignora linhas que não são de configuração");
    VERIFICA(configuracao_aplicar_linha(&cfg, "CFG_SSID=Minha Casa 2.4G\r\n") == LINHA_CAMPO_ACEITO &&
             strcmp(cfg.ssid, "Minha Casa 2.4G") == 0, "aceita rede com espaços e remove a quebra de linha");
    VERIFICA(configuracao_aplicar_linha(&cfg, "CFG_SENHA=a=b;c") == LINHA_CAMPO_ACEITO &&
             strcmp(cfg.senha, "a=b;c") == 0, "senha pode conter '=' e ';'");
    VERIFICA(configuracao_aplicar_linha(&cfg, "CFG_TOPICO=tem espaco") == LINHA_CAMPO_INVALIDO,
             "recusa tópico com espaço");
    VERIFICA(configuracao_aplicar_linha(&cfg, "CFG_TOPICO=abc") == LINHA_CAMPO_INVALIDO,
             "recusa tópico curto demais (fácil de adivinhar)");
    VERIFICA(!configuracao_completa(&cfg), "configuração incompleta sem tópico");
    VERIFICA(configuracao_aplicar_linha(&cfg, "CFG_TOPICO=casa-maria-7f3k") == LINHA_CAMPO_ACEITO,
             "aceita tópico válido");
    VERIFICA(configuracao_completa(&cfg), "configuração completa com rede e tópico");
    char grande[80];
    memset(grande, 'x', sizeof(grande));
    memcpy(grande, "CFG_SSID=", 9);
    grande[79] = '\0';
    VERIFICA(configuracao_aplicar_linha(&cfg, grande) == LINHA_CAMPO_INVALIDO && strcmp(cfg.ssid, "Minha Casa 2.4G") == 0,
             "recusa nome de rede maior que 32 caracteres sem alterar o anterior");
    VERIFICA(configuracao_aplicar_linha(&cfg, "CFG_SALVAR") == LINHA_SALVAR, "reconhece o comando de salvar");

    printf("\n%d testes, %d aprovados, %d falhas\n", total, total - falhas, falhas);
    return falhas ? EXIT_FAILURE : EXIT_SUCCESS;
}
