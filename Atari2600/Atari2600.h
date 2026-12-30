#pragma once
#include <Windows.h>
#include <filesystem>
#include <iostream>
#include <string>
#include "../CPU/CPU.h"
#include "../TIA/TIA.h"
#include "../Bus/Bus.h"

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
