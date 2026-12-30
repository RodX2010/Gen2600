#include "CPU.h"
#include <iostream>
#include "../Atari2600/Atari2600.h"

void CPU::ConnectBus(Bus* pBus)
{
    m_pBus = pBus;
}

void CPU::SetStatusRegister(StatusFlag Register, UINT8 Bit)
{ 
    if (Bit)
        m_Status |= Register;
    else
        m_Status &= ~Register;
}

UINT8 CPU::GetStatusRegister(StatusFlag Register)
{
    return (m_Status & Register) != 0;
}

UINT8 CPU::CpuRead(UINT16 Address)
{
    if (!m_pBus)
        return 0;

    return m_pBus->CPURead(Address);
}

void CPU::CpuWrite(UINT16 Address, BYTE Data)
{
    if (!m_pBus)
        return;

    return m_pBus->CPUWrite(Address, Data);
}

void CPU::SetMemory(BYTE* pMemory)
{
	m_pMemory = pMemory;
}

void CPU::Clock()
{
    if (m_Cycles == 0)
    {
        m_Opcode = CpuRead(m_PC++);
        m_pCurrentInstruction = &m_Instructions[m_Opcode];
        if (!m_pCurrentInstruction->Operate || !m_pCurrentInstruction->AddressMode)
        {
            std::cerr << "Invalid opcode: 0x" << std::hex << (UINT)m_Opcode << '\n';
            return;
        }

        m_Cycles = m_pCurrentInstruction->Cycles;
        UINT8 AdditionalCycle1 = (this->*m_pCurrentInstruction->AddressMode)();
        UINT8 AdditionalCycle2 = (this->*m_pCurrentInstruction->Operate)();
        m_Cycles += AdditionalCycle1 & AdditionalCycle2;
    }

    --m_Cycles;
    ++m_ClockCount;
}

void CPU::Reset()
{
    m_A = 0;
    m_X = 0;
    m_Y = 0;

    m_SP = 0xFD;
    m_Status = U | I;

    // Reset vector
    UINT16 Low = CpuRead(0xFFFC);
    UINT16 High = CpuRead(0xFFFD);

    m_PC = (High << 8) | Low;

    m_pCurrentInstruction = nullptr;

    m_Cycles = 8;
    m_ClockCount = 0;

    m_Opcode = 0;
    m_AddressAbsolute = 0;
    m_AddressRelative = 0;
    m_Fetched = 0;
}

