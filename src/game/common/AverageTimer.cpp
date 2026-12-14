//----------------------------------------------------------------------------
//! @file  AverageTimer.cpp
//! @brief 処理時間の1フレーム平均を測るクラス AverageTimer の実装
//----------------------------------------------------------------------------
#include "AverageTimer.h"

#include <iostream>

//----------------------------------------------------------------------------
//! 表示の名前と、平均を出す間隔を指定した生成
//----------------------------------------------------------------------------
AverageTimer::AverageTimer(const char* label, int sampleFrames)
	: m_label(label), m_sampleFrames(sampleFrames)
{
}

//----------------------------------------------------------------------------
//! 測る区間の始まり
//----------------------------------------------------------------------------
void AverageTimer::Start()
{
	m_startTime = std::chrono::steady_clock::now();
}

//----------------------------------------------------------------------------
//! 測る区間の終わり。Start からの時間を、そのフレームの合計に足す
//----------------------------------------------------------------------------
void AverageTimer::Stop()
{
	const auto elapsed = std::chrono::steady_clock::now() - m_startTime;    // Start から今までの時間
	m_totalMicroseconds += std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
}

//----------------------------------------------------------------------------
//! フレームの終わりに1回呼ぶ。sampleFrames 回目に平均をコンソールに出し、合計を 0 に戻す
//----------------------------------------------------------------------------
void AverageTimer::EndFrame()
{
	++m_frameCount;

	if (m_frameCount < m_sampleFrames)
	{
		return;
	}

	// std::endl で書き出しまで行う。ためたままだと、ウィンドウを閉じたときに表示されずに消えるため
	std::cout << "[measure] " << m_label << ": " << m_totalMicroseconds / m_frameCount << " us/frame (avg of " << m_frameCount << " frames)" << std::endl;

	m_totalMicroseconds = 0;
	m_frameCount        = 0;
}
