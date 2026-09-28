#pragma once
#include "system/camera.h"
#include "game/common/Units.h"

class Player;

// 位置を座標で持たず、中間地点からの角度と距離で持つ。
// 妖精は毎フレーム動くので、座標は毎フレーム計算しなおす。
class FollowCamera : public Camera
{
public:
	// 追いかける２体は生成時に渡してもらう。
	// PlayScene が直接 make_unique するので、RingWeapon と違ってコンストラクタで受け取れる
	explicit FollowCamera(Player* left, Player* right) : leftFairy(left), rightFairy(right)
	{
	}

	// 中間点から位置と注視点を決めなおす。PlayScene の update から毎フレーム呼ぶ
	void Update(uint64_t deltatime);

	// 画面の奥と右を、地面の上の向き（長さ1）で返す。
	// 猫の入力をカメラ基準にするため、PlayScene が毎フレーム猫に配る
	Vector3 ComputeScreenForward() const;
	Vector3 ComputeScreenRight() const;

private:
	// ---追いかける２体。持ち主はシーンなので、ここは借りているだけ---
	Player* leftFairy  = nullptr;
	Player* rightFairy = nullptr;

	// 今向いてる方位角。2体が重なった時はこの値を保つ
	float azimuthRad = RADIANS_PER_DEG * AZIMUTH_OFFSET_DEG;

	// 方位角が目標へ近づく速さ。ばねなので速度を持ち越す
	float azimuthVelocity = 0.0f;

	// 2体の中間点を計算する。Update から呼ぶ
	Vector3 ComputeCenter() const;

	// 2体を結ぶ線から方位角を計算する。Update から呼ぶ
	float ComputeAzimuth() const;

	// 中間点を見下ろす角度と距離
	// elevation は Y軸から測るので、見下ろし角 = 90 - この値
	static constexpr float ELEVATION_DEG          = 35.0f;
	static constexpr float AZIMUTH_OFFSET_DEG     = 90.0f;
	static constexpr float DISTANCE_FROM_CENTER_M = 10.0f;

	// 上方向は、見下ろす向きからちょうど直角に起こした向き
	static constexpr float RIGHT_ANGLE_DEG = 90.0f;

	// これより近づいたら線の向きが決まらないとみなす
	static constexpr float MIN_SEPARATION_M = 0.01f;

	// 方位角のばねの硬さ。大きいほど早く追いつき、小さいほどゆったり回る
	static constexpr float AZIMUTH_SPRING_CONSTANT = 64.0f;
};