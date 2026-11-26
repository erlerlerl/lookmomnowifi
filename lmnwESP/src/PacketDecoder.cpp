#include "PacketDecoder.hpp"
#include "Arduino.h"

PacketDecoder::PacketDecoder() {
    reset();
}

void PacketDecoder::reset() {
    state = State::WAIT_PREAMBLE;

    preamblePosition = 0;
    syncPosition = 0;
    payloadPosition = 0;
    currentByte = 0;
    bitsInCurrentByte = 0;
    receivedChecksum = 0;
    currentPacket.payloadLength = 0;
}

bool PacketDecoder::pushBitIntoByte(uint8_t bit, uint8_t &completedByte) {

    currentByte = static_cast<uint8_t>((currentByte << 1) | (bit & 1U));
    bitsInCurrentByte++;

    if(bitsInCurrentByte < 8) {
            return false;
    }

    completedByte = currentByte;
    currentByte = 0;
    bitsInCurrentByte = 0;

    return true;

}

uint8_t PacketDecoder::calculateChecksum(const Packet &packet) {
    uint8_t checksum = packet.sourceID;

    for (size_t i = 0; i < packet.payloadLength; i++) {
        checksum ^= packet.payload[i];
    }

    return checksum;
}

bool PacketDecoder::feedBit(uint8_t bit, Packet &decodedPacket) {
    bit &= 1U;

    uint8_t completedByte = 0;

    switch (state) {
        case State::WAIT_PREAMBLE:
            if (bit == PREAMBLE[preamblePosition]) {
                preamblePosition++;

                if (preamblePosition >= PREAMBLE_LENGTH) {
                    Serial.println("PREAMBLE FOUND!");
                    state = State::WAIT_SYNC;
                    syncPosition = 0;
                }
            } else {
                // possible new start to preamble
                preamblePosition = (bit == PREAMBLE[0]) ? 1 : 0;
            }
            break;

        case State::WAIT_SYNC:
            if (bit == SYNC[syncPosition]) {
                syncPosition++;
                if (syncPosition >= SYNC_LENGTH) {

                    Serial.println("Sync Found");
                    state = State::READ_LENGTH;

                    currentByte = 0;
                    bitsInCurrentByte = 0;
                    currentPacket.payloadLength = 0;
                    payloadPosition = 0;
                }
            } else {
              // invalid sync: searching for new packet:
              //
                state = State::WAIT_PREAMBLE;
                preamblePosition = (bit==PREAMBLE[0]) ? 1 : 0;
                syncPosition = 0;
            }
            break;

        case State::READ_LENGTH:
            if (pushBitIntoByte(bit, completedByte)) {
                currentPacket.payloadLength = completedByte; //length is always one byte in protocol

                // edgecase: invalid length field

                if (currentPacket.payloadLength > MAX_PAYLOAD_LENGTH) {
                    Serial.println("Resetting because payloadLength seems to be longer than MAX_PAYLOAD_LENGTH");
                    reset();
                    break;
                }

                payloadPosition = 0;

                Serial.println("Proceeding to read Source ID");
                state = State::READ_SOURCE_ID;

            }
            break;

        case State::READ_SOURCE_ID:
          if (pushBitIntoByte(bit, completedByte)) {

              currentPacket.sourceID = completedByte;

              if (currentPacket.payloadLength == 0) {
                    Serial.println("Payload Length is 0. Proceeding with Checksum");
                  state = State::READ_CHECKSUM;
              } else {

                    Serial.println("Proceeding to read payload");
                  state = State::READ_PAYLOAD;
              }
          }
          break;

        case State::READ_PAYLOAD:
            if (pushBitIntoByte(bit, completedByte)) {
                currentPacket.payload[payloadPosition] = completedByte;
                payloadPosition++;

                if (payloadPosition >= currentPacket.payloadLength) {
                    Serial.println("Payload read. Proceeding to validate checksum.");
                    state = State::READ_CHECKSUM;
                }

            }
            break;

        case State::READ_CHECKSUM:
            if (pushBitIntoByte(bit, completedByte)) {
                receivedChecksum = completedByte;

                if (receivedChecksum == calculateChecksum(currentPacket)) {
                    decodedPacket = currentPacket;
                    Serial.println("CHECKSUM correct! Packet set!");

                    reset();
                    return true;
                }
                reset();
            }
            break;

    }

    return false;
}


