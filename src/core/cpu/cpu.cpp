#include "cpu.hpp"


Cpu::Cpu(Bus& bus) : bus(bus) {
    reset();
}

void Cpu::reset(){
    for(int i{}; i < 32; i++){
        r[i] = 0;
    }

    pc = 0;

    flushPipeline();
}

void Cpu::flushPipeline(){
    pc &= ~0b0011u;
    pipelineFlushed = true;
}

void Cpu::executeInstruction(uint32_t instruction){
    uint32_t type = instruction & 0b0111'1111u;

    switch (type)
    {
    case 0b0011'0011u:
        executeRType(instruction);
        break;
    case 0b0001'0011u:
    case 0b0000'0011u:
    case 0b0110'0111u:
        executeIType(instruction);
        break;
    case 0b0010'0011u:
        executeSType(instruction);
        break;
    case 0b0110'0011u:
        executeBType(instruction);
        break;
    case 0b0011'0111u:
    case 0b0001'0111u:
        executeUType(instruction);
        break;
    case 0b0110'1111u:
        executeJType(instruction);
        break;
    }
}

void Cpu::executeRType(uint32_t instruction){
    uint32_t rd = (instruction>>7) & 0b0001'1111u;
    uint32_t r1 = (instruction>>15) & 0b0001'1111u;
    uint32_t r2 = (instruction>>20) & 0b0001'1111u;
    uint32_t funct3 = (instruction>>12) & 0b0111u;
    uint32_t funct7 = (instruction>>25) & 0b0111'1111u;
    
    switch (funct3)
    {
    case 0b0000u:
        if(funct7==0b0000'0000u){
            //ADD
            r[rd] = (r[r1] + r[r2])&0xFFFFFFFFu;
        }
        else if (funct7==0b0010'0000u){
            //SUB
            r[rd] = static_cast<uint32_t>(r[r1] - r[r2]);
        }
        else if (funct7==0b0000'0001u){
            //MUL
            r[rd] = (r[r1] * r[r2])&0xFFFFFFFFu;
        }
        break;
    case 0b0001u:
        if (funct7==0b0000'0000u){
            //SLL
            uint32_t temp = r[r1];
            for(unsigned int i{}; i<(r[r2]&0x1Fu); i++ ){
                temp *= 2;
            }
            r[rd] = temp;
        }
        else if (funct7==0b0000'0001){
           //MULH
           r[rd] = static_cast<uint32_t>(static_cast<int64_t>(static_cast<int32_t>(r[r1])) * static_cast<int64_t>(static_cast<int32_t>(r[r2])) >> 32);
        }
        
        break;
    case 0b0010u:
        if (funct7==0b0000'0000u){
            //SLT
            r[rd] = (static_cast<int32_t>(r[r1]) < static_cast<int32_t>(r[r2]))? 1 : 0;
        }
        else if (funct7==0b0000'0001){
            //MULHSU
            r[rd] = static_cast<uint32_t>(static_cast<int64_t>(static_cast<int32_t>(r[r1])) * static_cast<int64_t>(r[r2]) >> 32);
        }
        break;
    case 0b0011u:
        if (funct7==0b0000'0000u){
            //SLTU
            r[rd]=(r[r1] < r[r2])? 1 : 0;
        }
        else if (funct7==0b0000'0001){
            //MULHU
           r[rd] = static_cast<uint32_t>(static_cast<uint64_t>(r[r1]) * static_cast<uint64_t>(r[r2]) >> 32);
        }
        break;
    case 0b0100u:
        if (funct7==0b0000'0000u){
            //XOR
            r[rd] = r[r1]^r[r2];
        }
        else if (funct7==0b0000'0001){
            //DIV
            if(r[r2] == 0){
                r[rd] = 0xFFFFFFFF; 
            }
            else if (r[r1] == 0x80000000u && r[r2] == 0xFFFFFFFFu){
                r[rd] = 0x80000000u;
            }
            else{
                r[rd] = (static_cast<int32_t>(r[r1]) / static_cast<int32_t>(r[r2]));
            }
        }
        break;
    case 0b0101u:
        if(funct7==0b0000'0000u){
            //SRL
            uint32_t temp = r[r1];
            for(unsigned int i{}; i<(r[r2]&0x1Fu); i++ ){
                temp /= 2;
            }
            r[rd] = temp;
        }
        else if(funct7==0b0000'0001u){
            //DIVU
            if(r[r2] != 0){
                r[rd] = r[r1] / r[r2];
            }
            else{
                r[rd] = 0xFFFFFFFF; 
            }
            
        }
        else if (funct7==0b0010'0000u){
            //SRA
            uint32_t temp = r[r1];
            for(unsigned int i{}; i<(r[r2]&0x1Fu); i++ ){
                temp /= 2;
                if(r[r1]>>31 == 1){
                    temp |= (1u << 31);
                }
            }
            r[rd] = temp;
        }
        break;
    case 0b0110u:
        if (funct7==0b0000'0000u){
            //OR
            r[rd]=r[r1] | r[r2];
        }
        else if (funct7==0b0000'0001){
           //REM
           if(r[r2] == 0){
                r[rd] = r[r1];
            }
            else if (r[r1] == 0x80000000u && r[r2] == 0xFFFFFFFFu){
                r[rd] = 0;
            }
            else{
                r[rd] = (static_cast<int32_t>(r[r1]) % static_cast<int32_t>(r[r2]));
            }
           
        }
        break;
    case 0b0111u:
        if (funct7==0b0000'0000u){
            //AND
            r[rd]=r[r1] & r[r2];
        }
        else if (funct7==0b0000'0001){
            //REMU
           if(r[r2] != 0){
                r[rd] = r[r1] % r[r2];
            }
            else{
                r[rd] = r[r1];
            }
        }
        break;
    }
    r[0] = 0;
    
}