void CPU::RegisterInstructions()
{
    auto SetInstruction = [this]( UINT8 Opcode, const char* Name, UINT8 (CPU::*Operate)(), UINT8 (CPU::*AddressMode)(), UINT8 Cycles)
    {
        m_Instructions[Opcode] =
        {
            Name,
            Operate,
            AddressMode,
            Cycles
        };
    };

    SetInstruction(0xA9, "LDA", &CPU::LDA, &CPU::IMM, 2);
    SetInstruction(0xA5, "LDA", &CPU::LDA, &CPU::ZP0, 3);
    SetInstruction(0xB5, "LDA", &CPU::LDA, &CPU::ZPX, 4);
    SetInstruction(0xAD, "LDA", &CPU::LDA, &CPU::ABS, 4);
    SetInstruction(0xBD, "LDA", &CPU::LDA, &CPU::ABX, 4);
    SetInstruction(0xB9, "LDA", &CPU::LDA, &CPU::ABY, 4);
    SetInstruction(0xA1, "LDA", &CPU::LDA, &CPU::IZX, 6);
    SetInstruction(0xB1, "LDA", &CPU::LDA, &CPU::IZY, 5);
    SetInstruction(0xA2, "LDX", &CPU::LDX, &CPU::IMM, 2);
    SetInstruction(0xA6, "LDX", &CPU::LDX, &CPU::ZP0, 3);
    SetInstruction(0xB6, "LDX", &CPU::LDX, &CPU::ZPY, 4);
    SetInstruction(0xAE, "LDX", &CPU::LDX, &CPU::ABS, 4);
    SetInstruction(0xBE, "LDX", &CPU::LDX, &CPU::ABY, 4);
    SetInstruction(0xA0, "LDY", &CPU::LDY, &CPU::IMM, 2);
    SetInstruction(0xA4, "LDY", &CPU::LDY, &CPU::ZP0, 3);
    SetInstruction(0xB4, "LDY", &CPU::LDY, &CPU::ZPX, 4);
    SetInstruction(0xAC, "LDY", &CPU::LDY, &CPU::ABS, 4);
    SetInstruction(0xBC, "LDY", &CPU::LDY, &CPU::ABX, 4);
    SetInstruction(0x85, "STA", &CPU::STA, &CPU::ZP0, 3);
    SetInstruction(0x95, "STA", &CPU::STA, &CPU::ZPX, 4);
    SetInstruction(0x8D, "STA", &CPU::STA, &CPU::ABS, 4);
    SetInstruction(0x9D, "STA", &CPU::STA, &CPU::ABX, 5);
    SetInstruction(0x99, "STA", &CPU::STA, &CPU::ABY, 5);
    SetInstruction(0x81, "STA", &CPU::STA, &CPU::IZX, 6);
    SetInstruction(0x91, "STA", &CPU::STA, &CPU::IZY, 6);
    SetInstruction(0x86, "STX", &CPU::STX, &CPU::ZP0, 3);
    SetInstruction(0x96, "STX", &CPU::STX, &CPU::ZPY, 4);
    SetInstruction(0x8E, "STX", &CPU::STX, &CPU::ABS, 4);
    SetInstruction(0x84, "STY", &CPU::STY, &CPU::ZP0, 3);
    SetInstruction(0x94, "STY", &CPU::STY, &CPU::ZPX, 4);
    SetInstruction(0x8C, "STY", &CPU::STY, &CPU::ABS, 4);
    SetInstruction(0xAA, "TAX", &CPU::TAX, &CPU::IMP, 2);
    SetInstruction(0xA8, "TAY", &CPU::TAY, &CPU::IMP, 2);
    SetInstruction(0x8A, "TXA", &CPU::TXA, &CPU::IMP, 2);
    SetInstruction(0x98, "TYA", &CPU::TYA, &CPU::IMP, 2);
    SetInstruction(0xBA, "TSX", &CPU::TSX, &CPU::IMP, 2);
    SetInstruction(0x9A, "TXS", &CPU::TXS, &CPU::IMP, 2);
    SetInstruction(0x48, "PHA", &CPU::PHA, &CPU::IMP, 3);
    SetInstruction(0x68, "PLA", &CPU::PLA, &CPU::IMP, 4);
    SetInstruction(0x08, "PHP", &CPU::PHP, &CPU::IMP, 3);
    SetInstruction(0x28, "PLP", &CPU::PLP, &CPU::IMP, 4);
    SetInstruction(0x29, "AND", &CPU::AND, &CPU::IMM, 2);
    SetInstruction(0x25, "AND", &CPU::AND, &CPU::ZP0, 3);
    SetInstruction(0x35, "AND", &CPU::AND, &CPU::ZPX, 4);
    SetInstruction(0x2D, "AND", &CPU::AND, &CPU::ABS, 4);
    SetInstruction(0x3D, "AND", &CPU::AND, &CPU::ABX, 4);
    SetInstruction(0x39, "AND", &CPU::AND, &CPU::ABY, 4);
    SetInstruction(0x21, "AND", &CPU::AND, &CPU::IZX, 6);
    SetInstruction(0x31, "AND", &CPU::AND, &CPU::IZY, 5);
    SetInstruction(0x09, "ORA", &CPU::ORA, &CPU::IMM, 2);
    SetInstruction(0x05, "ORA", &CPU::ORA, &CPU::ZP0, 3);
    SetInstruction(0x15, "ORA", &CPU::ORA, &CPU::ZPX, 4);
    SetInstruction(0x0D, "ORA", &CPU::ORA, &CPU::ABS, 4);
    SetInstruction(0x1D, "ORA", &CPU::ORA, &CPU::ABX, 4);
    SetInstruction(0x19, "ORA", &CPU::ORA, &CPU::ABY, 4);
    SetInstruction(0x01, "ORA", &CPU::ORA, &CPU::IZX, 6);
    SetInstruction(0x11, "ORA", &CPU::ORA, &CPU::IZY, 5);
    SetInstruction(0x49, "EOR", &CPU::EOR, &CPU::IMM, 2);
    SetInstruction(0x45, "EOR", &CPU::EOR, &CPU::ZP0, 3);
    SetInstruction(0x55, "EOR", &CPU::EOR, &CPU::ZPX, 4);
    SetInstruction(0x4D, "EOR", &CPU::EOR, &CPU::ABS, 4);
    SetInstruction(0x5D, "EOR", &CPU::EOR, &CPU::ABX, 4);
    SetInstruction(0x59, "EOR", &CPU::EOR, &CPU::ABY, 4);
    SetInstruction(0x41, "EOR", &CPU::EOR, &CPU::IZX, 6);
    SetInstruction(0x51, "EOR", &CPU::EOR, &CPU::IZY, 5);
    SetInstruction(0x69, "ADC", &CPU::ADC, &CPU::IMM, 2);
    SetInstruction(0x65, "ADC", &CPU::ADC, &CPU::ZP0, 3);
    SetInstruction(0x75, "ADC", &CPU::ADC, &CPU::ZPX, 4);
    SetInstruction(0x6D, "ADC", &CPU::ADC, &CPU::ABS, 4);
    SetInstruction(0x7D, "ADC", &CPU::ADC, &CPU::ABX, 4);
    SetInstruction(0x79, "ADC", &CPU::ADC, &CPU::ABY, 4);
    SetInstruction(0x61, "ADC", &CPU::ADC, &CPU::IZX, 6);
    SetInstruction(0x71, "ADC", &CPU::ADC, &CPU::IZY, 5);
    SetInstruction(0xE9, "SBC", &CPU::SBC, &CPU::IMM, 2);
    SetInstruction(0xE5, "SBC", &CPU::SBC, &CPU::ZP0, 3);
    SetInstruction(0xF5, "SBC", &CPU::SBC, &CPU::ZPX, 4);
    SetInstruction(0xED, "SBC", &CPU::SBC, &CPU::ABS, 4);
    SetInstruction(0xFD, "SBC", &CPU::SBC, &CPU::ABX, 4);
    SetInstruction(0xF9, "SBC", &CPU::SBC, &CPU::ABY, 4);
    SetInstruction(0xE1, "SBC", &CPU::SBC, &CPU::IZX, 6);
    SetInstruction(0xF1, "SBC", &CPU::SBC, &CPU::IZY, 5);
    SetInstruction(0xC9, "CMP", &CPU::CMP, &CPU::IMM, 2);
    SetInstruction(0xC5, "CMP", &CPU::CMP, &CPU::ZP0, 3);
    SetInstruction(0xD5, "CMP", &CPU::CMP, &CPU::ZPX, 4);
    SetInstruction(0xCD, "CMP", &CPU::CMP, &CPU::ABS, 4);
    SetInstruction(0xDD, "CMP", &CPU::CMP, &CPU::ABX, 4);
    SetInstruction(0xD9, "CMP", &CPU::CMP, &CPU::ABY, 4);
    SetInstruction(0xC1, "CMP", &CPU::CMP, &CPU::IZX, 6);
    SetInstruction(0xD1, "CMP", &CPU::CMP, &CPU::IZY, 5);
    SetInstruction(0xE0, "CPX", &CPU::CPX, &CPU::IMM, 2);
    SetInstruction(0xE4, "CPX", &CPU::CPX, &CPU::ZP0, 3);
    SetInstruction(0xEC, "CPX", &CPU::CPX, &CPU::ABS, 4);
    SetInstruction(0xC0, "CPY", &CPU::CPY, &CPU::IMM, 2);
    SetInstruction(0xC4, "CPY", &CPU::CPY, &CPU::ZP0, 3);
    SetInstruction(0xCC, "CPY", &CPU::CPY, &CPU::ABS, 4);
    SetInstruction(0x24, "BIT", &CPU::BIT, &CPU::ZP0, 3);
    SetInstruction(0x2C, "BIT", &CPU::BIT, &CPU::ABS, 4);
    SetInstruction(0xE6, "INC", &CPU::INC, &CPU::ZP0, 5);
    SetInstruction(0xF6, "INC", &CPU::INC, &CPU::ZPX, 6);
    SetInstruction(0xEE, "INC", &CPU::INC, &CPU::ABS, 6);
    SetInstruction(0xFE, "INC", &CPU::INC, &CPU::ABX, 7);
    SetInstruction(0xE8, "INX", &CPU::INX, &CPU::IMP, 2);
    SetInstruction(0xC8, "INY", &CPU::INY, &CPU::IMP, 2);
    SetInstruction(0xC6, "DEC", &CPU::DEC, &CPU::ZP0, 5);
    SetInstruction(0xD6, "DEC", &CPU::DEC, &CPU::ZPX, 6);
    SetInstruction(0xCE, "DEC", &CPU::DEC, &CPU::ABS, 6);
    SetInstruction(0xDE, "DEC", &CPU::DEC, &CPU::ABX, 7);
    SetInstruction(0xCA, "DEX", &CPU::DEX, &CPU::IMP, 2);
    SetInstruction(0x88, "DEY", &CPU::DEY, &CPU::IMP, 2);
    SetInstruction(0x0A, "ASL", &CPU::ASL, &CPU::ACC, 2);
    SetInstruction(0x06, "ASL", &CPU::ASL, &CPU::ZP0, 5);
    SetInstruction(0x16, "ASL", &CPU::ASL, &CPU::ZPX, 6);
    SetInstruction(0x0E, "ASL", &CPU::ASL, &CPU::ABS, 6);
    SetInstruction(0x1E, "ASL", &CPU::ASL, &CPU::ABX, 7);
    SetInstruction(0x4A, "LSR", &CPU::LSR, &CPU::ACC, 2);
    SetInstruction(0x46, "LSR", &CPU::LSR, &CPU::ZP0, 5);
    SetInstruction(0x56, "LSR", &CPU::LSR, &CPU::ZPX, 6);
    SetInstruction(0x4E, "LSR", &CPU::LSR, &CPU::ABS, 6);
    SetInstruction(0x5E, "LSR", &CPU::LSR, &CPU::ABX, 7);
    SetInstruction(0x2A, "ROL", &CPU::ROL, &CPU::ACC, 2);
    SetInstruction(0x26, "ROL", &CPU::ROL, &CPU::ZP0, 5);
    SetInstruction(0x36, "ROL", &CPU::ROL, &CPU::ZPX, 6);
    SetInstruction(0x2E, "ROL", &CPU::ROL, &CPU::ABS, 6);
    SetInstruction(0x3E, "ROL", &CPU::ROL, &CPU::ABX, 7);
    SetInstruction(0x6A, "ROR", &CPU::ROR, &CPU::ACC, 2);
    SetInstruction(0x66, "ROR", &CPU::ROR, &CPU::ZP0, 5);
    SetInstruction(0x76, "ROR", &CPU::ROR, &CPU::ZPX, 6);
    SetInstruction(0x6E, "ROR", &CPU::ROR, &CPU::ABS, 6);
    SetInstruction(0x7E, "ROR", &CPU::ROR, &CPU::ABX, 7);
    SetInstruction(0x90, "BCC", &CPU::BCC, &CPU::REL, 2);
    SetInstruction(0xB0, "BCS", &CPU::BCS, &CPU::REL, 2);
    SetInstruction(0xF0, "BEQ", &CPU::BEQ, &CPU::REL, 2);
    SetInstruction(0x30, "BMI", &CPU::BMI, &CPU::REL, 2);
    SetInstruction(0xD0, "BNE", &CPU::BNE, &CPU::REL, 2);
    SetInstruction(0x10, "BPL", &CPU::BPL, &CPU::REL, 2);
    SetInstruction(0x50, "BVC", &CPU::BVC, &CPU::REL, 2);
    SetInstruction(0x70, "BVS", &CPU::BVS, &CPU::REL, 2);
    SetInstruction(0x4C, "JMP", &CPU::JMP, &CPU::ABS, 3);
    SetInstruction(0x6C, "JMP", &CPU::JMP, &CPU::IND, 5);
    SetInstruction(0x20, "JSR", &CPU::JSR, &CPU::ABS, 6);
    SetInstruction(0x60, "RTS", &CPU::RTS, &CPU::IMP, 6);
    SetInstruction(0x40, "RTI", &CPU::RTI, &CPU::IMP, 6);
    SetInstruction(0x00, "BRK", &CPU::BRK, &CPU::IMM, 7);
    SetInstruction(0x18, "CLC", &CPU::CLC, &CPU::IMP, 2);
    SetInstruction(0x38, "SEC", &CPU::SEC, &CPU::IMP, 2);
    SetInstruction(0x58, "CLI", &CPU::CLI, &CPU::IMP, 2);
    SetInstruction(0x78, "SEI", &CPU::SEI, &CPU::IMP, 2);
    SetInstruction(0xB8, "CLV", &CPU::CLV, &CPU::IMP, 2);
    SetInstruction(0xD8, "CLD", &CPU::CLD, &CPU::IMP, 2);
    SetInstruction(0xF8, "SED", &CPU::SED, &CPU::IMP, 2);
    SetInstruction(0xEA, "NOP", &CPU::NOP, &CPU::IMP, 2);
}

