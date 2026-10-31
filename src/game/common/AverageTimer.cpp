#include "AverageTimer.h"
#include <iostream>

AverageTimer::AverageTimer(const char* label, int sampleFrames)
	: m_label(label), m_sampleFrames(sampleFrames)
{
}

void AverageTimer::Start()
{
	m_startTime = std::chrono::steady_clock::now();
}

void AverageTimer::Stop()
{
	const auto elapsed = std::chrono::steady_clock::now() - m_startTime;
	m_totalMicroseconds += std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
}

void AverageTimer::EndFrame()
{
	++m_frameCount;

	if (m_frameCount < m_sampleFrames)
	{
		return;
	}

	// std::endl で書き出しまでする（ためたままだと閉じたときに消える）
	std::cout << "[measure] " << m_label << ": " << m_totalMicroseconds / m_frameCount << " us/frame (avg of " << m_frameCount << " frames)" << std::endl;

	m_totalMicroseconds = 0;
	m_frameCount        = 0;
}
