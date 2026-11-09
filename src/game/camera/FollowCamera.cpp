#include "FollowCamera.h"
#include <cmath>      // std::sqrt, std::atan2
#include <algorithm>  // std::clamp, std::min
#include <limits>     // std::numeric_limits
#include "game/actor/Player.h"
#include "main.h"  // SCREEN_WIDTH, SCREEN_HEIGHT
#include "game/debug/DebugWindow.h"

namespace
{
	constexpr float RIGHT_ANGLE_DEGREES     = 90.0f;  // 上方向は見下ろす向きから直角に起こす
	constexpr float MIN_SEPARATION          = 0.01f;  // これより近いと線の向きが決まらない

	// 2体が画面から出ないように引く・寄る
	constexpr float ZOOM_OUT_EDGE         = 1.5f;    // 端までこれより近いと引く
	constexpr float ZOOM_IN_EDGE          = 3.0f;    // 端までこれより遠いと寄る。間は動かさない（無いと震える）
	constexpr float ZOOM_SPEED_PER_SECOND = 10.0f;   // 引く・寄る速さ
	constexpr float MIN_NORMAL_LENGTH     = 0.0001f; // これより短いと面が作れない（まだ一度も描いていない）
	constexpr int   SIDE_PLANE_COUNT      = 4;       // 左・右・下・上（手前と奥は見ない）

	// 3D → 画面の変換（画面全体に描いている）
	constexpr float VIEWPORT_LEFT_PIXELS = 0.0f;
	constexpr float VIEWPORT_TOP_PIXELS  = 0.0f;
	constexpr float MIN_DEPTH            = 0.0f;  // 一番手前
	constexpr float MAX_DEPTH            = 1.0f;  // 一番奥
}

FollowCamera::FollowCamera(Player* left, Player* right)
	: m_leftPlayer(left), m_rightPlayer(right), m_distance(DebugWindow::GetValues().m_cameraMinDistance)
{
}

void FollowCamera::Update(uint64_t deltaTimeMicroseconds)
{
	const Vector3 center = ComputeCenter();
	const DebugValues& values = DebugWindow::GetValues();  // 毎フレーム読むので、つまみを動かすとすぐ変わる

	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	// 目標との差を -180〜180度に畳んで、近いほうへ回す
	float diff = ComputeAzimuth() - m_azimuthRadians;
	while (diff > PI)  
	{
		diff -= 2.0f * PI;
	}
	while (diff < -PI) 
	{
		diff += 2.0f * PI;
	}

	// 臨界減衰（行き過ぎずに最速で着く）
	const float dampening = 2.0f * std::sqrt(values.m_cameraSpringConstant);

	// 離れているほど強く引き、速いほど強く止める
	const float acceleration = values.m_cameraSpringConstant * diff - dampening * m_azimuthVelocity;

	if (values.m_isCameraRotationEnabled == true)
	{
		m_azimuthVelocity += acceleration * deltaTimeSeconds;
		m_azimuthRadians  += m_azimuthVelocity * deltaTimeSeconds;
	}
	else
	{
		m_azimuthVelocity = 0.0f;  // オンに戻したとき、止めた瞬間の勢いが残って急に回り出さないように
	}

		// 画面の端に近づいたら引き、余裕があれば寄る（間は動かさない）
	const float edgeDistance = ComputeEdgeDistance();
	if (edgeDistance < ZOOM_OUT_EDGE)
	{
		m_distance += ZOOM_SPEED_PER_SECOND * deltaTimeSeconds;
	}
	else if (edgeDistance > ZOOM_IN_EDGE)
	{
		m_distance -= ZOOM_SPEED_PER_SECOND * deltaTimeSeconds;
	}
	m_distance = std::clamp(m_distance, values.m_cameraMinDistance, values.m_cameraMaxDistance);

	// 度 → ラジアン
	const float elevationRadians = -RADIANS_PER_DEGREE * values.m_cameraElevationDegrees;

	// ToCartesian は原点基準なので中間点まで動かす
	const CPolor3D polar(m_distance, elevationRadians, m_azimuthRadians);
	m_position = center + polar.ToCartesian();

	// 上方向が視線と平行になるとビュー行列が作れないので、直角に起こした向きを使う
	const CPolor3D polarUp(m_distance, elevationRadians + RADIANS_PER_DEGREE * RIGHT_ANGLE_DEGREES, m_azimuthRadians);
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

Vector3 FollowCamera::ComputeScreenPosition(const Vector3& worldPosition) const
{
	// 先生の UnprojectSimpleMath（画面 → 3D）の逆向き。敵1体ぶんなのでワールド行列は「何もしない」行列
	const DirectX::XMVECTOR projected = DirectX::XMVector3Project
	(
		worldPosition,
		VIEWPORT_LEFT_PIXELS,
		VIEWPORT_TOP_PIXELS,
		static_cast<float>(SCREEN_WIDTH),
		static_cast<float>(SCREEN_HEIGHT),
		MIN_DEPTH,
		MAX_DEPTH,
		m_projmtx,
		m_viewmtx,
		Matrix4x4::Identity
	);

	Vector3 screenPosition;
	DirectX::XMStoreFloat3(&screenPosition, projected);
	return screenPosition;
}

Vector3 FollowCamera::ComputeCenter() const
{
	// 2体がそろうまでは今の場所のまま
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return m_lookat;
	}

	const Vector3 leftPos  = m_leftPlayer->GetSRT().pos;
	const Vector3 rightPos = m_rightPlayer->GetSRT().pos;

	// 足して半分 = 真ん中
	Vector3 center = (leftPos + rightPos) * 0.5f;  // 2人の真ん中
	center.y = 0.0f;                               // 高さを見ない（ホバリングでカメラが揺れたから揺れないように
	return center;
}

