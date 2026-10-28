#include "AudioListener.hpp"
#include "freertos/portmacro.h"
#include <Arduino.h>
#include <math.h>

namespace {
    constexpr float MIN_SIGNAL_RMS = 500.f;
}

AudioListener::AudioListener(i2s_port_t port, BitCallback callback)
    : port(port), callback(callback) {

}

void AudioListener::listen() {
    windowPosition = 0;
    while (true) {
        size_t bytesRead = 0;
        const esp_err_t result =
            i2s_read(port, i2sBuffer, sizeof(i2sBuffer), &bytesRead,
                     portMAX_DELAY);
        if (result != ESP_OK || bytesRead < sizeof(int16_t)) {
            continue;
        }

        const size_t samplesRead = bytesRead / sizeof(int16_t);

        for (size_t i = 0; i < samplesRead; i++) {
            windowBuffer[windowPosition++] = i2sBuffer[i];

            if (windowPosition == BIT_SAMPLE_COUNT) {
              if (isSignalPresent(windowBuffer, BIT_SAMPLE_COUNT)){
                  const float power0 = calculateGoertzelPower(windowBuffer, BIT_SAMPLE_COUNT, FREQ_0);
                  const float power1 = calculateGoertzelPower(windowBuffer, BIT_SAMPLE_COUNT, FREQ_1);

                  const uint8_t bit = (power0 > power1) ? 0 : 1;

                  emitBit(bit);
              }
              windowPosition = 0;
            }
        }
    }
}

void AudioListener::emitBit(uint8_t bit) {
    if (callback != nullptr) {
        callback(bit & 1U);
  }
}

bool AudioListener::isSignalPresent(const int16_t* samples,
                                    size_t sampleCount) {
    if (samples == nullptr || sampleCount == 0) {
        return false;
    }

    double sumSquares = 0.0;

    for (size_t i = 0; i < sampleCount; i++) {
        const double sample = samples[i];
        sumSquares += sample*sample;
    }

    const float rms = static_cast<float>(sqrt(sumSquares / sampleCount));

    return rms >= MIN_SIGNAL_RMS;
}

float AudioListener::calculateGoertzelPower(const int16_t *samples,
                                            size_t sampleCount,
                                            float frequency) {
  if (samples == nullptr || sampleCount == 0 || frequency <= 0.0f ||
      frequency >= SAMPLE_RATE / 2.0f) {
      return 0.0f;
  }

  const float omega = 2.0f * PI * frequency / SAMPLE_RATE;

  const float coefficient = 2.0f * cosf(omega);

  float q0 = 0.0f;
  float q1 = 0.0f;
  float q2 = 0.0f;

  for (size_t i = 0; i < sampleCount; i++) {
      q0 = coefficient * q1 - q2 + samples[i];
      q2 = q1;
      q1 = q0;
  }

  const float power = q1 * q1 + q2 * q2 - coefficient * q1 * q2;

  return power > 0.0f ? power : 0.0f;
}
