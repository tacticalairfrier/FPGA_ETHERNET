#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "pico/stdlib.h"
#include "rmii_mdio.h"

//define the MDIO and MDC pins
#define MDIO 20
#define MDC 21

//fxn prototypes
void led_init(void);
void led_set(bool ledenable);
char* getstring(void);

void led_init(void) {
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
}

void led_set(bool ledenable) {
    gpio_put(PICO_DEFAULT_LED_PIN, ledenable);
}

int main() {
    stdio_init_all();
    led_init();
    smi_init();
    char* inputbuf;
    bool worked;
    //inf loop
    while (true) {
        inputbuf = getstring();
        led_set(true);
        //replace the /n end of string with null character
        for (uint8_t i = 0; i < 30;i++) {
            if (inputbuf[i] == '\n') {
                inputbuf[i] = '\0';
            }
        }
        printf("%s\n", inputbuf);
        worked = parsestring(inputbuf);
        led_set(false);
        sleep_ms(1000);
        free(inputbuf);
    }
}
