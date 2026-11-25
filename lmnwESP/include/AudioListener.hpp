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
        static constexpr size_t RX_BUFFER_SIZE = 256;
        int32_t i2sBuffer[RX_BUFFER_SIZE];

        // Buffer for Goertzel

        static constexpr size_t BIT_SAMPLE_COUNT = SAMPLE_RATE * BITLENGTH / 1000;

        float windowBuffer[BIT_SAMPLE_COUNT];
        size_t windowPosition = 0;

        void emitBit(uint8_t bit);

        float calculateRMS(const float* samples, size_t count);

        float calculateGoertzelPower(const float *samples, size_t sampleCount,
                                     float frequency);



};
