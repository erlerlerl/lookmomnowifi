#include <Arduino.h>
#include "AudioTransmitter.hpp"
#include "Protocol.hpp"
#include "driver/i2s.h"
#include <math.h>

AudioTransmitter::AudioTransmitter(i2s_port_t port) : port(port) {}


void AudioTransmitter::playTone(float frequency, int duration) { //duration in ms
    // const float amplitude = 10000.f;
    static float phase = 0.0f;

    const float phaseIncrement = 2.0f * PI * frequency / SAMPLE_RATE;

    const int totalSamples = SAMPLE_RATE * duration / 1000;

    int samplesWritten = 0;

    while (samplesWritten < totalSamples) {

        int samplesToWrite = min(TX_BUFFER_SIZE, totalSamples - samplesWritten);

        for (int i = 0; i < samplesToWrite; i++) {
            txBuffer[i] = (int32_t)(AMPLITUDE * INT32_MAX * sinf(phase));
            phase += phaseIncrement;

            if (phase >= 2 * PI) {
                phase-=2*PI;
            }
        }

        size_t bytesWritten = 0;
        i2s_write(port, txBuffer, samplesToWrite * sizeof(int32_t), &bytesWritten,
                    portMAX_DELAY
        );

        samplesWritten += bytesWritten / sizeof(int32_t);
    }

}

void AudioTransmitter::sendBit(uint8_t bit) {
   const float frequency = bit == 0 ? FREQ_0 : FREQ_1;
   Serial.printf("BITLENGTH = %d\n", BITLENGTH);
   playTone(frequency, BITLENGTH);
}

bool AudioTransmitter::sendBits(const uint8_t *bits, size_t length) {

  if (bits == nullptr) {
      Serial.println("TX ERROR: bits is nullptr!");
      return false;
  }

  if (length == 0) {
      Serial.println("TX ERROR: length is 0");
      return false;
  }
  if (length > MAX_PACKET_BITS) {
      Serial.printf("TX ERROR: length %u > MAX_PACKET_BITS %u\n", (unsigned) length, (unsigned) MAX_PACKET_BITS);
      return false;
  }
  if (txQueue == nullptr) {
      Serial.println("TX ERROR: txQueue is nullptr - begin() missing?");
      return false;
  }

  TxJob job{};

  memcpy(job.bits, bits, length);
  job.length = length;

  return xQueueSend(txQueue, &job, 0) == pdTRUE;

}

void AudioTransmitter::begin() {

    txQueue = xQueueCreate(2, sizeof(TxJob));

    xTaskCreate(taskEntry, "AudioTX", 4096, this, 2, &txTaskHandle);

}

void AudioTransmitter::taskEntry(void *parameter) {
    AudioTransmitter *self = static_cast<AudioTransmitter *>(parameter);

    self->taskLoop();
}

void AudioTransmitter::taskLoop() {

    TxJob job;

    while (true) {

      if (xQueueReceive(txQueue, &job, portMAX_DELAY) == pdTRUE) {
          Serial.printf("TX START - %u bits\n", (unsigned) job.length);
          uint32_t startTime = millis();
        for (size_t i = 0; i < job.length; i++) {

            sendBit(job.bits[i]);

        }
        Serial.printf("TX END - Duration: %lu ms\n", (unsigned long)(millis() - startTime));
      }

    }

}
