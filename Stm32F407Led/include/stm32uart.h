#pragma once

#include "stm32f4xx_hal.h"
#include <cstddef>
#include <cstdint>
#include <functional>

// Caller must enable peripheral clocks before calling init():
//   __HAL_RCC_USARTx_CLK_ENABLE()
//   __HAL_RCC_GPIOx_CLK_ENABLE() for TX and RX ports
//
// Multiple instances are supported via a static registry; HAL callbacks in
// handlers.cpp route to the right instance through findByHandle() /
// handleIrqFor().

class Stm32Uart {
public:
    using TxDrainCallback = std::function<size_t(uint8_t*, size_t)>;
    using RxByteCallback  = std::function<void(uint8_t)>;

    Stm32Uart(
        USART_TypeDef* instance,
        GPIO_TypeDef*  txPort, uint16_t txPin, uint8_t txAf,
        GPIO_TypeDef*  rxPort, uint16_t rxPin, uint8_t rxAf,
        IRQn_Type      irqn,
        uint32_t       irqPriority = 5)
        :
        _instance(instance),
        _txPort(txPort), _txPin(txPin), _txAf(txAf),
        _rxPort(rxPort), _rxPin(rxPin), _rxAf(rxAf),
        _irqn(irqn),
        _irqPriority(irqPriority)
    {
        if (_instanceCount < MaxInstances)
            _instances[_instanceCount++] = this;
    }

    void init(uint32_t baudRate) {
        initGpio();

        _handle.Instance          = _instance;
        _handle.Init.BaudRate     = baudRate;
        _handle.Init.WordLength   = UART_WORDLENGTH_8B;
        _handle.Init.StopBits     = UART_STOPBITS_1;
        _handle.Init.Parity       = UART_PARITY_NONE;
        _handle.Init.Mode         = UART_MODE_TX_RX;
        _handle.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
        _handle.Init.OverSampling = UART_OVERSAMPLING_16;
        HAL_UART_Init(&_handle);

        HAL_NVIC_SetPriority(_irqn, _irqPriority, 0);
        HAL_NVIC_EnableIRQ(_irqn);

        HAL_UART_Receive_IT(&_handle, _rxBuf, 1);
    }

    void setTxDrainCallback(TxDrainCallback cb) { _txDrain = std::move(cb); }
    void setRxByteCallback(RxByteCallback cb)   { _rxByte  = std::move(cb); }

    void disableIrq() { HAL_NVIC_DisableIRQ(_irqn); }
    void enableIrq()  { HAL_NVIC_EnableIRQ(_irqn);  }

    bool isTxActive() const { return _txActive; }

    void startTx() {
        if (!_txDrain) return;
        size_t len = _txDrain(_txHalBuf, sizeof(_txHalBuf));
        if (len > 0) {
            HAL_UART_Transmit_IT(&_handle, _txHalBuf, static_cast<uint16_t>(len));
            _txActive = true;
        }
    }

    // Called from HAL_UART_TxCpltCallback in handlers.cpp
    void onTxComplete() {
        if (!_txDrain) { _txActive = false; return; }
        size_t len = _txDrain(_txHalBuf, sizeof(_txHalBuf));
        if (len > 0) {
            HAL_UART_Transmit_IT(&_handle, _txHalBuf, static_cast<uint16_t>(len));
        } else {
            _txActive = false;
        }
    }

    // Called from HAL_UART_RxCpltCallback in handlers.cpp
    void onRxComplete() {
        if (_rxByte) _rxByte(_rxBuf[0]);
        HAL_UART_Receive_IT(&_handle, _rxBuf, 1);
    }

    void handleIrq() { HAL_UART_IRQHandler(&_handle); }

    static Stm32Uart* findByHandle(UART_HandleTypeDef* h) {
        for (uint8_t i = 0; i < _instanceCount; i++)
            if (&_instances[i]->_handle == h)
                return _instances[i];
        return nullptr;
    }

    static void handleIrqFor(USART_TypeDef* instance) {
        for (uint8_t i = 0; i < _instanceCount; i++)
            if (_instances[i]->_handle.Instance == instance)
                HAL_UART_IRQHandler(&_instances[i]->_handle);
    }

private:
    void initGpio() {
        GPIO_InitTypeDef gpio{};
        gpio.Mode  = GPIO_MODE_AF_PP;
        gpio.Pull  = GPIO_PULLUP;
        gpio.Speed = GPIO_SPEED_FAST;

        gpio.Pin       = _txPin;
        gpio.Alternate = _txAf;
        HAL_GPIO_Init(_txPort, &gpio);

        gpio.Pin       = _rxPin;
        gpio.Alternate = _rxAf;
        HAL_GPIO_Init(_rxPort, &gpio);
    }

    static constexpr uint8_t MaxInstances = 4;
    static constexpr size_t  HAL_TX_BUF   = 256;

    USART_TypeDef* _instance;
    GPIO_TypeDef*  _txPort;
    uint16_t       _txPin;
    uint8_t        _txAf;
    GPIO_TypeDef*  _rxPort;
    uint16_t       _rxPin;
    uint8_t        _rxAf;
    IRQn_Type      _irqn;
    uint32_t       _irqPriority;

    UART_HandleTypeDef _handle   {};
    TxDrainCallback    _txDrain;
    RxByteCallback     _rxByte;
    volatile bool      _txActive {};
    uint8_t            _txHalBuf[HAL_TX_BUF] {};
    uint8_t            _rxBuf[1] {};

    inline static Stm32Uart* _instances[MaxInstances] {};
    inline static uint8_t    _instanceCount {};
};
