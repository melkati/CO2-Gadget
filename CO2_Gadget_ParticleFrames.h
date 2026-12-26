// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_ParticleFrames_h
#define CO2_Gadget_ParticleFrames_h

#include <stdint.h>
#include <string.h>

// Particle sensors that send their readings by themselves on a serial port at 9600 8N1
enum ParticleSensorUART : uint8_t { PARTICLES_UART_NONE, PARTICLES_UART_PLANTOWER, PARTICLES_UART_SDS011, PARTICLES_UART_IKEA };

struct ParticleFrame {
    ParticleSensorUART sensor = PARTICLES_UART_NONE;
    uint16_t pm1 = 0;   // Only Plantower
    uint16_t pm25 = 0;  // All
    uint16_t pm10 = 0;  // Plantower and SDS011
};

// Finds the frames in the bytes received, whatever the sensor and wherever the reception started.
// Only frames with a right checksum are given.
class ParticleFrameReader {
   public:
    // Returns true when this byte completes a valid frame
    bool push(uint8_t value, ParticleFrame &frame) {
        buffer[length++] = value;
        while (length > 0) {
            const int size = frameSize();
            if (size > length) return false;  // Not complete yet
            if ((size > 0) && parse(frame)) {
                length = 0;
                return true;
            }
            // Not a frame: look for another one from the next byte
            memmove(buffer, buffer + 1, --length);
        }
        return false;
    }

   private:
    static const uint8_t MAX_FRAME = 32;
    uint8_t buffer[MAX_FRAME];
    uint8_t length = 0;

    uint16_t wordAt(uint8_t pos) const { return (buffer[pos] << 8) | buffer[pos + 1]; }

    uint16_t sum(uint8_t from, uint8_t to) const {
        uint16_t total = 0;
        while (from < to) total += buffer[from++];
        return total;
    }

    // Bytes needed to know more, or 0 if the buffer does not start with a known frame
    int frameSize() const {
        switch (buffer[0]) {
            case 0x42:  // Plantower: 32 bytes, 24 in the PMS3003
                if (length < 4) return ((length > 1) && (buffer[1] != 0x4D)) ? 0 : 4;
                if (buffer[1] != 0x4D) return 0;
                return ((wordAt(2) == 28) || (wordAt(2) == 20)) ? wordAt(2) + 4 : 0;
            case 0xAA:  // Nova SDS011
                return ((length > 1) && (buffer[1] != 0xC0)) ? 0 : 10;
            case 0x16:  // Cubic PM1006, in the IKEA Vindriktning
                if ((length > 1) && (buffer[1] != 0x11)) return 0;
                return ((length > 2) && (buffer[2] != 0x0B)) ? 0 : 20;
            default:
                return 0;
        }
    }

    bool parse(ParticleFrame &frame) const {
        ParticleFrame read;
        if (buffer[0] == 0x42) {
            const uint8_t size = wordAt(2) + 4;
            if (sum(0, size - 2) != wordAt(size - 2)) return false;
            read.sensor = PARTICLES_UART_PLANTOWER;
            read.pm1 = wordAt(10);  // Values for atmospheric environment
            read.pm25 = wordAt(12);
            read.pm10 = wordAt(14);
        } else if (buffer[0] == 0xAA) {
            if ((buffer[9] != 0xAB) || ((sum(2, 8) & 0xFF) != buffer[8])) return false;
            read.sensor = PARTICLES_UART_SDS011;
            read.pm25 = ((buffer[2] | (buffer[3] << 8)) + 5) / 10;  // Sent in tenths of µg/m³
            read.pm10 = ((buffer[4] | (buffer[5] << 8)) + 5) / 10;
        } else {
            if ((sum(0, 20) & 0xFF) != 0) return false;
            read.sensor = PARTICLES_UART_IKEA;
            read.pm25 = wordAt(5);
        }
        frame = read;
        return true;
    }
};

#endif  // CO2_Gadget_ParticleFrames_h
