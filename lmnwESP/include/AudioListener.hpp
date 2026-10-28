#pragma once

#include "PacketDecoder.hpp"
#include "Procotol.hpp"
#include "driver/i2s.h"
#include <stdint.h>

class AudioListener {
    public:
        explicit AudioListener(i2s_port_t port);

        void listen();

    private:
        i2s_port_t port;

        PacketDecoder decoder;



};
