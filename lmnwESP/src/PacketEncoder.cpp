#include "PacketEncoder.hpp"

bool PacketEncoder::appendBits(uint32_t value, size_t count, uint8_t *outputBits,
                               size_t capacity, size_t &pos) {
    if (count > 32 || pos > capacity || count > capacity - pos) {
       return false;
  }

    for (size_t i = 0; i < count; i++) {
        outputBits[pos++] = (value >> (count - 1 - i)) & 1U;
  }
    return true;
}

bool PacketEncoder::appendByte(uint8_t value, uint8_t *outputBits,
                               size_t capacity, size_t &pos) {
    return appendBits(value, 8, outputBits, capacity, pos);
}

uint8_t PacketEncoder::calculateChecksum(const Packet &packet) {
    uint8_t checksum = packet.sourceID;

    for (size_t i = 0; i < packet.payloadLength; i++) {
        checksum ^= packet.payload[i];
    }
    return checksum;
}

bool PacketEncoder::encodePacket(const Packet &packet, uint8_t *outputBits,
                                 size_t outputCapacity, size_t &bitCount) {
    bitCount = 0;

    if (outputBits == nullptr || packet.payloadLength > MAX_PAYLOAD_LENGTH) {
        return false;
    }

    size_t pos = 0;

    // 1. PREAMBLE

    for (size_t i = 0; i < PREAMBLE_LENGTH; i++) {
        if (!appendBits(PREAMBLE[i], 1, outputBits, outputCapacity, pos)) {
            return false;
      }
    }

    // 2. SYNC

    for (size_t i = 0; i < SYNC_LENGTH; i++) {
        if (!appendBits(SYNC[i], 1, outputBits, outputCapacity, pos)) {
            return false;
      }
    }

    // 3. PAYLOAD LENGTH

    if (!appendByte(static_cast<uint8_t>(packet.payloadLength), outputBits,
                    outputCapacity, pos)) {
        return false;
    }

    // 4. SOURCE ID


    if (!appendByte(packet.sourceID, outputBits, outputCapacity, pos)) {

        return false;
    }

    // 5. PAYLOAD

    for (size_t i = 0; i < packet.payloadLength; i++) {
        if (!appendByte(packet.payload[i], outputBits, outputCapacity, pos)) {
            return false;
      }
    }

    // 6. CHECKSUM

    uint8_t checksum = calculateChecksum(packet);

    if (!appendByte(checksum, outputBits, outputCapacity, pos)) {
        return false;
    }

    bitCount = pos;
    return true;




}