UINT8 CPU::Fetch()
{
    return CpuRead(m_PC++);
}

void CPU::Push(UINT8 Data)
{
    CpuWrite(0x100 + m_SP, Data);
    --m_SP;
}

UINT8 CPU::Pull()
{
    ++m_SP;
    return CpuRead(0x100 + m_SP);
}

UINT8 CPU::FetchData()
{
    if (m_pCurrentInstruction->AddressMode != &CPU::IMP && m_pCurrentInstruction->AddressMode != &CPU::ACC)
        m_Fetched = CpuRead(m_AddressAbsolute);

    return m_Fetched;
}


UINT8 CPU::LDA()
{
    m_A = FetchData();

    SetStatusRegister(Z, m_A == 0);
    SetStatusRegister(N, (m_A & 0x80) != 0);

    return 1;
}

UINT8 CPU::LDX()
{
    m_X = FetchData();

    SetStatusRegister(Z, m_X == 0);
    SetStatusRegister(N, (m_X & 0x80) != 0);

    return 1;
}

UINT8 CPU::LDY()
{
    m_Y = FetchData();

    SetStatusRegister(Z, m_Y == 0);
    SetStatusRegister(N, (m_Y & 0x80) != 0);

    return 1;
}

UINT8 CPU::STA()
{
    CpuWrite(m_AddressAbsolute, m_A);
    return 0;
}

