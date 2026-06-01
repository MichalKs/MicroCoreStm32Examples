#include "stm32f4xx_hal.h"
#include "stm32gpiopin.h"
#include "stm32hal.h"
#include "stm32uart.h"
#include <microcore/peripherals/outputs/led.h>
#include <microcore/platform/timer/systemclock.h>
#include <microcore/platform/timer/timer.h>
#include <microcore/platform/serial/serialport.h>
#include <cstdio>

extern void Syscalls_setWriteFunction(std::function<void(char)>);

// Global so handlers.cpp can route HAL callbacks and the IRQ handler via
// Stm32Uart::findByHandle() / handleIrqFor() without knowing the variable name.
Stm32Uart uart2(
    USART2,
    GPIOA, GPIO_PIN_2, GPIO_AF7_USART2,
    GPIOA, GPIO_PIN_3, GPIO_AF7_USART2,
    USART2_IRQn);

SerialPort<Stm32Uart> serial(uart2);

int main(void)
{
    Stm32Hal::initialize();

    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    // LED for HAL errors
    Stm32GpioPin redPin(GPIOD, GPIO_PIN_14, GpioDirection::Output);
    Led<Stm32GpioPin> redLed(redPin, true);
    redLed.off();
    Stm32Hal::registerHalFailureCallback([&] { redLed.on(); });

    Stm32GpioPin greenPin (GPIOD, GPIO_PIN_12, GpioDirection::Output);
    Stm32GpioPin orangePin(GPIOD, GPIO_PIN_13, GpioDirection::Output);
    Stm32GpioPin bluePin  (GPIOD, GPIO_PIN_15, GpioDirection::Output);

    Led<Stm32GpioPin> greenLed (greenPin,  true);
    Led<Stm32GpioPin> orangeLed(orangePin, true);
    Led<Stm32GpioPin> blueLed  (bluePin,   true);

    uart2.init(115200);

    // Route printf/puts through SerialPort
    Syscalls_setWriteFunction([](char c) { serial.putChar(c); });

    serial.onFrame([&](const char* frame, size_t len) {
        printf("Got: %.*s\r\n", static_cast<int>(len), frame);
        if (len == 1 && frame[0] == 'g') greenLed.toggle();
        if (len == 1 && frame[0] == 'o') orangeLed.toggle();
        if (len == 1 && frame[0] == 'b') blueLed.toggle();
    });

    printf("STM32F407 ready\r\n");

    Timer blinkTimer([&] {
        greenLed.toggle();
        orangeLed.toggle();
        blueLed.toggle();
    }, 1000);
    blinkTimer.start();

    while (true)
    {
        blinkTimer.process();
        serial.process();
    }
}
