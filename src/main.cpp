#include <cstdint>
#include <iomanip>
#include <iostream>
#include <vector>
#include "core/Assembler/Assembler.hpp"
#include "core/bus/bus.hpp"
#include "core/cpu/cpu.hpp"

int main(){
    try{
        Assembler assembler("source");
        const std::vector<uint32_t>& code = assembler.getMachineCode();

        Bus bus;
        for(size_t i{}; i < code.size(); i++){
            bus.write32(static_cast<uint32_t>(i * 4), code[i]);
        }

        Cpu cpu(bus);
        uint32_t programSize = static_cast<uint32_t>(code.size() * 4);

        while(cpu.getPc() < programSize){
            cpu.step();
        }

        for(int i{}; i < 32; i++){
            uint32_t val = cpu.getRegister(i);
            std::cout << "x" << std::dec << std::setw(2) << std::setfill('0') << i
                      << ": 0x" << std::hex << std::setw(8) << std::setfill('0') << val
                      << " (" << std::dec << static_cast<int32_t>(val) << ")\n";
        }
    }
    catch(const std::exception& e){
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}