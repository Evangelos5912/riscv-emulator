#pragma once
#include <cstdint>
#include "../bus/bus.hpp"


class Cpu{
public:
    explicit Cpu(Bus& bus);
    Bus& bus;
    bool pipelineFlushed = false;
    uint32_t r[32]{};
    uint32_t pc{};
    uint32_t nextPc{};
    void reset();

    void flushPipeline();

    void step();

    uint32_t getPc() const;
    void setPc(uint32_t value);
    uint32_t getRegister(int index) const;
    void setRegister(int index, uint32_t value);

    void executeInstruction(uint32_t instruction);
    void executeRType(uint32_t instruction);
    void executeIType(uint32_t instruction);
    void executeSType(uint32_t instruction);
    void executeBType(uint32_t instruction);
    void executeUType(uint32_t instruction);
    void executeJType(uint32_t instruction);
};