#pragma once

#include "Protocol.hpp"
#include "driver/i2s.h"
#include <stdint.h>
#include <stddef.h>

class AudioListener {
    public:
        using BitCallback = void (*)(uint8_t bit);
        explicit AudioListener(i2s_port_t port, BitCallback callback);

        void listen();

    private:
        i2s_port_t port;
        BitCallback callback;


        // I2S Receive Buffer
        static constexpr size_t RX_BUFFER_SIZE = 512;
        int32_t i2sBuffer[RX_BUFFER_SIZE];

        // Buffer for Goertzel

        static constexpr size_t BIT_SAMPLE_COUNT = (SAMPLE_RATE * BITLENGTH + 999) / 1000;

        int16_t windowBuffer[BIT_SAMPLE_COUNT];
        size_t windowPosition = 0;

        void emitBit(uint8_t bit);


        float calculateGoertzelPower(const int16_t *samples, size_t sampleCount,
                                     float frequency);

        bool isSignalPresent(const int16_t* samples, size_t sampleCount);



};