UINT8 CPU::STX()
{
    CpuWrite(m_AddressAbsolute, m_X);
    return 0;
}

UINT8 CPU::STY()
{
    CpuWrite(m_AddressAbsolute, m_Y);
    return 0;
}

UINT8 CPU::TAX()
{
    m_X = m_A;

    SetStatusRegister(Z, m_X == 0);
    SetStatusRegister(N, (m_X & 0x80) != 0);

    return 0;
}

UINT8 CPU::TAY()
{
    m_Y = m_A;

    SetStatusRegister(Z, m_Y == 0);
    SetStatusRegister(N, (m_Y & 0x80) != 0);

    return 0;
}

UINT8 CPU::TXA()
{
    m_A = m_X;

    SetStatusRegister(Z, m_A == 0);
    SetStatusRegister(N, (m_A & 0x80) != 0);

    return 0;
}

UINT8 CPU::TYA()
{
    m_A = m_Y;

    SetStatusRegister(Z, m_A == 0);
    SetStatusRegister(N, (m_A & 0x80) != 0);

    return 0;
}

UINT8 CPU::TSX()
{
    m_X = m_SP;

    SetStatusRegister(Z, m_X == 0);
    SetStatusRegister(N, (m_X & 0x80) != 0);

    return 0;
}

UINT8 CPU::TXS()
{
    m_SP = m_X;
    return 0;
}

