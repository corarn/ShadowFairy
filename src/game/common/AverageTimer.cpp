#include "AverageTimer.h"
#include <iostream>

AverageTimer::AverageTimer(const char* label, int sampleFrames) : label(label), sampleFrames(sampleFrames)
{
}

void AverageTimer::Start()
{
	startTime = std::chrono::steady_clock::now();
}

void AverageTimer::Stop()
{
	const auto elapsed = std::chrono::steady_clock::now() - startTime;
	totalMicroseconds += std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
}

void AverageTimer::EndFrame()
{
	++frameCount;

	if (frameCount < sampleFrames)
	{
		return;
	}

	// std::endl で書き出しまでする（ためたままだと閉じたときに消える）
	std::cout << "[measure] " << label << ": " << totalMicroseconds / frameCount << " us/frame (avg of " << frameCount << " frames)" << std::endl;

	totalMicroseconds = 0;
	frameCount = 0;
}
