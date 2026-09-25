#pragma once
#include <numbers>

// 単位を直すための数。game/ のいろいろなファイルが使うので、1か所にまとめた

// delta はマイクロ秒で渡ってくるので、秒に直すときにこれで割る
constexpr float MICROSECONDS_PER_SEC = 1000000.0f;

// 度で持っている角度を、三角関数に渡す前にラジアンへ直すときにこれを掛ける。180度 = π ラジアン
constexpr float RADIANS_PER_DEG = std::numbers::pi_v<float> / 180.0f;
