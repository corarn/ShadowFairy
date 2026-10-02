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
	const char* label;
	int sampleFrames;

	std::chrono::steady_clock::time_point startTime;

	uint64_t totalMicroseconds = 0;  // deltatime と同じくマイクロ秒の整数
	int frameCount = 0;
};
