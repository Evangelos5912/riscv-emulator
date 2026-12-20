#include "Assembler.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

Assembler::Assembler(const std::string& filename){
    firstPass(filename);
    secondPass();
}

const std::vector<uint32_t>& Assembler::getMachineCode() const{
    return machineCode;
}

void Assembler::firstPass(const std::string& filename){
    std::ifstream file(filename);
    if(!file.is_open()){
        throw std::runtime_error("Could not open file: " + filename);
    }

    std::string line;
    uint32_t currentAddress = 0;

    while(std::getline(file, line)){
        std::string clean = stripCommentAndTrim(line);
        if(clean.empty()){
            continue;
        }

        if(clean.back() == ':'){
            std::string label = clean.substr(0, clean.size() - 1);
            labels[label] = currentAddress;
            continue;
        }

        cleanLines.push_back(clean);
        currentAddress += 4;
    }
}

void Assembler::secondPass(){
    uint32_t currentPc = 0;
    for(const std::string& line : cleanLines){
        machineCode.push_back(assembleLine(line, currentPc));
        currentPc += 4;
    }
}

std::string Assembler::stripCommentAndTrim(const std::string& line) const{
    size_t commentPos = line.find('#');
    std::string result = (commentPos == std::string::npos) ? line : line.substr(0, commentPos);

    size_t start = result.find_first_not_of(" \t\r\n");
    if(start == std::string::npos){
        return "";
    }
    size_t end = result.find_last_not_of(" \t\r\n");
    return result.substr(start, end - start + 1);
}

std::vector<std::string> Assembler::tokenize(const std::string& line) const{
    std::string normalized = line;
    for(char& c : normalized){
        if(c == ',' || c == '(' || c == ')'){
            c = ' ';
        }
    }

    std::vector<std::string> tokens;
    std::stringstream ss(normalized);
    std::string token;
    while(ss >> token){
        tokens.push_back(token);
    }
    return tokens;
}

uint32_t Assembler::parseRegister(const std::string& token) const{
    if(token.size() < 2 || (token[0] != 'x' && token[0] != 'X')){
        throw std::runtime_error("Invalid register: " + token);
    }
    uint32_t reg = static_cast<uint32_t>(std::stoul(token.substr(1)));
    if(reg > 31){
        throw std::runtime_error("Register out of range: " + token);
    }
    return reg;
}

int32_t Assembler::parseImmediate(const std::string& token, uint32_t currentPc) const{
    auto it = labels.find(token);
    if(it != labels.end()){
        return static_cast<int32_t>(it->second) - static_cast<int32_t>(currentPc);
    }
    return static_cast<int32_t>(std::stol(token, nullptr, 0));
}

uint32_t Assembler::encodeR(uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1, uint32_t rs2, uint32_t funct7) const{
    return ((funct7 & 0x7Fu) << 25) | ((rs2 & 0x1Fu) << 20) | ((rs1 & 0x1Fu) << 15) | ((funct3 & 0x7u) << 12) | ((rd & 0x1Fu) << 7) | (opcode & 0x7Fu);
}

uint32_t Assembler::encodeI(uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1, int32_t imm) const{
    return ((static_cast<uint32_t>(imm) & 0xFFFu) << 20) | ((rs1 & 0x1Fu) << 15) | ((funct3 & 0x7u) << 12) | ((rd & 0x1Fu) << 7) | (opcode & 0x7Fu);
}

uint32_t Assembler::encodeS(uint32_t opcode, uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm) const{
    uint32_t uimm = static_cast<uint32_t>(imm);
    return (((uimm >> 5) & 0x7Fu) << 25) | ((rs2 & 0x1Fu) << 20) | ((rs1 & 0x1Fu) << 15) | ((funct3 & 0x7u) << 12) | ((uimm & 0x1Fu) << 7) | (opcode & 0x7Fu);
}

uint32_t Assembler::encodeB(uint32_t opcode, uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm) const{
    uint32_t uimm = static_cast<uint32_t>(imm);
    return (((uimm >> 12) & 0x1u) << 31) | (((uimm >> 5) & 0x3Fu) << 25) | ((rs2 & 0x1Fu) << 20) | ((rs1 & 0x1Fu) << 15) | ((funct3 & 0x7u) << 12) | (((uimm >> 1) & 0xFu) << 8) | (((uimm >> 11) & 0x1u) << 7) | (opcode & 0x7Fu);
}

