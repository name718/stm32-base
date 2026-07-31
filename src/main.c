#include "main.h"

void SystemClock_Config(void);

int main(void) {
    // 1. Initialize the HAL Library
    HAL_Init();

    // 2. Configure the system clock
    SystemClock_Config();

    // 3. Initialize peripherals here
    // e.g. MX_GPIO_Init();

    // 4. Infinite loop
    while (1) {
        // Application logic here
    }
}

// Example System Clock Configuration (Will need to be adapted to your specific MCU)
void SystemClock_Config(void) {
    // Clock configuration logic goes here
}

// HAL Error Handler
void Error_Handler(void) {
    __disable_irq();
    while (1) {
    }
}
