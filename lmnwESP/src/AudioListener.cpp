#include "AudioListener.hpp"
#include "freertos/portmacro.h"
#include <Arduino.h>
#include <math.h>

namespace {
    constexpr float THRESHOLD = 0.01f;
    constexpr float POWER_THRESHOLD = 100.0f;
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
        if (result != ESP_OK || bytesRead < sizeof(int32_t)) {
            continue;
        }

        // some commented out logic to check whether listening task is working
        // static uint32_t readCounter = 0;

        // readCounter++;

        // if (readCounter % 100 == 0) {
        //     Serial.println("RX running");
        // }

        const size_t samplesRead = bytesRead / sizeof(int32_t);

        for (size_t i = 0; i < samplesRead; i++) {
          // windowBuffer[windowPosition++] = i2sBuffer[i];
          //
          const float sample = static_cast<float>(i2sBuffer[i]) / 2147483648.0f;

          windowBuffer[windowPosition++] = sample;

            if (windowPosition >= BIT_SAMPLE_COUNT) {

                const float rms = calculateRMS(windowBuffer, BIT_SAMPLE_COUNT);

                if (rms >= THRESHOLD) {

                  // Serial.printf("Signal Present!\n");
                  const float power0 = calculateGoertzelPower(windowBuffer, BIT_SAMPLE_COUNT, FREQ_0);
                  const float power1 = calculateGoertzelPower(windowBuffer, BIT_SAMPLE_COUNT, FREQ_1);

                  const float maxPower = fmaxf(power0, power1);

                  if (maxPower > POWER_THRESHOLD) {
                      const uint8_t bit = (power0 > power1) ? 0 : 1;

                      emitBit(bit);
                  }
                }

              // if (isSignalPresent(windowBuffer, BIT_SAMPLE_COUNT)){
              //     Serial.printf("Signal Present!");
              //     const float power0 = calculateGoertzelPower(windowBuffer, BIT_SAMPLE_COUNT, FREQ_0);
              //     const float power1 = calculateGoertzelPower(windowBuffer, BIT_SAMPLE_COUNT, FREQ_1);

              //     const uint8_t bit = (power0 > power1) ? 0 : 1;

              //     emitBit(bit);
              // }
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

float AudioListener::calculateRMS(const float* samples,
                                    size_t count) {

    float sumSquares = 0.0f;

    for (size_t i = 0; i < count; i++) {
        sumSquares += samples[i] * samples[i];
    }

    return sqrtf(sumSquares/count);
}

// bool AudioListener::isSignalPresent(const int16_t* samples,
//                                     size_t sampleCount) {
//     if (samples == nullptr || sampleCount == 0) {
//         return false;
//     }

//     double sumSquares = 0.0;

//     for (size_t i = 0; i < sampleCount; i++) {
//         const double sample = samples[i];
//         sumSquares += sample*sample;
//     }

//     const float rms = sqrt(sumSquares / sampleCount) / static_cast<float>(INT16_MAX);



//     // Serial.printf("Measured rms: %0.4f\n", rms);

//     return rms >= MIN_SIGNAL_RMS;
// }

float AudioListener::calculateGoertzelPower(const float *samples,
                                            size_t sampleCount,
                                            float frequency) {

    const int k = roundf(static_cast<float>(sampleCount) * frequency / SAMPLE_RATE);
    const float omega = 2.0f * PI * k / sampleCount;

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
