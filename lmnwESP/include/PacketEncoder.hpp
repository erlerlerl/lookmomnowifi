#pragma once
#include "Protocol.hpp"

class PacketEncoder {
    public:
        static bool encodePacket(const Packet & packet, uint8_t* outputBits, size_t outputCapacity, size_t & bitCount);

    private:
        static bool appendBits(uint32_t value, size_t count, uint8_t *outputBits,
                             size_t capacity, size_t &pos);
        static bool appendByte(uint8_t value, uint8_t * outputBits, size_t capacity, size_t & pos);
        static uint8_t calculateChecksum(const Packet & packet);

};
