#pragma once
#include "Protocol.hpp"

class PacketDecoder {
    public:
        static int findPacketHeader(const uint8_t *bits, size_t bitCount);
        static uint32_t bitsToInt(const uint8_t *bits, size_t start, size_t count);
        static uint8_t calculateChecksum(const uint8_t *bits, size_t start, size_t length);

        static bool decodePacket(const uint8_t * bits, size_t bitCount, Packet & packet);

};
