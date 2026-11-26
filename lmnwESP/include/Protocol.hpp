#pragma once

#include <stdint.h>
#include <stddef.h>


constexpr int SAMPLE_RATE = 48000;
constexpr int BITLENGTH = 50;

constexpr float FREQ_0 = 1800.f;
constexpr float FREQ_1 = 2200.f;

constexpr int PREAMBLE_LENGTH = 16;
const uint8_t PREAMBLE[PREAMBLE_LENGTH] = {
1,0,1,0,1,0,1,0,
1,0,1,0,1,0,1,0
};

constexpr int SYNC_LENGTH = 8;
const uint8_t SYNC[SYNC_LENGTH] = {1,1,0,1,0,0,1,0};

constexpr int MAX_PAYLOAD_LENGTH = 32;

constexpr size_t MAX_PACKET_BITS = PREAMBLE_LENGTH + SYNC_LENGTH +  8 + 8 + MAX_PAYLOAD_LENGTH * 8 + 8; // 3 times 8 bits comes from payload length (uint8), sourceID (uint8) and checksum (8 bits)

struct Packet {
    uint8_t sourceID;
    uint8_t payload[MAX_PAYLOAD_LENGTH];
    size_t payloadLength;
};
