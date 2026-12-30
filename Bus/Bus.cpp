#include "../Bus/Bus.h"
#include "../TIA/TIA.h"

BYTE Bus::CPURead(UINT16 Address)
{
    Address &= 0x1FFF; // 13-bit address bus

    // Cartridge: 0x1000 - 0x1FFF
    if (Address & 0x1000)
    {
        if (!m_pCartridge)
            return 0;

        SwitchBank(Address);
        return m_pCartridge[m_Bank * 0x1000 + (Address & 0x0FFF)];
    }

    if (!(Address & 0x0080)) // TIA: A7 = 0
        return m_pTIA ? m_pTIA->CPURead(Address & 0x3F) : 0;
    if (!(Address & 0x0200)) // RIOT RAM: A7 = 1, A9 = 0
        return m_RAM[Address & 0x007F];

    if (Address & 0x04) // INTIM
        return m_Timer;
    if ((Address & 0x07) == 0)
        return m_Joystick;
    if ((Address & 0x07) == 2)
        return m_Switches;

    return 0;
}

void Bus::CPUWrite(UINT16 Address, BYTE Data)
{
    Address &= 0x1FFF; // 13-bit address bus

    // Ignores trying to write to the ROM (as it's >Read-only< memory lol)
    if (Address & 0x1000)
    {
        SwitchBank(Address);
        return;
    }

    // TIA
    if (!(Address & 0x0080))
    {
        m_pTIA->CPUWrite(Address & 0x3F, Data);
        return;
    }

    // RIOT RAM
    if (!(Address & 0x0200))
    {
        m_RAM[Address & 0x007F] = Data;
        return;
    }

    if ((Address & 0x14) == 0x14)
    {
        const int Intervals[] = { 1, 8, 64, 1024 };
        m_Interval = Intervals[Address & 3];
        m_Timer = Data;
        m_Counter = 1;
        m_Expired = false;
        return;
    }

    // RIOT registers
    m_RIOT[Address & 0x001F] = Data;
}

void Bus::ConnectCartridge(BYTE* pCartridge, size_t Size)
{
    m_pCartridge = pCartridge;
    m_CartridgeSize = Size;
    m_Bank = Size > 0x1000 ? Size / 0x1000 - 1 : 0;
}

void Bus::ConnectTIA(TIA* pTIA)
{
    m_pTIA = pTIA;
}

void Bus::TickTimer()
{
    if (--m_Counter > 0)
        return;
    if (m_Timer == 0)
        m_Expired = true;

    --m_Timer;
    m_Counter = m_Expired ? 1 : m_Interval;
}

void Bus::SwitchBank(UINT16 Address)
{
    if (m_CartridgeSize == 0x2000 && Address >= 0x1FF8 && Address <= 0x1FF9)
        m_Bank = Address - 0x1FF8;
    else if (m_CartridgeSize == 0x4000 && Address >= 0x1FF6 && Address <= 0x1FF9)
        m_Bank = Address - 0x1FF6;
}