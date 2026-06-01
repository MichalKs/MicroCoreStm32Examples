#include "stm32f4xx_hal.h"
#include "stm32hal.h"
#include "stm32uart.h"
#include <microcore/platform/timer/systemclock.h>

extern "C" void SysTick_Handler(void)
{
    HAL_IncTick();
    SystemClock::tickMillis();
}

extern "C" void USART2_IRQHandler(void)
{
    Stm32Uart::handleIrqFor(USART2);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef* h)
{
    if (auto* u = Stm32Uart::findByHandle(h)) u->onTxComplete();
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef* h)
{
    if (auto* u = Stm32Uart::findByHandle(h)) u->onRxComplete();
}

extern "C" void NMI_Handler(void) {

}

extern "C" void HardFault_Handler(void) {
    Stm32Hal::executeHalFailureCallback();
    while (true) {

    }
}

extern "C" void MemManage_Handler(void) {
    Stm32Hal::executeHalFailureCallback();
    while (true) {

    }
}

extern "C" void BusFault_Handler(void) {
    Stm32Hal::executeHalFailureCallback();
    while (true) {

    }
}

extern "C" void UsageFault_Handler(void) {
    Stm32Hal::executeHalFailureCallback();
    while (true) {

    }
}

void SVC_Handler(void) {

}

void DebugMon_Handler(void) {

}

void PendSV_Handler(void) {

}