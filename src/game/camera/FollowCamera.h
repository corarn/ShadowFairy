#pragma once
#include "system/camera.h"
#include "game/common/Units.h"

class Player;

// 2体の中間点を、角度と距離で追いかけるカメラ（妖精が動くので座標は毎フレーム計算する）
class FollowCamera : public Camera
{
public:
	explicit FollowCamera(Player* left, Player* right) : leftFairy(left), rightFairy(right)  // PlayScene が直接作るのでここで受け取れる
	{
	}

	void Update(uint64_t deltatime);  // PlayScene の update から毎フレーム呼ぶ

	// 画面の奥と右（地面の上・長さ1）。猫の入力をカメラ基準にするため
	Vector3 ComputeScreenForward() const;
	Vector3 ComputeScreenRight() const;

private:
	// 追いかける2体（持ち主はシーン）
	Player* leftFairy  = nullptr;
	Player* rightFairy = nullptr;

	float azimuthRad = RADIANS_PER_DEG * AZIMUTH_OFFSET_DEG;  // 今の方位角。2体が重なったらこのまま
	float azimuthVelocity = 0.0f;                              // ばねなので速度を持ち越す

	Vector3 ComputeCenter() const;
	float ComputeAzimuth() const;  // 2体を結ぶ線から出す

	// 中間点を見下ろす角度と距離
	static constexpr float ELEVATION_DEG          = 35.0f;  // Y軸から測る（見下ろし角 = 90 - これ）
	static constexpr float AZIMUTH_OFFSET_DEG     = 90.0f;
	static constexpr float DISTANCE_FROM_CENTER_M = 10.0f;

	static constexpr float RIGHT_ANGLE_DEG = 90.0f;           // 上方向は見下ろす向きから直角に起こす
	static constexpr float MIN_SEPARATION_M = 0.01f;          // これより近いと線の向きが決まらない
	static constexpr float AZIMUTH_SPRING_CONSTANT = 64.0f;   // 大きいほど早く追いつく
};