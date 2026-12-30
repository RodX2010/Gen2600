#include "TIA.h"
#include <algorithm>

static inline UINT ToARGB(BYTE Value)
{
    int Hue = Value >> 4;
    float Y = 0.08f + ((Value >> 1) & 7) * 0.12f;
    float Angle = (180.0f - (Hue - 1) * 25.7f) * 0.0174533f;
    float S = Hue ? 0.2f : 0.0f;
    float U = S * cosf(Angle), V = S * sinf(Angle);

    auto Byte = [](float C) { return (UINT)(std::clamp(C, 0.0f, 1.0f) * 255.0f); };
    return 0xFF000000 | (Byte(Y + 1.14f * V) << 16) | (Byte(Y - 0.395f * U - 0.581f * V) << 8) | Byte(Y + 2.032f * U);
}

void TIA::Reset()
{
    m_Scanline = 0;
    m_ColorClock = 0;
    m_COLUP0 = 0;
    m_COLUP1 = 0;
    m_COLUPF = 0;
    m_COLUBK = 0;
    m_WSync = false;
    m_FrameBuffer.fill(0);
    m_Samples.clear();
    m_WSync = false;
    m_Scanline = 0;
    m_ColorClock = 0;
    m_FrameCounter = 0;
    m_VSync = false;
    m_VBlank = false;
    m_Pending = false;
    m_PendingAddress = 0;
    m_PendingData = 0;
    m_Delay = -1;
    m_COLUP0 = 0;
    m_COLUP1 = 0;
    m_COLUPF = 0;
    m_COLUBK = 0;
    m_PF0 = 0;
    m_PF1 = 0;
    m_PF2 = 0;
    m_CTRLPF = 0;
    m_GRP0 = 0;
    m_GRP1 = 0;
    m_REFP0 = 0;
    m_REFP1 = 0;
    m_NUSIZ0 = 0;
    m_NUSIZ1 = 0;
    m_PosP0 = 0;
    m_PosP1 = 0;
    m_VDELP0 = 0;
    m_VDELP1 = 0;
    m_OldGRP0 = 0;
    m_OldGRP1 = 0;
    m_HMP0 = 0;
    m_HMP1 = 0;
    m_HMoveBlank = false;
    m_ENAM0 = 0;
    m_ENAM1 = 0;
    m_ENABL = 0;
    m_OldENABL = 0;
    m_VDELBL = 0;
    m_HMM0 = 0;
    m_HMM1 = 0;
    m_HMBL = 0;
    m_PosM0 = 0;
    m_PosM1 = 0;
    m_PosBL = 0;
    m_Fire = false;
    m_Fire2 = false;

    for (UINT i = 0; i < 8; i++)
        m_Collision[i] = 0;

    for (UINT i = 0; i < 2; i++)
    {
        m_AUDC[i] = 0;
        m_AUDF[i] = 0;
        m_AUDV[i] = 0;
    }
}

