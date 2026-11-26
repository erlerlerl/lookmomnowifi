#pragma once

#include <Arduino.h>
#include "driver/i2s.h"
#include "Protocol.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

class AudioTransmitter {

    public:
        explicit AudioTransmitter(i2s_port_t port);
        void playTone(float frequency, int duration);
        void sendBit(uint8_t bit);
        bool sendBits(const uint8_t *bits, size_t length);

        void begin();

    private:
        static constexpr int TX_BUFFER_SIZE = 256;
        int16_t txBuffer[TX_BUFFER_SIZE];
        float phase = 0.0f;

        static constexpr float AMPLITUDE = 2000.f;
        i2s_port_t port;

        struct TxJob {

            uint8_t bits[MAX_PACKET_BITS];
            size_t length;
        };

        QueueHandle_t txQueue = nullptr;
        TaskHandle_t txTaskHandle = nullptr;

        static void taskEntry(void *parameter);
        void taskLoop();


};
