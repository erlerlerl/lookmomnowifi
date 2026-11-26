#include <Arduino.h>
#include "driver/i2s.h"

#include "Protocol.hpp"
#include "PacketDecoder.hpp"
#include "PacketEncoder.hpp"
#include "AudioTransmitter.hpp"
#include "AudioListener.hpp"

// Ports

constexpr int I2S_BCLK = 26;
constexpr int I2S_WS = 25;
constexpr int I2S_DIN = 33;
constexpr int I2S_DOUT = 32; //change to 32 for protoboard prototype I, 22 for Breadboard

// General Setup

constexpr i2s_port_t I2S_PORT = I2S_NUM_0;
constexpr int FRAMES = 256; //DMA BUFFER LENGTH
// int32_t i2sBuffer[FRAMES];
// constexpr int WINDOW_SIZE = SAMPLE_RATE * BITLENGTH / 1000;
// float windowBuffer[WINDOW_SIZE];
// int windowIndex = 0;

// Audio RX Stuff

constexpr float THRESHOLD = 0.01f;
constexpr float POWER_THRESHOLD = 100.0f;


// Packet RX Stuff

constexpr int MAX_RECEIVED_BITS = 4096;

int receivedBits[MAX_RECEIVED_BITS];
int receivedBitCount = 0;

AudioTransmitter transmitter(I2S_PORT);
PacketDecoder decoder;


// Network stuff!

constexpr uint8_t NODE_ID = 0x01;

void onBitReceived(uint8_t bit) {
    Packet packet{};

    // Serial.printf("%Received Bit: %u\n", bit);

    if (decoder.feedBit(bit, packet)) {
      Serial.printf("Packet received successfully!\n");
        Serial.printf(": ");
        Serial.write(packet.payload, packet.payloadLength);
        Serial.printf("\n");
    }
}

AudioListener listener(I2S_PORT, onBitReceived);

void listenerTask(void *parameter) {
    AudioListener *audioListener = static_cast<AudioListener *>(parameter);

    audioListener->listen();
    vTaskDelete(nullptr);
}




void setupI2S() {
    i2s_config_t config = {};
    config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_TX);

    config.sample_rate = SAMPLE_RATE;
    config.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
    config.channel_format = I2S_CHANNEL_FMT_ONLY_RIGHT;
    config.communication_format = I2S_COMM_FORMAT_I2S;
    config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
    config.dma_buf_count = 8;
    config.dma_buf_len = FRAMES;
    config.tx_desc_auto_clear = true;
    config.fixed_mclk = 0;

    esp_err_t err = i2s_driver_install(I2S_PORT, &config, 0, nullptr);
    if (err != ESP_OK) {
        Serial.printf("I2S driver error: %d\n", err);
        while (true)
            delay(1000);
    }

    i2s_pin_config_t pins = {};
    pins.bck_io_num = I2S_BCLK;
    pins.ws_io_num = I2S_WS;
    pins.data_out_num = I2S_DOUT;
    pins.data_in_num = I2S_DIN;
    pins.mck_io_num = I2S_PIN_NO_CHANGE;

    err = i2s_set_pin(I2S_PORT, &pins);
    if (err != ESP_OK) {
        Serial.printf("I2S pin error: %d\n", err);
        while (true)
            delay(1000);
    }

    i2s_zero_dma_buffer(I2S_PORT);
}


void setup() {
    Serial.begin(115200);
    delay(500);

    setupI2S();

    delay(1500);

    transmitter.begin();

    Serial.printf("Transmitter started!");

    xTaskCreate(listenerTask, "AudioListener", 4096, &listener, 1, nullptr);

    Serial.printf("Listener running!\n Waiting for packet...\n");

    // delay(500);

    Packet packet;
    memcpy(packet.payload, "hello", 5);
    packet.payloadLength = 5;
    uint8_t bits[MAX_PACKET_BITS];
    size_t bitCount = 0;

    PacketEncoder::encodePacket(packet, bits, MAX_PACKET_BITS, bitCount);
    if(transmitter.sendBits(bits, bitCount)){

    Serial.println("Packet queued");

    } else {

        Serial.println("TX Queue full or invalid packet!");
    }



    memcpy(packet.payload, "world", 6);
    packet.payloadLength = 6;

    PacketEncoder::encodePacket(packet, bits, MAX_PACKET_BITS, bitCount);
    if(transmitter.sendBits(bits, bitCount)){

    Serial.println("Packet queued");

    } else {

        Serial.println("TX Queue full or invalid packet!");
    }
    memcpy(packet.payload, "hello", 5);
    packet.payloadLength = 5;

    PacketEncoder::encodePacket(packet, bits, MAX_PACKET_BITS, bitCount);
    if(transmitter.sendBits(bits, bitCount)){

    Serial.println("Packet queued");

    } else {

        Serial.println("TX Queue full or invalid packet!");
    }


    // transmitter.sendBits(PREAMBLE, PREAMBLE_LENGTH);
    // transmitter.sendBits(SYNC, SYNC_LENGTH);
}

void loop() {
  // transmitter.sendBits(PREAMBLE, PREAMBLE_LENGTH);
  // transmitter.sendBits(SYNC, SYNC_LENGTH);


}
