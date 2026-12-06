#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "tasks.h"
#include <stdatomic.h>


#define LED_PIN GPIO_NUM_2

void led_init(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
}

void led_on(int level)
{
    gpio_set_level(LED_PIN, level);
}



_Atomic uint32_t led_period;

void led_task(void * params){
    TickType_t last_wake_time = xTaskGetTickCount();
    int led_state = 1;
    while (1)
    {

        led_on(led_state);
        led_state ^= 1;

        uint32_t period = atomic_load(&led_period);

        if (period == 0)
        {
            period = 10;
        }
        printf("LED PERIOD %lu\n",period);
        vTaskDelayUntil(&last_wake_time,pdMS_TO_TICKS(period));
    }
}


