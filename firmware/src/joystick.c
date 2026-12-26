#include "joystick.h"

#include "config.h"
#include "hardware/adc.h"

void joystick_iniciar(void) {
    adc_init();
    adc_gpio_init(PINO_JOYSTICK_Y);
}

uint16_t joystick_ler_y(void) {
    adc_select_input(CANAL_ADC_JOY_Y);
    return adc_read();
}