void Cpu::executeIType(uint32_t instruction){
    uint32_t opcode = instruction & 0b0111'1111u;
    uint32_t rd = (instruction>>7) & 0b0001'1111u;
    uint32_t funct3 = (instruction>>12) & 0b0111u;
    uint32_t r1 = (instruction>>15) & 0b0001'1111u;
    uint32_t imm = (instruction>>20) & 0b1111'1111'1111u;
    uint32_t simm = ((((imm>>11)&0b01u)==1u) ? imm | 0xFFFFF000 : imm);
    if(opcode == 0x13u){
        switch (funct3)
        {
        case 0x0:
            //ADDI or MOV if imm = 0
            r[rd] = r[r1] + simm;
            break;
        case 0x1:
            //SLLI 
            if(((imm >> 5)&0x7Fu) == 0x00){
                r[rd] = r[r1] << (imm & 0x1Fu);
            }
            break;
        case 0x2:
            //SLTI
            r[rd] = (static_cast<int32_t>(r[r1]) < static_cast<int32_t>(simm)) ? 1 : 0;
            break;
        case 0x3:
            //SLTIU
            r[rd] = (r[r1] < simm) ? 1 : 0;
            break;
        case 0x4:
            //XORI
            r[rd] = r[r1] ^ simm;
            break;
        case 0x5:
            //SRLI
            if(((imm >> 5)&0x7Fu) == 0x00){
                r[rd] = r[r1] >> (imm & 0x1Fu);
            }
            else if (((imm >>5)&0x7Fu) == 0x20){
            //SRAI
                if(((r[r1]>>31)&0b1u)==1){
                    uint32_t temp = r[r1];
                    uint32_t shamt = imm & 0x1Fu;
                    for(int i{}; i<shamt; i++){ 
                        temp = (temp>>1u)|1u<<(31);
                    }
                    r[rd] = temp;
                } 
                else{
                    r[rd] = r[r1] >> (imm & 0x1Fu);
                }
            }
            break;
            
        case 0x6:
            //ORI
            r[rd] = r[r1] | simm;
            break;
        case 0x7:
            //ANDI
            r[rd] = r[r1] & simm;
            break;
        }
    }
    else if(opcode == 0x03u){
        uint32_t addr = r[r1] + ((((imm>>11)&0b01u)==1u) ? imm | 0xFFFFF000 : imm);
        switch (funct3)
        {
        case 0x0:{
            //LB
            uint32_t value = static_cast<uint32_t>(bus.read8(addr));
            r[rd] = (((value >> 7) & 1u) == 1u) ? value|0xFFFFFF00 : value;
            break;
        }
        case 0x1:{
            //LH
            uint32_t value = static_cast<uint32_t>(bus.read16(addr));
            r[rd] = (((value >> 15) & 1u) == 1u) ? value|0xFFFF0000 : value;
            break;
        }
        case 0x2:
            //LW
            r[rd] = bus.read32(addr);
            break;
        case 0x4:
            //LBU
            r[rd] = static_cast<uint32_t>(bus.read8(addr));
            break;
        case 0x5:
            //LHU
            r[rd] = static_cast<uint32_t>(bus.read16(addr));
            break;
        }
    }
    else if(opcode == 0x67u){
        if(funct3==0x0){
            //JALR
            uint32_t target = r[r1] + simm & ~1;
            r[rd] = nextPc;
            nextPc = target;
        }
    }
    r[0] = 0;
}