UINT8 CPU::PHA()
{
    Push(m_A);
    return 0;
}

UINT8 CPU::PLA()
{
    m_A = Pull();

    SetStatusRegister(Z, m_A == 0);
    SetStatusRegister(N, (m_A & 0x80) != 0);

    return 0;
}

UINT8 CPU::PHP()
{
    Push(m_Status | B | U);
    return 0;
}

UINT8 CPU::PLP()
{
    m_Status = Pull();

    SetStatusRegister(B, false);
    SetStatusRegister(U, true);

    return 0;
}

UINT8 CPU::ADC()
{
UINT16 A = m_A;
    UINT16 Value = FetchData();
    UINT16 Carry = GetStatusRegister(C);

    UINT16 BinaryResult = A + Value + Carry;

    SetStatusRegister(V, (~(A ^ Value) & (A ^ BinaryResult) & 0x80) != 0);
    if (GetStatusRegister(D))
    {
        UINT16 Result = BinaryResult;

        if (((A & 0x0F) + (Value & 0x0F) + Carry) > 9)
            Result += 0x06;

        if (Result > 0x99)
            Result += 0x60;

        SetStatusRegister(C, Result > 0xFF);
        SetStatusRegister(Z, (BinaryResult & 0xFF) == 0);
        SetStatusRegister(N, (BinaryResult & 0x80) != 0);

        m_A = static_cast<UINT8>(Result);
    }
    else
    {
        SetStatusRegister(C, BinaryResult > 0xFF);
        SetStatusRegister(Z, (BinaryResult & 0xFF) == 0);
        SetStatusRegister(N, (BinaryResult & 0x80) != 0);

        m_A = static_cast<UINT8>(BinaryResult);
    }

    return 1;
}