uint32_t Assembler::encodeU(uint32_t opcode, uint32_t rd, int32_t imm) const{
    return (static_cast<uint32_t>(imm) & 0xFFFFF000u) | ((rd & 0x1Fu) << 7) | (opcode & 0x7Fu);
}

uint32_t Assembler::encodeJ(uint32_t opcode, uint32_t rd, int32_t imm) const{
    uint32_t uimm = static_cast<uint32_t>(imm);
    return (((uimm >> 20) & 0x1u) << 31) | (((uimm >> 1) & 0x3FFu) << 21) | (((uimm >> 11) & 0x1u) << 20) | (((uimm >> 12) & 0xFFu) << 12) | ((rd & 0x1Fu) << 7) | (opcode & 0x7Fu);
}

uint32_t Assembler::assembleLine(const std::string& line, uint32_t currentPc){
    std::vector<std::string> t = tokenize(line);
    std::string op = t[0];
    std::transform(op.begin(), op.end(), op.begin(), [](unsigned char c){ return std::toupper(c); });

    if(op == "ADD"){
        return encodeR(0x33u, parseRegister(t[1]), 0x0u, parseRegister(t[2]), parseRegister(t[3]), 0x00u);
    }
    else if(op == "SUB"){
        return encodeR(0x33u, parseRegister(t[1]), 0x0u, parseRegister(t[2]), parseRegister(t[3]), 0x20u);
    }
    else if(op == "MUL"){
        return encodeR(0x33u, parseRegister(t[1]), 0x0u, parseRegister(t[2]), parseRegister(t[3]), 0x01u);
    }
    else if(op == "SLL"){
        return encodeR(0x33u, parseRegister(t[1]), 0x1u, parseRegister(t[2]), parseRegister(t[3]), 0x00u);
    }
    else if(op == "MULH"){
        return encodeR(0x33u, parseRegister(t[1]), 0x1u, parseRegister(t[2]), parseRegister(t[3]), 0x01u);
    }
    else if(op == "SLT"){
        return encodeR(0x33u, parseRegister(t[1]), 0x2u, parseRegister(t[2]), parseRegister(t[3]), 0x00u);
    }
    else if(op == "MULHSU"){
        return encodeR(0x33u, parseRegister(t[1]), 0x2u, parseRegister(t[2]), parseRegister(t[3]), 0x01u);
    }
    else if(op == "SLTU"){
        return encodeR(0x33u, parseRegister(t[1]), 0x3u, parseRegister(t[2]), parseRegister(t[3]), 0x00u);
    }
    else if(op == "MULHU"){
        return encodeR(0x33u, parseRegister(t[1]), 0x3u, parseRegister(t[2]), parseRegister(t[3]), 0x01u);
    }
    else if(op == "XOR"){
        return encodeR(0x33u, parseRegister(t[1]), 0x4u, parseRegister(t[2]), parseRegister(t[3]), 0x00u);
    }
    else if(op == "DIV"){
        return encodeR(0x33u, parseRegister(t[1]), 0x4u, parseRegister(t[2]), parseRegister(t[3]), 0x01u);
    }
    else if(op == "SRL"){
        return encodeR(0x33u, parseRegister(t[1]), 0x5u, parseRegister(t[2]), parseRegister(t[3]), 0x00u);
    }
    else if(op == "DIVU"){
        return encodeR(0x33u, parseRegister(t[1]), 0x5u, parseRegister(t[2]), parseRegister(t[3]), 0x01u);
    }
    else if(op == "SRA"){
        return encodeR(0x33u, parseRegister(t[1]), 0x5u, parseRegister(t[2]), parseRegister(t[3]), 0x20u);
    }
    else if(op == "OR"){
        return encodeR(0x33u, parseRegister(t[1]), 0x6u, parseRegister(t[2]), parseRegister(t[3]), 0x00u);
    }
    else if(op == "REM"){
        return encodeR(0x33u, parseRegister(t[1]), 0x6u, parseRegister(t[2]), parseRegister(t[3]), 0x01u);
    }
    else if(op == "AND"){
        return encodeR(0x33u, parseRegister(t[1]), 0x7u, parseRegister(t[2]), parseRegister(t[3]), 0x00u);
    }
    else if(op == "REMU"){
        return encodeR(0x33u, parseRegister(t[1]), 0x7u, parseRegister(t[2]), parseRegister(t[3]), 0x01u);
    }
    else if(op == "ADDI"){
        return encodeI(0x13u, parseRegister(t[1]), 0x0u, parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "SLLI"){
        int32_t shamt = parseImmediate(t[3], currentPc) & 0x1F;
        return encodeI(0x13u, parseRegister(t[1]), 0x1u, parseRegister(t[2]), shamt);
    }
    else if(op == "SLTI"){
        return encodeI(0x13u, parseRegister(t[1]), 0x2u, parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "SLTIU"){
        return encodeI(0x13u, parseRegister(t[1]), 0x3u, parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "XORI"){
        return encodeI(0x13u, parseRegister(t[1]), 0x4u, parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "SRLI"){
        int32_t shamt = parseImmediate(t[3], currentPc) & 0x1F;
        return encodeI(0x13u, parseRegister(t[1]), 0x5u, parseRegister(t[2]), shamt);
    }
    else if(op == "SRAI"){
        int32_t shamt = (0x20 << 5) | (parseImmediate(t[3], currentPc) & 0x1F);
        return encodeI(0x13u, parseRegister(t[1]), 0x5u, parseRegister(t[2]), shamt);
    }
    else if(op == "ORI"){
        return encodeI(0x13u, parseRegister(t[1]), 0x6u, parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "ANDI"){
        return encodeI(0x13u, parseRegister(t[1]), 0x7u, parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "LB"){
        return encodeI(0x03u, parseRegister(t[1]), 0x0u, parseRegister(t[3]), parseImmediate(t[2], currentPc));
    }
    else if(op == "LH"){
        return encodeI(0x03u, parseRegister(t[1]), 0x1u, parseRegister(t[3]), parseImmediate(t[2], currentPc));
    }
    else if(op == "LW"){
        return encodeI(0x03u, parseRegister(t[1]), 0x2u, parseRegister(t[3]), parseImmediate(t[2], currentPc));
    }
    else if(op == "LBU"){
        return encodeI(0x03u, parseRegister(t[1]), 0x4u, parseRegister(t[3]), parseImmediate(t[2], currentPc));
    }
    else if(op == "LHU"){
        return encodeI(0x03u, parseRegister(t[1]), 0x5u, parseRegister(t[3]), parseImmediate(t[2], currentPc));
    }
    else if(op == "JALR"){
        if(t[2][0] == 'x' || t[2][0] == 'X'){
            return encodeI(0x67u, parseRegister(t[1]), 0x0u, parseRegister(t[2]), parseImmediate(t[3], currentPc));
        }
        return encodeI(0x67u, parseRegister(t[1]), 0x0u, parseRegister(t[3]), parseImmediate(t[2], currentPc));
    }
    else if(op == "SB"){
        return encodeS(0x23u, 0x0u, parseRegister(t[3]), parseRegister(t[1]), parseImmediate(t[2], currentPc));
    }
    else if(op == "SH"){
        return encodeS(0x23u, 0x1u, parseRegister(t[3]), parseRegister(t[1]), parseImmediate(t[2], currentPc));
    }
    else if(op == "SW"){
        return encodeS(0x23u, 0x2u, parseRegister(t[3]), parseRegister(t[1]), parseImmediate(t[2], currentPc));
    }
    else if(op == "BEQ"){
        return encodeB(0x63u, 0x0u, parseRegister(t[1]), parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "BNE"){
        return encodeB(0x63u, 0x1u, parseRegister(t[1]), parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "BLT"){
        return encodeB(0x63u, 0x4u, parseRegister(t[1]), parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "BGE"){
        return encodeB(0x63u, 0x5u, parseRegister(t[1]), parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "BLTU"){
        return encodeB(0x63u, 0x6u, parseRegister(t[1]), parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "BGEU"){
        return encodeB(0x63u, 0x7u, parseRegister(t[1]), parseRegister(t[2]), parseImmediate(t[3], currentPc));
    }
    else if(op == "LUI"){
        return encodeU(0x37u, parseRegister(t[1]), parseImmediate(t[2], currentPc));
    }
    else if(op == "AUIPC"){
        return encodeU(0x17u, parseRegister(t[1]), parseImmediate(t[2], currentPc));
    }
    else if(op == "JAL"){
        return encodeJ(0x6Fu, parseRegister(t[1]), parseImmediate(t[2], currentPc));
    }

    throw std::runtime_error("Unknown instruction: " + op);
}