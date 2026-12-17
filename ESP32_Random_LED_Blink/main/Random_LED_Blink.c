#include "stdio.h"
#include "time.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define RED_LED     GPIO_NUM_4
#define BLUE_LED    GPIO_NUM_5
#define GREEN_LED   GPIO_NUM_18

int choice = 0;

int randomChoice() {
    choice = (rand() % 3) + 1;

    return choice;
}

void app_main(void)
{
  gpio_set_direction(RED_LED, GPIO_MODE_OUTPUT);
  gpio_set_direction(BLUE_LED, GPIO_MODE_OUTPUT);
  gpio_set_direction(GREEN_LED, GPIO_MODE_OUTPUT);

  srand(time(NULL));

  while (1) {
    choice = randomChoice();

    gpio_set_level(RED_LED, 0);
    gpio_set_level(BLUE_LED, 0);
    gpio_set_level(GREEN_LED, 0);

    if (choice == 1) {
      gpio_set_level(RED_LED, 1);
      vTaskDelay(pdMS_TO_TICKS(500));
    } else if (choice == 2) {
      gpio_set_level(BLUE_LED, 1);
      vTaskDelay(pdMS_TO_TICKS(500));
    } else {
      gpio_set_level(GREEN_LED, 1);
      vTaskDelay(pdMS_TO_TICKS(500));
    }
  }
}