UINT8 CPU::SBC()
{
    UINT16 A = m_A;
    UINT16 Value = FetchData();
    UINT16 Carry = GetStatusRegister(C);

    UINT16 InvertedValue = Value ^ 0x00FF;
    UINT16 BinaryResult = A + InvertedValue + Carry;

    SetStatusRegister(V, ((A ^ BinaryResult) & (A ^ Value) & 0x80) != 0);
    if (GetStatusRegister(D))
    {
        INT16 Result = static_cast<INT16>(A)
            - static_cast<INT16>(Value)
            - (1 - Carry);

        if (static_cast<INT16>(A & 0x0F) - static_cast<INT16>(1 - Carry) < static_cast<INT16>(Value & 0x0F))
        {
            Result -= 0x06;
        }

        if (static_cast<INT16>(A) - static_cast<INT16>(Value) - (1 - Carry) < 0)
        {
            Result -= 0x60;
        }

        SetStatusRegister(C, BinaryResult > 0xFF);
        SetStatusRegister(Z, (BinaryResult & 0xFF) == 0);
        SetStatusRegister(N, (BinaryResult & 0x80) != 0);

        m_A = static_cast<UINT8>(Result);
    }
    else
    {
        SetStatusRegister(C, BinaryResult > 0xFF);
        SetStatusRegister(Z, (BinaryResult & 0xFF) == 0);
        SetStatusRegister(N, (BinaryResult & 0x80) != 0);

        m_A = static_cast<UINT8>(BinaryResult);
    }

    return 1;
}

UINT8 CPU::AND()
{
    m_A &= FetchData();

    SetStatusRegister(Z, m_A == 0);
    SetStatusRegister(N, (m_A & 0x80) != 0);

    return 1;
}

UINT8 CPU::ORA()
{
    m_A |= FetchData();

    SetStatusRegister(Z, m_A == 0);
    SetStatusRegister(N, (m_A & 0x80) != 0);

    return 1;
}

UINT8 CPU::EOR()
{
    m_A ^= FetchData();

    SetStatusRegister(Z, m_A == 0);
    SetStatusRegister(N, (m_A & 0x80) != 0);

    return 1;
}

UINT8 CPU::CMP()
{
    UINT16 Value = FetchData();
    UINT16 Result = static_cast<UINT16>(m_A) - Value;

    SetStatusRegister(C, m_A >= Value);
    SetStatusRegister(Z, static_cast<UINT8>(Result) == 0);
    SetStatusRegister(N, (Result & 0x80) != 0);

    return 1;
}

UINT8 CPU::CPX()
{
    UINT16 Value = FetchData();
    UINT16 Result = static_cast<UINT16>(m_X) - Value;

    SetStatusRegister(C, m_X >= Value);
    SetStatusRegister(Z, static_cast<UINT8>(Result) == 0);
    SetStatusRegister(N, (Result & 0x80) != 0);

    return 0;
}

UINT8 CPU::CPY()
{
    UINT16 Value = FetchData();
    UINT16 Result = static_cast<UINT16>(m_Y) - Value;

    SetStatusRegister(C, m_Y >= Value);
    SetStatusRegister(Z, static_cast<UINT8>(Result) == 0);
    SetStatusRegister(N, (Result & 0x80) != 0);

    return 0;
}

UINT8 CPU::BIT()
{
    UINT8 Value = FetchData();

    SetStatusRegister(Z, (m_A & Value) == 0);
    SetStatusRegister(N, (Value & 0x80) != 0);
    SetStatusRegister(V, (Value & 0x40) != 0);

    return 0;
}

UINT8 CPU::INC()
{
    UINT8 Value = FetchData() + 1;

    CpuWrite(m_AddressAbsolute, Value);

    SetStatusRegister(Z, Value == 0);
    SetStatusRegister(N, (Value & 0x80) != 0);

    return 0;
}

UINT8 CPU::INX()
{
    ++m_X;

    SetStatusRegister(Z, m_X == 0);
    SetStatusRegister(N, (m_X & 0x80) != 0);

    return 0;
}

