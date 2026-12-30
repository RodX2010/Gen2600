#pragma once
#include <Windows.h>
#include <filesystem>
#include <iostream>
#include <string>
#include "../CPU/CPU.h"
#include "../TIA/TIA.h"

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

class Atari2600
{
public:
	Atari2600()
	{
		m_CPU.ConnectBus(&m_Bus);
		m_Bus.ConnectTIA(&m_TIA);
	}

	~Atari2600()
	{
		free(m_pMemory);
	}

	bool Load(std::wstring &FilePath);
	void Run();
	void* GetFrameBuffer();
	void SetInput(BYTE Joystick, BYTE Switches, bool Fire, bool Fire2);
	std::vector<INT16>& GetSamples()
	{
		return m_TIA.m_Samples;
	}

private:
	BYTE* m_pMemory = (BYTE*)malloc((size_t)0x10000);
	CPU m_CPU;
	Bus m_Bus;
	TIA m_TIA;
};
