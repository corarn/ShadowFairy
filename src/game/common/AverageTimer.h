#pragma once
#include <chrono>
#include <cstdint>

// 処理にかかった時間を何フレームぶんか足して、1フレームあたりの平均をコンソールに出す。
// 最適化の前と後を同じ物差しで比べるための道具。
// DebugUI の FPS は上限(60)に張り付いて差が見えないので、処理そのものの時間を測る
class AverageTimer
{
public:
	// label はコンソールに出す名前。sampleFrames フレームごとに平均を出す
	explicit AverageTimer(const char* label, int sampleFrames);

	// 1フレームの中で何回 Start〜Stop してもよい。全部足した時間が、そのフレームの時間になる
	void Start();
	void Stop();

	// フレームの終わりに1回呼ぶ。sampleFrames フレームたまったら平均を出して、数え直す
	void EndFrame();

private:
	const char* label;
	int sampleFrames;

	std::chrono::steady_clock::time_point startTime;

	// 時間は deltatime と同じく、マイクロ秒の整数で持つ
	uint64_t totalMicroseconds = 0;
	int frameCount = 0;
};