UINT8 CPU::INY()
{
    ++m_Y;

    SetStatusRegister(Z, m_Y == 0);
    SetStatusRegister(N, (m_Y & 0x80) != 0);

    return 0;
}

UINT8 CPU::DEC()
{
    UINT8 Value = FetchData() - 1;

    CpuWrite(m_AddressAbsolute, Value);

    SetStatusRegister(Z, Value == 0);
    SetStatusRegister(N, (Value & 0x80) != 0);

    return 0;
}

UINT8 CPU::DEX()
{
    --m_X;

    SetStatusRegister(Z, m_X == 0);
    SetStatusRegister(N, (m_X & 0x80) != 0);

    return 0;
}

UINT8 CPU::DEY()
{
    --m_Y;

    SetStatusRegister(Z, m_Y == 0);
    SetStatusRegister(N, (m_Y & 0x80) != 0);

    return 0;
}

UINT8 CPU::ASL()
{
    UINT16 Result = static_cast<UINT16>(FetchData()) << 1;

    SetStatusRegister(C, (Result & 0xFF00) != 0);
    SetStatusRegister(Z, (Result & 0xFF) == 0);
    SetStatusRegister(N, (Result & 0x80) != 0);

    if (m_pCurrentInstruction->AddressMode == &CPU::ACC)
        m_A = static_cast<UINT8>(Result);
    else
        CpuWrite(m_AddressAbsolute, static_cast<UINT8>(Result));

    return 0;
}

UINT8 CPU::LSR()
{
    UINT8 Value = FetchData();

    SetStatusRegister(C, (Value & 1) != 0);

    Value >>= 1;

    SetStatusRegister(Z, Value == 0);
    SetStatusRegister(N, false);

    if (m_pCurrentInstruction->AddressMode == &CPU::ACC)
        m_A = Value;
    else
        CpuWrite(m_AddressAbsolute, Value);

    return 0;
}

UINT8 CPU::ROL()
{
    UINT16 Value = FetchData();
    UINT16 Result = (Value << 1) | GetStatusRegister(C);

    SetStatusRegister(C, (Result & 0xFF00) != 0);
    SetStatusRegister(Z, (Result & 0xFF) == 0);
    SetStatusRegister(N, (Result & 0x80) != 0);

    if (m_pCurrentInstruction->AddressMode == &CPU::ACC)
        m_A = static_cast<UINT8>(Result);
    else
        CpuWrite(m_AddressAbsolute, static_cast<UINT8>(Result));

    return 0;
}

UINT8 CPU::ROR()
{
    UINT8 Value = FetchData();
    UINT8 Result = (Value >> 1) | (GetStatusRegister(C) << 7);

    SetStatusRegister(C, (Value & 1) != 0);
    SetStatusRegister(Z, Result == 0);
    SetStatusRegister(N, (Result & 0x80) != 0);

    if (m_pCurrentInstruction->AddressMode == &CPU::ACC)
        m_A = Result;
    else
        CpuWrite(m_AddressAbsolute, Result);

    return 0;
}

