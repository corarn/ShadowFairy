#pragma once
#include "system/camera.h"

class Player;

// 位置を座標で持たず、中間地点からの角度と距離で持つ。
// 妖精は毎フレーム動くので、座標は毎フレーム計算しなおす。
class FollowCamera : public Camera
{
public:
	// 追いかける２体は生成時に渡してもらう。
	// PlayScene 直接 make_unipue するので、RingWeapon と違ってコンストラクタで受け取れる
	FollowCamera(Player* left, Player* right) : leftFairy(left), rightFairy(right)
	{
	}

	// 中間点から位置と注視点を決めなおす。PlayScene の update から毎フレーム呼ぶ
	void Update();

private:
	// ---追いかける２体。持ち主はシーンなので、ここは借りているだけ---
	Player* leftFairy  = nullptr;
	Player* rightFairy = nullptr;

	// 2体の中間点を計算する。Update から呼ぶ
	Vector3 ComputeCenter() const;

	// 中間点を見下ろす角度と距離
	// elevation は Y軸から測るので、見下ろし角 = 90 - この値
	static constexpr float ELEVATION_DEG        = 35.0f;
	static constexpr float AZIMUTH_DEG          = 90.0f;
	static constexpr float DISTANCE_FROM_CENTER = 10.0f;
};