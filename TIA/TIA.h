#pragma once
#include <Windows.h>
#include <array>
#include <vector>

class TIA
{
public:
    void Reset();
    void Clock();
    void Apply(UINT8 Address, BYTE Data);
    void CPUWrite(UINT8 Address, BYTE Data);
    BYTE CPURead(UINT8 Address);
    bool GetPlayfieldPixel(UINT8 X);
    bool GetPlayerPixel(int X, int Pos, BYTE Graphics, BYTE Reflect, BYTE Size);
    bool GetMissilePixel(int X, int Pos, BYTE Enable, BYTE Size);
    void DelayWrite(int ColorClocks);
    UINT64 GetFrameCounter()
    {
        return m_FrameCounter;
    }

    bool IsCPUHalted()
    {
        return m_WSync; 
    }

    static const UINT16 ScreenWidth = 160;
    static const UINT16 ScreenHeight = 222; //Technically a workaround, as the actual height is 192
    static const UINT16 ColorClocksPerScanline = 228;
    static const UINT16 VisibleStart = 68;
    static const UINT16 VisibleEnd = 228;
    std::array<UINT, ScreenWidth * ScreenHeight> m_FrameBuffer{};
    bool m_Fire = false;  // Action button for player 1
    bool m_Fire2 = false; // Action button for player 2
    std::vector<INT16> m_Samples;

private:
    bool m_WSync = false;
    UINT16 m_Scanline = 0;
    UINT16 m_ColorClock = 0;
    UINT64 m_FrameCounter = 0;
    bool m_VSync = false;
    bool m_VBlank = false;

    // Write waiting for the CPU instruction's last cycle
    bool m_Pending = false;
    UINT8 m_PendingAddress = 0;
    BYTE m_PendingData = 0;
    int m_Delay = -1;

    // Color registers
    BYTE m_COLUP0 = 0;
    BYTE m_COLUP1 = 0;
    BYTE m_COLUPF = 0;
    BYTE m_COLUBK = 0;

    // Playfield registers
    BYTE m_PF0 = 0;
    BYTE m_PF1 = 0;
    BYTE m_PF2 = 0;

    // Control registers
    BYTE m_CTRLPF = 0;

    // Players registers (0 is player 1, 1 is player 2)
    BYTE m_GRP0 = 0;
    BYTE m_GRP1 = 0;
    BYTE m_REFP0 = 0;
    BYTE m_REFP1 = 0;
    BYTE m_NUSIZ0 = 0;
    BYTE m_NUSIZ1 = 0;
    int m_PosP0 = 0;
    int m_PosP1 = 0;
    BYTE m_VDELP0 = 0;
    BYTE m_VDELP1 = 0;
    BYTE m_OldGRP0 = 0;
    BYTE m_OldGRP1 = 0;
    BYTE m_HMP0 = 0;
    BYTE m_HMP1 = 0;
    bool m_HMoveBlank = false;

    // Missiles, ball and collisions
    BYTE m_ENAM0 = 0;
    BYTE m_ENAM1 = 0;
    BYTE m_ENABL = 0;
    BYTE m_OldENABL = 0;
    BYTE m_VDELBL = 0;
    BYTE m_HMM0 = 0;
    BYTE m_HMM1 = 0;
    BYTE m_HMBL = 0;
    int m_PosM0 = 0;
    int m_PosM1 = 0;
    int m_PosBL = 0;
    BYTE m_Collision[8]{};

    // Audio
    void TickAudio();
    BYTE m_AUDC[2]{};
    BYTE m_AUDF[2]{};
    BYTE m_AUDV[2]{};
    
    struct AudioChannel
    {
        int Divider = 0;
        UINT Tick = 0;
        UINT Poly4 = 0xF;
        UINT Poly5 = 0x1F;
        UINT Poly9 = 0x1FF;
        bool Output = false;
    };

    AudioChannel m_Audio[2];
};