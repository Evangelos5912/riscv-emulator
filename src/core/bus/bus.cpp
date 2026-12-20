#include "bus.hpp"


Bus::Bus(){}

uint8_t Bus::read8(uint32_t addr) const{

    return memory[addr];
}

uint16_t Bus::read16(uint32_t addr) const{
    return static_cast<uint16_t>((read8(addr)&0b1111'1111u)|((read8(addr+0b1u)&0b1111'1111u)<<8));
}

uint32_t Bus::read32(uint32_t addr) const{
    return static_cast<uint32_t>((read16(addr)&0xFFFFu)|(read16(addr + 0b10)&0xFFFFu)<<16);
}

void Bus::write8(uint32_t addr, uint8_t value){
    memory[addr] = value;
}

void Bus::write16(uint32_t addr, uint16_t value){
    write8(addr,static_cast<uint8_t>(value&0xFFu));
    write8(addr+0b1u,static_cast<uint8_t>((value>>8)&0xFFu));
}

void Bus::write32(uint32_t addr, uint32_t value){
    write16(addr,static_cast<uint16_t>(value&0xFFFF));
    write16(addr+0b10u, static_cast<uint16_t>((value>>16)&0xFFFFu));
}