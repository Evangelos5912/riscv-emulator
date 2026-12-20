#pragma once
#include <cstdint>
#include <array>

class Bus{
    public:
        Bus();

        //read and write methods for 8 bits or  byte
        uint8_t read8(uint32_t addr) const;
        void write8(uint32_t addr, uint8_t value);
        //read and write methods for 16 bits or 2 bytes
        uint16_t read16(uint32_t addr) const;
        void write16(uint32_t addr, uint16_t value);
        //read and write methods for 32 bits or 4 bytes
        uint32_t read32(uint32_t addr) const;
        void write32(uint32_t addr, uint32_t value);

    private:
        std::array<uint8_t, 64 * 1024> memory{}; // 64KB of memory
};