#include "Atari2600.h"

bool Atari2600::Load(std::wstring &FilePath)
{
    FILE* File = nullptr;
    _wfopen_s(&File, FilePath.c_str(), L"rb");
    if (!File)
    {
        std::cerr << "Failed to open file!" << std::endl;
        return false;
    }

    size_t CartridgeSize = fread(m_pMemory, 1, 0x4000, File);
    fclose(File);

    m_Bus.ConnectCartridge(m_pMemory, CartridgeSize);

    if (CartridgeSize == 0x800)
        memcpy(m_pMemory + 0x800, m_pMemory, 0x800);

    m_CPU.Reset();
    m_TIA.Reset();
    return true;
}

void Atari2600::Run()
{
    UINT64 CurrentFrame = m_TIA.GetFrameCounter();

    while (m_TIA.GetFrameCounter() == CurrentFrame)
    {
        m_Bus.TickTimer();

        if (!m_TIA.IsCPUHalted())
        {
            m_CPU.Clock();
            m_TIA.DelayWrite(3 * m_CPU.GetRemainingCycles());
        }

        m_TIA.Clock();
        m_TIA.Clock();
        m_TIA.Clock();
    }
}

void* Atari2600::GetFrameBuffer()
{
    return m_TIA.m_FrameBuffer.data();
}

void Atari2600::SetInput(BYTE Joystick, BYTE Switches, bool Fire, bool Fire2)
{
    m_Bus.m_Joystick = Joystick;
    m_Bus.m_Switches = Switches;
    m_TIA.m_Fire = Fire;
    m_TIA.m_Fire2 = Fire2;
}

