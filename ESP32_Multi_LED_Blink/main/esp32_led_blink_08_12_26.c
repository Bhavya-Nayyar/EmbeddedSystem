#include "stdio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define RED_LED GPIO_NUM_4
#define BLUE_LED GPIO_NUM_5
#define GREEN_LED GPIO_NUM_18

void app_main(void)
{
  gpio_set_direction(RED_LED, GPIO_MODE_OUTPUT);
  gpio_set_direction(BLUE_LED, GPIO_MODE_OUTPUT);
  gpio_set_direction(GREEN_LED, GPIO_MODE_OUTPUT);

  int level = 0;

  while (1) {
    level = !level;

    gpio_set_level(RED_LED, level);
    vTaskDelay(500 / portTICK_PERIOD_MS);

    gpio_set_level(BLUE_LED, level);
    vTaskDelay(1000 / portTICK_PERIOD_MS);

    gpio_set_level(GREEN_LED, level);
    vTaskDelay(1500 / portTICK_PERIOD_MS);
  }

  return 0;
}
