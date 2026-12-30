#pragma once
#include <Windows.h>
#include <filesystem>
#include <iostream>
#include <string>

class TIA;

class Bus
{
public:
    BYTE CPURead(UINT16 Address);
    void CPUWrite(UINT16 Address, BYTE Data);
	void ConnectCartridge(BYTE* pCartridge, size_t Size);
	void ConnectTIA(TIA* pTIA);
	void TickTimer();

	BYTE m_Joystick = 0xFF;
	BYTE m_Switches = 0x0B;

private:
	void SwitchBank(UINT16 Address);

    BYTE m_RAM[128]{};
	TIA* m_pTIA = nullptr;
    BYTE m_RIOT[32]{};
    BYTE* m_pCartridge = nullptr;
	BYTE m_Timer = 0;
	int m_Interval = 1024;
	int m_Counter = 1024;
	bool m_Expired = false;
	size_t m_CartridgeSize = 0;
	size_t m_Bank = 0;
};