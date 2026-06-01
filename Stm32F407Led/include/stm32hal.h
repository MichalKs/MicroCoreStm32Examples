
#pragma once

#include <functional>


class Stm32Hal {

public:
    static void initialize();
    
    static void registerHalFailureCallback(std::function<void()> halFailureCallback)
    {
        _halFailureCallback = std::move(halFailureCallback);
    }

    static void executeHalFailureCallback() {
        if (_halFailureCallback)
            _halFailureCallback();
    }

private:
    static void systemClockConfig();
    inline static std::function<void()> _halFailureCallback;
};
