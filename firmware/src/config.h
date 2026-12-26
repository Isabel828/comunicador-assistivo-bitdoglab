#ifndef CONFIG_H
#define CONFIG_H

// ===== Pinagem da BitDogLab =====
#define PINO_JOYSTICK_Y      26   // ADC 0
#define CANAL_ADC_JOY_Y      0
#define PINO_JOYSTICK_BOTAO  22
#define PINO_BOTAO_A         5    // Enviar o pedido selecionado
#define PINO_BOTAO_B         6    // Voltar ao início da lista
#define PINO_MATRIZ          7
#define PINO_BUZZER          21
#define PINO_LED_VERMELHO    13
#define PINO_LED_VERDE       11
#define PINO_LED_AZUL        12
#define PINO_I2C_SDA         14
#define PINO_I2C_SCL         15
#define ENDERECO_OLED        0x3C

// ===== Joystick =====
#define ZONA_MORTA_JOYSTICK  700   // Distância do centro (0 a 2048) ignorada
#define INTERVALO_REPETICAO_MS 450 // Segurando o joystick, avança um item a cada intervalo
#define INVERTER_EIXO_Y      0     // 1 se "para cima" estiver descendo na lista

// ===== Pedidos =====
#define INTERVALO_MINIMO_MS  4000  // Ignora o mesmo pedido repetido em menos tempo (toque duplo)
#define DURACAO_ALARME_URGENTE_MS 5000

// ===== Notificação =====
#define SERVIDOR_NTFY        "ntfy.sh"
#define TEMPO_LIMITE_ENVIO_MS 10000
#define TEMPO_LIMITE_WIFI_MS  10000  // Por tipo de segurança testado

#define BRILHO_MATRIZ        32

#endif
