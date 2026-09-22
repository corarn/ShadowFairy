#include "FollowCamera.h"
#include "game/actor/Player.h"

Vector3 FollowCamera::ComputeCenter() const
{
	// ２体がそろっていないうちは、今見ている場所から動かさない
	if (leftFairy == nullptr || rightFairy == nullptr)
	{
		return m_lookat;
	}

	const Vector3 leftPos  = leftFairy->getSRT().pos;
	const Vector3 rightPos = rightFairy->getSRT().pos;

	// ２点のちょうど真ん中。足して半分にする
	return (leftPos + rightPos) * 0.5f;
}

void FollowCamera::Update()
{
	const Vector3 center = ComputeCenter();

	// 定数は度で持っているので、三角関数に渡す前にラジアンへ直す
	const float elevationRad = -(PI / 180.0f) * ELEVATION_DEG;
	const float azimuthRad   =  (PI / 180.0f) * AZIMUTH_DEG;

	// ToCartesian は原点基準の相対位置を返すので、中間点まで平行移動する
	const CPolor3D polar(DISTANCE_FROM_CENTER, elevationRad, azimuthRad);
	m_position = center + polar.ToCartesian();

	// 見下ろしを深くしたいとき、上方向が視点と平行になってビュー行列が作れなくなるのを防ぐ
	const CPolor3D polarUp(DISTANCE_FROM_CENTER, elevationRad + (PI / 180.0f) * 90.0f, azimuthRad);
	m_up = polarUp.ToCartesian();

	// 中間点を見る。これを書かないと、ずっと原点を見たままになる
	m_lookat = center;
}