float FollowCamera::ComputeAzimuth() const
{
	// 2体がそろうまでは今の角度のまま
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return m_azimuthRadians;
	}

	const Vector3 leftPos  = m_leftPlayer->GetSRT().pos;
	const Vector3 rightPos = m_rightPlayer->GetSRT().pos;

	const float deltaX = rightPos.x - leftPos.x;
	const float deltaZ = rightPos.z - leftPos.z;

	// 重なっていると向きが決まらず角度が飛ぶので、今の角度を保つ
	if (deltaX * deltaX + deltaZ * deltaZ < MIN_SEPARATION * MIN_SEPARATION)
	{
		return m_azimuthRadians;
	}
	
	// 方位角は +X から +Z へ測る（atan2(z, x)）。そこから直角ずらして回り込む
	return std::atan2(deltaZ, deltaX) + RADIANS_PER_DEGREE * AZIMUTH_OFFSET_DEGREES;
}

float FollowCamera::ComputeEdgeDistance() const
{
	// 2体がそろうまでは引きも寄りもしない
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return ZOOM_IN_EDGE;
	}

	// 前のフレームに映した範囲（ビュー × プロジェクション）
	const Matrix4x4 viewProj = m_viewmtx * m_projmtx;

	// 行列から左・右・下・上の面を取り出す（GM31 GetPlanefromProjectionmatrix）。x,y,z,w = 平面の式の a,b,c,d
	const Vector4 planes[SIDE_PLANE_COUNT] =
	{
		Vector4(viewProj._14 + viewProj._11, viewProj._24 + viewProj._21, viewProj._34 + viewProj._31, viewProj._44 + viewProj._41),  // 左
		Vector4(viewProj._14 - viewProj._11, viewProj._24 - viewProj._21, viewProj._34 - viewProj._31, viewProj._44 - viewProj._41),  // 右
		Vector4(viewProj._14 + viewProj._12, viewProj._24 + viewProj._22, viewProj._34 + viewProj._32, viewProj._44 + viewProj._42),  // 下
		Vector4(viewProj._14 - viewProj._12, viewProj._24 - viewProj._22, viewProj._34 - viewProj._32, viewProj._44 - viewProj._42),  // 上
	};

	const Vector3 positions[] = 
	{
		m_leftPlayer->GetSRT().pos,
		m_rightPlayer->GetSRT().pos
	};

	float nearest = std::numeric_limits<float>::max();
	for (const Vector4& plane : planes)
	{
		// 法線の長さで割ると、平面の式の答えがそのまま距離（m）になる
		const float normalLength = 
			std::sqrt(plane.x * plane.x + plane.y * plane.y + plane.z * plane.z);

		// まだ一度も描いていないと行列が空で、面が作れない
		if (normalLength < MIN_NORMAL_LENGTH)
		{
			return ZOOM_IN_EDGE;
		}

		for (const Vector3& pos : positions)
		{
			// 内側なら＋、外なら−の距離（GM11 平面と点の距離）。体の半径ぶん内側で測る
			const float signedDistance = 
				(plane.x * pos.x + plane.y * pos.y + plane.z * pos.z + plane.w)
				/ normalLength - Player::BODY_RADIUS;
			nearest = std::min(nearest, signedDistance);
		}
	}

	return nearest;
}