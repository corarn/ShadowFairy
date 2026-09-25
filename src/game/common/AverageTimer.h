#pragma once
#include <chrono>
#include <cstdio>

// 処理にかかった時間を何フレームぶんか足して、1フレームあたりの平均をコンソールに出す。
// 最適化の前と後を同じ物差しで比べるための道具。
// DebugUI の FPS は上限(60)に張り付いて差が見えないので、処理そのものの時間を測る
class AverageTimer
{
public:
	// label はコンソールに出す名前。sampleFrames フレームごとに平均を出す
	AverageTimer(const char* label, int sampleFrames) : label(label), sampleFrames(sampleFrames)
	{
	}

	// 1フレームの中で何回 Start〜Stop してもよい。全部足した時間が、そのフレームの時間になる
	void Start()
	{
		startTime = std::chrono::steady_clock::now();
	}

	void Stop()
	{
		const auto elapsed = std::chrono::steady_clock::now() - startTime;
		totalMicroseconds += std::chrono::duration<double, std::micro>(elapsed).count();
	}

	// フレームの終わりに1回呼ぶ。sampleFrames フレームたまったら平均を出して、数え直す
	void EndFrame()
	{
		++frameCount;

		if (frameCount < sampleFrames)
		{
			return;
		}

		std::printf("[measure] %s: %.4f ms/frame (avg of %d frames)\n", label, totalMicroseconds / frameCount / 1000.0, frameCount);

		// 出したらすぐ書き出す。ためたままだと、ゲームを閉じたときに消えてしまう
		std::fflush(stdout);

		totalMicroseconds = 0.0;
		frameCount = 0;
	}

private:
	const char* label;
	int sampleFrames;

	std::chrono::steady_clock::time_point startTime;
	double totalMicroseconds = 0.0;
	int frameCount = 0;
};
