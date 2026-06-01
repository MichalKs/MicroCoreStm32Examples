#pragma once

#include "stm32f4xx_hal.h"

enum class GpioDirection
{
    Input,
    Output
};

enum class GpioPull
{
    None,
    Up,
    Down
};

class Stm32GpioPin
{
public:

    Stm32GpioPin(
        GPIO_TypeDef* port,
        uint16_t pin,
        GpioDirection direction,
        GpioPull pull = GpioPull::None)
        :
        _port(port),
        _pin(pin)
    {
        GPIO_InitTypeDef gpio{};

        gpio.Pin = pin;

        switch(direction)
        {
            case GpioDirection::Input:
                gpio.Mode = GPIO_MODE_INPUT;
                break;

            case GpioDirection::Output:
                gpio.Mode = GPIO_MODE_OUTPUT_PP;
                break;
        }

        switch(pull)
        {
            case GpioPull::None:
                gpio.Pull = GPIO_NOPULL;
                break;

            case GpioPull::Up:
                gpio.Pull = GPIO_PULLUP;
                break;

            case GpioPull::Down:
                gpio.Pull = GPIO_PULLDOWN;
                break;
        }

        gpio.Speed = GPIO_SPEED_FREQ_LOW;

        HAL_GPIO_Init(port, &gpio);
    }

    void set(bool value)
    {
        HAL_GPIO_WritePin(
            _port,
            _pin,
            value ? GPIO_PIN_SET
                  : GPIO_PIN_RESET);
    }

    bool get() const
    {
        return HAL_GPIO_ReadPin(
            _port,
            _pin) == GPIO_PIN_SET;
    }

private:

    GPIO_TypeDef* _port;
    uint16_t _pin;
};