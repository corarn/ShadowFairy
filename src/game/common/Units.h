#pragma once
#include <cstdint>
#include <numbers>

// 単位の変換（game/ のあちこちで使う）
constexpr float    MICROSECONDS_PER_SECOND         = 1000000.0f;                          // マイクロ秒 → 秒は、これで割る
constexpr float    RADIANS_PER_DEGREE              = std::numbers::pi_v<float> / 180.0f;  // 度 → ラジアンは、これを掛ける
constexpr uint64_t MICROSECONDS_PER_MILLISECOND = 1000;                                // ミリ秒 → マイクロ秒は、これを掛ける
