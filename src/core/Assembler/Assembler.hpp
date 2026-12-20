#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class Assembler {
public:
    explicit Assembler(const std::string& filename);

    const std::vector<uint32_t>& getMachineCode() const;
private:
    std::vector<uint32_t> machineCode;
    std::vector<std::string> cleanLines;
    std::unordered_map<std::string, uint32_t> labels;

    void firstPass(const std::string& filename);
    void secondPass();
    uint32_t assembleLine(const std::string& line, uint32_t currentPc);

    std::string stripCommentAndTrim(const std::string& line) const;
    std::vector<std::string> tokenize(const std::string& line) const;
    uint32_t parseRegister(const std::string& token) const;
    int32_t parseImmediate(const std::string& token, uint32_t currentPc) const;

    uint32_t encodeR(uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1, uint32_t rs2, uint32_t funct7) const;
    uint32_t encodeI(uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1, int32_t imm) const;
    uint32_t encodeS(uint32_t opcode, uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm) const;
    uint32_t encodeB(uint32_t opcode, uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm) const;
    uint32_t encodeU(uint32_t opcode, uint32_t rd, int32_t imm) const;
    uint32_t encodeJ(uint32_t opcode, uint32_t rd, int32_t imm) const;

};