#include "FollowCamera.h"
#include <cmath>  // std::sqrt, std::atan2
#include "game/actor/Player.h"

FollowCamera::FollowCamera(Player* left, Player* right)
	: leftPlayer(left), rightPlayer(right)
{
}

void FollowCamera::Update(uint64_t deltatime)
{
	const Vector3 center = ComputeCenter();

	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;

	// 目標との差を -180〜180度に畳んで、近いほうへ回す
	float diff = ComputeAzimuth() - azimuthRad;
	while (diff > PI)  { diff -= 2.0f * PI; }
	while (diff < -PI) { diff += 2.0f * PI; }

	// 臨界減衰（行き過ぎずに最速で着く）
	const float dampening = 2.0f * std::sqrt(AZIMUTH_SPRING_CONSTANT);

	// 離れているほど強く引き、速いほど強く止める
	const float acceleration = AZIMUTH_SPRING_CONSTANT * diff - dampening * azimuthVelocity;

	azimuthVelocity += acceleration    * deltaSeconds;
	azimuthRad      += azimuthVelocity * deltaSeconds;

	// 度 → ラジアン
	const float elevationRad = -RADIANS_PER_DEG * ELEVATION_DEG;

	// ToCartesian は原点基準なので中間点まで動かす
	const CPolor3D polar(DISTANCE_FROM_CENTER_M, elevationRad, azimuthRad);
	m_position = center + polar.ToCartesian();

	// 上方向が視線と平行になるとビュー行列が作れないので、直角に起こした向きを使う
	const CPolor3D polarUp(DISTANCE_FROM_CENTER_M, elevationRad + RADIANS_PER_DEG * RIGHT_ANGLE_DEG, azimuthRad);
	m_up = polarUp.ToCartesian();

	// 書かないと原点を見たままになる
	m_lookat = center;
}

Vector3 FollowCamera::ComputeScreenForward() const
{
	// カメラ → 注視点が画面の奥
	Vector3 forward = m_lookat - m_position;

	// 高さは捨てる（残すとプレイヤーが地面に潜る）
	forward.y = 0.0f;

	// 長さ1にする（長さ0でも NaN にならず0が返る）
	forward.Normalize();
	return forward;
}

Vector3 FollowCamera::ComputeScreenRight() const
{
	const Vector3 forward = ComputeScreenForward();

	// 左手系で (x, z) を向いたときの右は (z, -x)
	return Vector3(forward.z, 0.0f, -forward.x);
}

Vector3 FollowCamera::ComputeCenter() const
{
	// 2体がそろうまでは今の場所のまま
	if (leftPlayer == nullptr || rightPlayer == nullptr)
	{
		return m_lookat;
	}

	const Vector3 leftPos  = leftPlayer->getSRT().pos;
	const Vector3 rightPos = rightPlayer->getSRT().pos;

	// 足して半分 = 真ん中
	return (leftPos + rightPos) * 0.5f;
}

float FollowCamera::ComputeAzimuth() const
{
	// 2体がそろうまでは今の角度のまま
	if (leftPlayer == nullptr || rightPlayer == nullptr)
	{
		return azimuthRad;
	}

	const Vector3 leftPos = leftPlayer->getSRT().pos;
	const Vector3 rightPos = rightPlayer->getSRT().pos;

	const float deltaX = rightPos.x - leftPos.x;
	const float deltaZ = rightPos.z - leftPos.z;

	// 重なっていると向きが決まらず角度が飛ぶので、今の角度を保つ
	if (deltaX * deltaX + deltaZ * deltaZ < MIN_SEPARATION_M * MIN_SEPARATION_M)
	{
		return azimuthRad;
	}
	
	// 方位角は +X から +Z へ測る（atan2(z, x)）。そこから直角ずらして回り込む
	return std::atan2(deltaZ, deltaX) + RADIANS_PER_DEG * AZIMUTH_OFFSET_DEG;
}