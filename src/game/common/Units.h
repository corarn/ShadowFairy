//----------------------------------------------------------------------------
//! @file  Units.h
//! @brief 単位を変換するときに掛けるか割る値
//----------------------------------------------------------------------------
#pragma once

#include <cstdint>
#include <numbers>

//! マイクロ秒を秒にするときは、この値で割る
constexpr float    MICROSECONDS_PER_SECOND      = 1000000.0f;

//! 度をラジアンにするときは、この値を掛ける
constexpr float    RADIANS_PER_DEGREE           = std::numbers::pi_v<float> / 180.0f;

//! ミリ秒をマイクロ秒にするときは、この値を掛ける
constexpr uint64_t MICROSECONDS_PER_MILLISECOND = 1000;