void TIA::Clock()
{
    if (m_ColorClock == 0 || m_ColorClock == 114)
        TickAudio();

    if (m_Pending && m_Delay >= 0 && m_Delay-- == 0)
    {
        m_Pending = false;
        Apply(m_PendingAddress, m_PendingData);
    }

    UINT16 TotalScanlines = 320;
    UINT16 FirstVisibleScanline = 39;
    UINT16 LastVisibleScanline = 261;
    UINT16 FirstVisibleColorClock = 68;

    if (m_Scanline >= FirstVisibleScanline && m_Scanline < LastVisibleScanline && m_ColorClock >= FirstVisibleColorClock)
    {
        UINT16 X = m_ColorClock - FirstVisibleColorClock;
        UINT16 Y = m_Scanline - FirstVisibleScanline;

        if (X < ScreenWidth && Y < ScreenHeight)
        {
            bool PF = GetPlayfieldPixel(static_cast<UINT8>(X));
            bool P0 = GetPlayerPixel(X, m_PosP0, (m_VDELP0 & 1) ? m_OldGRP0 : m_GRP0, m_REFP0, m_NUSIZ0);
            bool P1 = GetPlayerPixel(X, m_PosP1, (m_VDELP1 & 1) ? m_OldGRP1 : m_GRP1, m_REFP1, m_NUSIZ1);
            bool M0 = GetMissilePixel(X, m_PosM0, m_ENAM0, m_NUSIZ0);
            bool M1 = GetMissilePixel(X, m_PosM1, m_ENAM1, m_NUSIZ1);
            BYTE Enable = (m_VDELBL & 1) ? m_OldENABL : m_ENABL;
            bool BL = (Enable & 2) && (X - m_PosBL + 160) % 160 < (1 << ((m_CTRLPF >> 4) & 3));

            if (!m_VBlank)
            {
                bool Pairs[8][2] = { {M0 && P1, M0 && P0}, {M1 && P0, M1 && P1}, {P0 && PF, P0 && BL}, {P1 && PF, P1 && BL},
                                     {M0 && PF, M0 && BL}, {M1 && PF, M1 && BL}, {BL && PF, false}, {P0 && P1, M0 && M1}  };

                for (int i = 0; i < 8; i++)
                    m_Collision[i] |= (Pairs[i][0] ? 0x80 : 0) | (Pairs[i][1] ? 0x40 : 0);
            }

            BYTE Register = m_COLUBK;
            bool Score = (m_CTRLPF & 0x02) && !(m_CTRLPF & 0x04);
            if (PF)
                Register = Score ? (X < 80 ? m_COLUP0 : m_COLUP1) : m_COLUPF;
            if (BL)
                Register = m_COLUPF;
            if (P1 || M1)
                Register = m_COLUP1;
            if (P0 || M0)
                Register = m_COLUP0;
            if ((m_CTRLPF & 0x04) && (PF || BL))
                Register = m_COLUPF;

            bool Black = m_VBlank || (m_HMoveBlank && X < 8);
            m_FrameBuffer[Y * ScreenWidth + X] = Black ? 0xFF000000 : ToARGB(Register);
        }
    }

    m_ColorClock++;

    if (m_ColorClock >= ColorClocksPerScanline)
    {
        m_WSync = false;
        m_HMoveBlank = false;
        m_ColorClock = 0;
        m_Scanline++;

        if (m_Scanline >= TotalScanlines)
        {
            m_Scanline = 0;
            m_FrameCounter++;
        }
    }
}

static inline int Move(int Pos, BYTE Motion)
{
    int Value = Motion >> 4;
    if (Value > 7) Value -= 16;
    return (Pos - Value + 160) % 160;
}

