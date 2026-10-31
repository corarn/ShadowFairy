#pragma once
#include <chrono>
#include <cstdint>

// 処理時間の1フレーム平均をコンソールに出す（FPS は60で張り付いて差が見えないため）
class AverageTimer
{
public:
	explicit AverageTimer(const char* label, int sampleFrames);  // sampleFrames ごとに平均を出す

	// 1フレームに何回呼んでもよい。全部の合計がそのフレームの時間になる
	void Start();
	void Stop();

	void EndFrame();  // フレームの終わりに1回呼ぶ

private:
	const char* m_label;
	int m_sampleFrames;

	std::chrono::steady_clock::time_point m_startTime;

	uint64_t m_totalMicroseconds = 0;  // deltaTimeMicroseconds と同じくマイクロ秒の整数
	int      m_frameCount        = 0;
};
