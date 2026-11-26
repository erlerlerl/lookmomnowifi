#pragma once

#include "Protocol.hpp"
#include <stdint.h>

class PacketDecoder {

    public:
        PacketDecoder();

        // processes bit, returns true if full packet registered.
        bool feedBit(uint8_t bit, Packet & decodedPacket);

        // reset decoder for next packet
        void reset();


    private:
      enum class State {
        WAIT_PREAMBLE,
        WAIT_SYNC,
        READ_LENGTH,
        READ_SOURCE_ID,
        READ_PAYLOAD,
        READ_CHECKSUM
  };
        State state;

        size_t preamblePosition;
        size_t syncPosition;

        Packet currentPacket;
        size_t payloadPosition;

        uint8_t currentByte;
        uint8_t bitsInCurrentByte;
        uint8_t receivedChecksum;

        // adds bit to byte, returns true if one byte is full
        bool pushBitIntoByte(uint8_t bit, uint8_t& completedByte);
        uint8_t calculateChecksum(const Packet& packet);


};