void TIA::Apply(UINT8 Address, BYTE Data)
{
    switch (Address & 0x3F)
    {
    case 0x06:
        m_COLUP0 = Data;
        break;
    case 0x07:
        m_COLUP1 = Data;
        break;
    case 0x08:
        m_COLUPF = Data;
        break;
    case 0x09:
        m_COLUBK = Data;
        break;
    case 0x0A:
        m_CTRLPF = Data;
        break;
    case 0x0D:
        m_PF0 = Data;
        break;
    case 0x0E:
        m_PF1 = Data;
        break;
    case 0x0F:
        m_PF2 = Data;
        break;
    case 0x02:
        m_WSync = true;
        break;

    case 0x00:
        if ((Data & 2) && !m_VSync)
        {
            m_Scanline = 0;
            m_FrameCounter++;
        }

        m_VSync = (Data & 2) != 0;
        break;
    case 0x01:
        m_VBlank = (Data & 2) != 0;
        break;
    case 0x04:
        m_NUSIZ0 = Data;
        break;
    case 0x05:
        m_NUSIZ1 = Data;
        break;
    case 0x0B:
        m_REFP0 = Data;
        break;
    case 0x0C:
        m_REFP1 = Data;
        break;
    case 0x10:
        m_PosP0 = m_ColorClock < 68 ? 3 : (m_ColorClock - 68 + 8) % 160;
        break;
    case 0x11:
        m_PosP1 = m_ColorClock < 68 ? 3 : (m_ColorClock - 68 + 8) % 160;
        break;
    case 0x1B:
        m_GRP0 = Data;
        m_OldGRP1 = m_GRP1;
        break;
case 0x1C:
    m_GRP1 = Data;
    m_OldGRP0 = m_GRP0;
    m_OldENABL = m_ENABL;
    break;
    case 0x25:
        m_VDELP0 = Data;
        break;
    case 0x26:
        m_VDELP1 = Data;
        break;
    case 0x20:
        m_HMP0 = Data;
        break;
    case 0x21:
        m_HMP1 = Data;
        break;
    case 0x2A: // HMOVE
        m_PosP0 = Move(m_PosP0, m_HMP0);
        m_PosP1 = Move(m_PosP1, m_HMP1);
        m_HMoveBlank = m_ColorClock < 68;
        m_PosM0 = Move(m_PosM0, m_HMM0);
        m_PosM1 = Move(m_PosM1, m_HMM1);
        m_PosBL = Move(m_PosBL, m_HMBL);
        break;
    case 0x2B: // HMCLR
        m_HMP0 = m_HMP1 = 0;
        m_HMM0 = m_HMM1 = m_HMBL = 0;
        break;
    case 0x12:
        m_PosM0 = m_ColorClock < 68 ? 2 : (m_ColorClock - 68 + 7) % 160;
        break;
    case 0x13:
        m_PosM1 = m_ColorClock < 68 ? 2 : (m_ColorClock - 68 + 7) % 160;
        break;
    case 0x14:
        m_PosBL = m_ColorClock < 68 ? 2 : (m_ColorClock - 68 + 7) % 160;
        break;
    case 0x1D:
        m_ENAM0 = Data;
        break;
    case 0x1E:
        m_ENAM1 = Data;
        break;
    case 0x1F:
        m_ENABL = Data;
        break;
    case 0x22:
        m_HMM0 = Data;
        break;
    case 0x23:
        m_HMM1 = Data;
        break;
    case 0x24:
        m_HMBL = Data;
        break;
    case 0x27:
        m_VDELBL = Data;
        break;
    case 0x2C:
        for (BYTE& C : m_Collision)
            C = 0;
        break;
    case 0x15:
        m_AUDC[0] = Data & 0x0F;
        break;
    case 0x16:
        m_AUDC[1] = Data & 0x0F;
        break;
    case 0x17:
        m_AUDF[0] = Data & 0x1F;
        break;
    case 0x18:
        m_AUDF[1] = Data & 0x1F;
        break;
    case 0x19:
        m_AUDV[0] = Data & 0x0F;
        break;
    case 0x1A:
        m_AUDV[1] = Data & 0x0F;
        break;
    }
}

void TIA::CPUWrite(UINT8 Address, BYTE Data)
{
    if (m_Pending)
        Apply(m_PendingAddress, m_PendingData);

    m_Pending = true;
    m_PendingAddress = Address;
    m_PendingData = Data;
    m_Delay = -1;
}

BYTE TIA::CPURead(UINT8 Address)
{
    BYTE Register = Address & 0x0F;
    if (Register < 8)
        return m_Collision[Register];

    if (Register == 0x0C)
        return m_Fire ? 0x00 : 0x80;
    if (Register == 0x0D)
        return m_Fire2 ? 0x00 : 0x80;

    return Register == 0x0D ? 0x80 : 0;
}