void Cpu::executeSType(uint32_t instruction){
    uint32_t imm1 = (instruction>>7) & 0b0001'1111u;
    uint32_t r1 = (instruction>>15) & 0b0001'1111u;
    uint32_t r2 = (instruction>>20) & 0b0001'1111u;
    uint32_t funct3 = (instruction>>12) & 0b0111u;
    uint32_t imm2 = (instruction>>25) & 0b0111'1111u;
    uint32_t simm = (((imm2 >> 6)&1u)==1u)?(imm1 | (imm2<<5)) | 0xFFFFF000 : (imm1 | (imm2<<5));
    uint32_t addr = r[r1] + simm;
    switch (funct3)
    {
    case 0x0:
        //SB
        bus.write8(addr, static_cast<uint8_t>(r[r2]&0xFF));
        break;
    case 0x1:
        //SH
        bus.write16(addr, static_cast<uint16_t>(r[r2]&0xFFFF));
        break;
    case 0x2:
        //SW
        bus.write32(addr, static_cast<uint32_t>(r[r2]&0xFFFFFFFF));
        break;
    }   
}

void Cpu::executeBType(uint32_t instruction){
    uint32_t imm1 = (instruction>>7) & 0b1u;
    uint32_t imm2 = (instruction>>8) & 0b1111u;
    uint32_t funct3 = (instruction>>12) & 0b0111u;
    uint32_t r1 = (instruction>>15) & 0b0001'1111u;
    uint32_t r2 = (instruction>>20) & 0b0001'1111u;
    uint32_t imm3 = (instruction>>25) & 0b0011'1111u;
    uint32_t imm4 = (instruction>>31) &0b1u;
    uint32_t imm = (imm4 << 12) | (imm1<<11) | (imm3 << 5) | (imm2<<1);
    uint32_t simm = (((imm>>12)&1u)==1u) ? (imm | 0xFFFFF000u) : imm; 
    
    switch (funct3)
    {
    case 0x0:
        //BEQ
        if (r[r1] == r[r2]) nextPc = pc + simm;
        break;
    case 0x1:
        //BNE
        if (r[r1] != r[r2]) nextPc = pc + simm;
        break;
    case 0x4:
        //BLT
        if (static_cast<int32_t>(r[r1]) < static_cast<int32_t>(r[r2])) nextPc = pc + simm;
        break;
    case 0x5:
        //BGE
        if (static_cast<int32_t>(r[r1]) >= static_cast<int32_t>(r[r2])) nextPc = pc + simm;
        break;
    case 0x6:
        //BLTU
        if (r[r1] < r[r2]) nextPc = pc + simm;
        break;
    case 0x7:
        //BGEU
        if (r[r1] >= r[r2]) nextPc = pc + simm;
        break;
    }
}

void Cpu::executeUType(uint32_t instruction){
    uint32_t opcode = instruction & 0b0111'1111u;
    uint32_t rd = (instruction>>7) & 0b0001'1111u;
    uint32_t imm = instruction & 0xFFFFF000u;

    if(opcode == 0x37u){
        //LUI
        r[rd] = imm;
    }
    else if (opcode == 0x17u){
        //AUIPC
        r[rd] = pc + imm;
    }
    r[0] = 0;
}

void Cpu::executeJType(uint32_t instruction){
    uint32_t opcode = instruction & 0b0111'1111u;
    uint32_t rd = (instruction>>7) & 0b0001'1111u;
    uint32_t imm1 = (instruction>>12) & 0b1111'1111u;
    uint32_t imm2 = (instruction>>20) & 0b1u;
    uint32_t imm3 = (instruction>>21) & 0b0011'1111'1111u;
    uint32_t imm4 = (instruction>>31) & 0b1u;
    uint32_t imm = (imm4 << 20) | (imm1 << 12) | (imm2<<11) | (imm3<<1);
    uint32_t simm = (((imm>>20)&1)==1u)? imm | 0xFFE00000 : imm;
    //JAL
    r[rd] = nextPc;
    nextPc = pc + simm;
    r[0] = 0;
}

void Cpu::step(){
    uint32_t instruction = bus.read32(pc);
    nextPc = pc + 4;
    executeInstruction(instruction);
    pc = nextPc;
}


uint32_t Cpu::getPc() const{
    return pc;
}

void Cpu::setPc(uint32_t value){
    pc = value;
}

uint32_t Cpu::getRegister(int index) const{
    if(index < 0 || index >= 32){
        return 0;
    }
    return r[index];
}

void Cpu::setRegister(int index, uint32_t value){
    if(index > 0 && index < 32){
        r[index] = value;
    }
}