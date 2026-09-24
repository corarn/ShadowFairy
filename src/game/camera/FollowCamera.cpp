#include "FollowCamera.h"
#include "game/actor/Player.h"

namespace
{
	// delta はマイクロ秒で渡ってくるので、秒に直すために割る
	constexpr float MICROSECONDS_PER_SEC = 1000000.0f;
}

void FollowCamera::Update(uint64_t deltatime)
{
	const Vector3 center = ComputeCenter();

	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;

	// 目標の角度との差を出す。角度は1周でつながっているので
	// -180~180度の範囲に畳んで「近いほうの回り方」を選ぶ
	float diff = ComputeAzimuth() - azimuthRad;
	while (diff > PI) { diff -= 2.0f * PI; }
	while (diff < -PI) { diff += 2.0f * PI; }

	// 行き過ぎずに最速で到達する減衰（臨界減衰）
	const float dampening = 2.0f * sqrtf(AZIMUTH_SPRING_CONSTANT);

	// 離れているほど強く引かれ、早く動いているほど強く止められる
	const float acceleration = AZIMUTH_SPRING_CONSTANT * diff - dampening * azimuthVelocity;

	azimuthVelocity += acceleration * deltaSeconds;
	azimuthRad += azimuthVelocity * deltaSeconds;

	// 定数は度で持っているので、三角関数に渡す前にラジアンへ直す
	const float elevationRad = -(PI / 180.0f) * ELEVATION_DEG;

	// ToCartesian は原点基準の相対位置を返すので、中間点まで平行移動する
	const CPolor3D polar(DISTANCE_FROM_CENTER_M, elevationRad, azimuthRad);
	m_position = center + polar.ToCartesian();

	// 見下ろしを深くしたいとき、上方向が視点と平行になってビュー行列が作れなくなるのを防ぐ
	const CPolor3D polarUp(DISTANCE_FROM_CENTER_M, elevationRad + (PI / 180.0f) * 90.0f, azimuthRad);
	m_up = polarUp.ToCartesian();

	// 中間点を見る。これを書かないと、ずっと原点を見たままになる
	m_lookat = center;
}

Vector3 FollowCamera::ComputeScreenForward() const
{
	// カメラから見ている点へ向かう矢印が、画面の奥
	Vector3 forward = m_lookat - m_position;

	// 高さは捨てる。残すと猫が地面に潜っていく
	forward.y = 0.0f;

	// カメラとの距離で猫の速さが変わらないよう、長さを1にそろえる
	// Normalize は長さ0でも NaN にせず0を返す
	forward.Normalize();
	return forward;
}

Vector3 FollowCamera::ComputeScreenRight() const
{
	const Vector3 forward = ComputeScreenForward();

	// 左手系で (x, z) の向きを向いたとき、右手は (z, -x) を指す
	return Vector3(forward.z, 0.0f, -forward.x);
}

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

float FollowCamera::ComputeAzimuth() const
{
	// 2体が揃っていないうちは、今の角度のまま
	if (leftFairy == nullptr || rightFairy == nullptr)
	{
		return azimuthRad;
	}

	const Vector3 leftPos = leftFairy->getSRT().pos;
	const Vector3 rightPos = rightFairy->getSRT().pos;

	const float deltaX = rightPos.x - leftPos.x;
	const float deltaZ = rightPos.z - leftPos.z;

	// 重なっていると線の向きが決まらない。角度が突然飛ぶので、今の角度を保つ
	if (deltaX * deltaX + deltaZ * deltaZ < MIN_SEPARATION_M * MIN_SEPARATION_M)
	{
		return azimuthRad;
	}
	
	// 方位角は ＋X から ＋Z へ測るので atan2(z, x)
	// そこから直角にずらした位置に回り込む
	return atan2f(deltaZ, deltaX) + (PI / 180.0f) * AZIMUTH_OFFSET_DEG;
}