bool TIA::GetPlayfieldPixel(UINT8 X)
{
    if (X >= 160)
        return false;

    UINT8 Bit = X / 4;

    // Second half of the screen.
    if (Bit >= 20)
    {
        Bit -= 20;

        // CTRLPF bit 0: reflected playfield.
        if (m_CTRLPF & 0x01)
            Bit = 19 - Bit;
    }

    if (Bit < 4)
        return (m_PF0 >> (Bit + 4)) & 1;

    if (Bit < 12)
        return (m_PF1 >> (11 - Bit)) & 1;

    return (m_PF2 >> (Bit - 12)) & 1;
}

bool TIA::GetPlayerPixel(int X, int Pos, BYTE Graphics, BYTE Reflect, BYTE Size)
{
    int Mode = Size & 7;
    int Scale = Mode == 5 ? 2 : (Mode == 7 ? 4 : 1);
    for (int Copy : { 0, 16, 32, 64 })
    {
        bool Enabled = Copy == 0 || (Copy == 16 && (Mode == 1 || Mode == 3)) || (Copy == 32 && (Mode == 2 || Mode == 3 || Mode == 6)) || (Copy == 64 && (Mode == 4 || Mode == 6));
        int Offset = (X - Pos - Copy + 320) % 160;
        if (Enabled && Offset < 8 * Scale)
        {
            int Bit = Offset / Scale;
            if (!(Reflect & 0x08))
                Bit = 7 - Bit;

            return (Graphics >> Bit) & 1;
        }
    }

    return false;
}

bool TIA::GetMissilePixel(int X, int Pos, BYTE Enable, BYTE Size)
{
    if (!(Enable & 2))
        return false;

    int Mode = Size & 7;
    if (Mode == 5 || Mode == 7) Mode = 0;
    for (int i = 0; i < (1 << ((Size >> 4) & 3)); i++)
        if (GetPlayerPixel(X - i, Pos, 0x80, 0, Mode))
            return true;

    return false;
}

void TIA::DelayWrite(int ColorClocks)
{
    if (m_Pending && m_Delay < 0)
        m_Delay = ColorClocks;
}

// Shift register noise generator
static inline bool NextBit(UINT& Register, int Width, int Tap)
{
    bool Out = Register & 1;
    UINT Feedback = (Register ^ (Register >> Tap)) & 1;
    Register = (Register >> 1) | (Feedback << (Width - 1));
    return Out;
}

void TIA::TickAudio()
{
    int Sample = 0;
    for (int i = 0; i < 2; i++)
    {
        AudioChannel& C = m_Audio[i];
        if (++C.Divider > m_AUDF[i])
        {
            C.Divider = 0;
            UINT T = C.Tick++;

            // Pro tip: DO NOT CHANGE THE CASES ORDER, OTHERWISE AUDIO BREAKS
            switch (m_AUDC[i])
            {
            case 0:
            case 11:
                C.Output = true; break;
            case 1:
                C.Output = NextBit(C.Poly4, 4, 1);
                break;
            case 2:
                if (T % 31 == 0 || T % 31 == 18) C.Output = NextBit(C.Poly4, 4, 1);
                break;
            case 3:
                if (NextBit(C.Poly5, 5, 2)) C.Output = NextBit(C.Poly4, 4, 1);
                break;
            case 4:
            case 5:
                C.Output = !C.Output;
                break;
            case 6:
            case 10:
                C.Output = T % 31 < 18;
                break;
            case 7:
            case 9:
                C.Output = NextBit(C.Poly5, 5, 2);
                break;
            case 8:
                C.Output = NextBit(C.Poly9, 9, 4); 
                break;
            case 12:
            case 13: C.Output = T % 6 < 3;
                break;
            case 14:
                C.Output = (T / 3) % 31 < 18;
                break;
            case 15:
                if (T % 3 == 0) C.Output = NextBit(C.Poly5, 5, 2);
                break;
            }
        }

        if (C.Output)
            Sample += m_AUDV[i] * 500;
    }

    m_Samples.push_back(static_cast<int16_t>(Sample));
}