UINT8 CPU::BCC()
{
    if (!GetStatusRegister(C))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU::BCS()
{
    if (GetStatusRegister(C))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU::BEQ()
{
    if (GetStatusRegister(Z))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU::BMI()
{
    if (GetStatusRegister(N))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU::BNE()
{
    if (!GetStatusRegister(Z))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU::BPL()
{
    if (!GetStatusRegister(N))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU::BVC()
{
    if (!GetStatusRegister(V))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU::BVS()
{
    if (GetStatusRegister(V))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU::JMP()
{
    m_PC = m_AddressAbsolute;
    return 0;
}

UINT8 CPU::JSR()
{
    --m_PC;

    Push(static_cast<UINT8>(m_PC >> 8));
    Push(static_cast<UINT8>(m_PC & 0xFF));

    m_PC = m_AddressAbsolute;

    return 0;
}

UINT8 CPU::RTS()
{
    UINT16 Low = Pull();
    UINT16 High = Pull();

    m_PC = ((High << 8) | Low) + 1;

    return 0;
}

UINT8 CPU::RTI()
{
    m_Status = Pull();

    SetStatusRegister(B, false);
    SetStatusRegister(U, true);

    UINT16 Low = Pull();
    UINT16 High = Pull();

    m_PC = (High << 8) | Low;

    return 0;
}

UINT8 CPU::BRK()
{
    Push(static_cast<UINT8>(m_PC >> 8));
    Push(static_cast<UINT8>(m_PC & 0xFF));

    Push(m_Status | B | U);

    SetStatusRegister(I, true);

    UINT16 Low = CpuRead(0xFFFE);
    UINT16 High = CpuRead(0xFFFF);

    m_PC = (High << 8) | Low;

    return 0;
}

UINT8 CPU::CLC()
{
    SetStatusRegister(C, false);
    return 0;
}

UINT8 CPU::SEC()
{
    SetStatusRegister(C, true);
    return 0;
}

UINT8 CPU::CLI()
{
    SetStatusRegister(I, false);
    return 0;
}

UINT8 CPU::SEI()
{
    SetStatusRegister(I, true);
    return 0;
}

UINT8 CPU::CLD()
{
    SetStatusRegister(D, false);
    return 0;
}

UINT8 CPU::SED()
{
    SetStatusRegister(D, true);
    return 0;
}

UINT8 CPU::CLV()
{
    SetStatusRegister(V, false);
    return 0;
}

UINT8 CPU::NOP()
{
    return 0;
}

UINT8 CPU::IMP()
{
    m_Fetched = m_A;
    return 0;
}

UINT8 CPU::ACC()
{
    m_Fetched = m_A;
    return 0;
}

UINT8 CPU::IMM()
{
    m_AddressAbsolute = m_PC++;
    return 0;
}

UINT8 CPU::ZP0()
{
    m_AddressAbsolute = CpuRead(m_PC++);
    return 0;
}

UINT8 CPU::ZPX()
{
    m_AddressAbsolute = (CpuRead(m_PC++) + m_X) & 0xFF;
    return 0;
}

UINT8 CPU::ZPY()
{
    m_AddressAbsolute = (CpuRead(m_PC++) + m_Y) & 0xFF;
    return 0;
}

UINT8 CPU::REL()
{
    m_AddressRelative = CpuRead(m_PC++);

    if (m_AddressRelative & 0x80)
        m_AddressRelative |= 0xFF00;

    return 0;
}

UINT8 CPU::ABS()
{
    UINT16 Low = CpuRead(m_PC++);
    UINT16 High = CpuRead(m_PC++);

    m_AddressAbsolute = (High << 8) | Low;

    return 0;
}

UINT8 CPU::ABX()
{
    UINT16 Low = CpuRead(m_PC++);
    UINT16 High = CpuRead(m_PC++);

    m_AddressAbsolute = ((High << 8) | Low) + m_X;

    return (m_AddressAbsolute & 0xFF00) != (High << 8);
}

UINT8 CPU::ABY()
{
    UINT16 Low = CpuRead(m_PC++);
    UINT16 High = CpuRead(m_PC++);

    m_AddressAbsolute = ((High << 8) | Low) + m_Y;

    return (m_AddressAbsolute & 0xFF00) != (High << 8);
}

UINT8 CPU::IND()
{
    UINT16 PointerLow = CpuRead(m_PC++);
    UINT16 PointerHigh = CpuRead(m_PC++);

    UINT16 Pointer = (PointerHigh << 8) | PointerLow;

    if (PointerLow == 0x00FF)
    {
        UINT8 Low = CpuRead(Pointer);
        UINT8 High = CpuRead(Pointer & 0xFF00);

        m_AddressAbsolute = (High << 8) | Low;
    }
    else
    {
        UINT8 Low = CpuRead(Pointer);
        UINT8 High = CpuRead(Pointer + 1);

        m_AddressAbsolute = (High << 8) | Low;
    }

    return 0;
}

UINT8 CPU::IZX()
{
    UINT8 Pointer = static_cast<UINT8>(CpuRead(m_PC++) + m_X);

    UINT8 Low = CpuRead(Pointer);
    UINT8 High = CpuRead(static_cast<UINT8>(Pointer + 1));

    m_AddressAbsolute = (High << 8) | Low;

    return 0;
}

UINT8 CPU::IZY()
{
    UINT8 Pointer = CpuRead(m_PC++);

    UINT16 Low = CpuRead(Pointer);
    UINT16 High = CpuRead(static_cast<UINT8>(Pointer + 1));

    UINT16 BaseAddress = (High << 8) | Low;

    m_AddressAbsolute = BaseAddress + m_Y;

    return (m_AddressAbsolute & 0xFF00) != (BaseAddress & 0xFF00);
}