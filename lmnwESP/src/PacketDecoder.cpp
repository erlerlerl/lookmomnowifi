#include "PacketDecoder.hpp"


int PacketDecoder::findPacketHeader(const uint8_t *bits, size_t bitCount) {
    constexpr int HEADER_LENGTH = PREAMBLE_LENGTH + SYNC_LENGTH;

    if (bitCount < HEADER_LENGTH) {
        return -1;
    }

    for (size_t start = 0; start <= bitCount - HEADER_LENGTH; start++) {
        bool match = true;

        //check preamble
        for (size_t j = 0; j < PREAMBLE_LENGTH; j++) {
            if (bits[start + j] != PREAMBLE[j]) {
                match = false;
                break;
          }
        }

        if (!match) {
            continue;
        }

        for (size_t j = 0; j < SYNC_LENGTH; j++) {
            if (bits[start + PREAMBLE_LENGTH + j] != SYNC[j]) {
                match = false;
                break;
          }
        }

        if (match) {
            return start;
        }

    }

    return -1;
}

uint32_t PacketDecoder::bitsToInt(const uint8_t *bits, size_t start, size_t count) {
    uint32_t value = 0;

    for (size_t i = 0; i < count; i++) {
        value = (value << 1) | (bits[start+i] & 1U);
    }

    return value;
}


uint8_t PacketDecoder::calculateChecksum(const uint8_t *bits, size_t start, size_t length) {
    uint8_t checksum = 0;

    for (size_t offset = 0; offset < length; offset += 8) {
        size_t groupLength = length - offset;

        if (groupLength > 8) {
            groupLength = 8;
        }

        uint8_t value = static_cast<uint8_t>(bitsToInt(bits, start + offset, groupLength));

        if (groupLength < 8) {
            value <<= (8-groupLength);
        }

        checksum ^= value;
    }

    return checksum;
}

bool PacketDecoder::decodePacket(const uint8_t *bits, size_t bitCount,
                                 Packet &packet) {
    constexpr size_t HEADER_LENGTH = PREAMBLE_LENGTH + SYNC_LENGTH;

    constexpr size_t LENGTH_BITS = 8;
    constexpr size_t CHECKSUM_BITS = 8;

    if (bits == nullptr) {
        return false;
    }

    int headerStart = findPacketHeader(bits, bitCount);

    if (headerStart < 0) {
        return false;
    }

    size_t dataStart = static_cast<size_t>(headerStart) + HEADER_LENGTH;

    if (dataStart > bitCount ||
        bitCount - dataStart < LENGTH_BITS + CHECKSUM_BITS) {
        return false;
    }

    uint8_t payloadLength = static_cast<uint8_t>(bitsToInt(bits, dataStart, LENGTH_BITS));

    if (payloadLength > MAX_PAYLOAD_LENGTH) {
        return false;
    }

    size_t payloadStart = dataStart + LENGTH_BITS;
    size_t payloadBits = static_cast<size_t>(payloadLength)*8;

    if (payloadStart > bitCount || bitCount - payloadStart < payloadBits + CHECKSUM_BITS){
        return false;
    }

    Packet decoded{};

    decoded.payloadLength = payloadLength;
    for (size_t i = 0; i < payloadLength; i++) {
        decoded.payload[i] = static_cast<uint8_t>(bitsToInt(bits, payloadStart+ i*8, 8));
    }

    size_t checksumStart = payloadStart + payloadBits;

    uint8_t receivedChecksum = static_cast<uint8_t>(bitsToInt(bits, checksumStart, CHECKSUM_BITS));

    uint8_t expectedChecksum = calculateChecksum(bits, payloadStart, payloadBits);

    if (receivedChecksum != expectedChecksum) {
        return false;
    }

    packet = decoded;

    return true;

}
