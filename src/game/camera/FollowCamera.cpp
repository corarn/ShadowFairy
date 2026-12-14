//----------------------------------------------------------------------------
//! @file  FollowCamera.cpp
//! @brief 2体のプレイヤーの真ん中を追いかけるカメラ FollowCamera の実装
//----------------------------------------------------------------------------
#include "FollowCamera.h"

#include <cmath>
#include <algorithm>
#include <limits>

#include "game/actor/Player.h"
#include "main.h"
#include "game/debug/DebugWindow.h"

namespace
{
	//============================================================================
	//! @name カメラの向き
	//============================================================================
	//!@{

	constexpr float RIGHT_ANGLE_DEGREES     = 90.0f;    //!< 上の向きを、見下ろす向きから直角に起こす角度
	constexpr float MIN_SEPARATION          = 0.01f;    //!< 2体がこれより近いと、2体を結ぶ線の向きが決まらない（メートル）

	//!@}
	//============================================================================
	//! @name 2体が画面から出ないように引く・寄る
	//============================================================================
	//!@{

	constexpr float ZOOM_OUT_EDGE         = 1.5f;    //!< 画面の端までこれより近いと引く（メートル）
	//! 画面の端までこれより遠いと寄る（メートル）。ZOOM_OUT_EDGE との間では動かさない
	//! 間がないと、引くと寄るを毎フレーム繰り返して震える
	constexpr float ZOOM_IN_EDGE          = 3.0f;
	constexpr float ZOOM_SPEED_PER_SECOND = 10.0f;    //!< 引く・寄る速さ（メートル毎秒）
	//! 面の法線がこれより短いと、面として使えない。カメラがまだ一度も描いていないときに起きる
	constexpr float MIN_NORMAL_LENGTH     = 0.0001f;
	constexpr int   SIDE_PLANE_COUNT      = 4;    //!< 左・右・下・上の面。手前と奥の面は調べない

	//!@}
	//============================================================================
	//! @name ステージの位置から画面の位置への変換
	//============================================================================
	//!@{

	//! ビューポートの左上の x。画面全体に描いているため 0
	constexpr float VIEWPORT_LEFT_PIXELS = 0.0f;
	constexpr float VIEWPORT_TOP_PIXELS  = 0.0f;    //!< ビューポートの左上の y。x と同じく 0
	constexpr float MIN_DEPTH            = 0.0f;    //!< 一番手前の深さ
	constexpr float MAX_DEPTH            = 1.0f;    //!< 一番奥の深さ

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! 追いかける2体を指定した生成
//----------------------------------------------------------------------------
FollowCamera::FollowCamera(Player* left, Player* right)
	: m_leftPlayer(left), m_rightPlayer(right), m_distance(DebugWindow::GetValues().m_cameraMinDistance)
{
}

//----------------------------------------------------------------------------
//! 1フレームぶん、カメラの角度と距離を目標へ近づける
//----------------------------------------------------------------------------
void FollowCamera::Update(uint64_t deltaTimeMicroseconds)
{
	const Vector3 center = ComputeCenter();    // 2体の真ん中。高さは 0
	// 毎フレーム読むため、DebugWindow のつまみを動かすと、すぐにカメラが変わる
	const DebugValues& values = DebugWindow::GetValues();

	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	//--------------------------------------------------------------
	// 2体を結ぶ線へ、カメラの向きを、ばねで行き過ぎずに合わせる
	//--------------------------------------------------------------
	// 目標との差を -180〜180 度の範囲に直し、近いほうへ回す
	float diff = ComputeAzimuth() - m_azimuthRadians;    // 目標の角度までの差（ラジアン）
	while (diff > PI)
	{
		diff -= 2.0f * PI;
	}
	while (diff < -PI)
	{
		diff += 2.0f * PI;
	}

	// 臨界減衰の係数。行き過ぎずに、一番早く目標に着く
	const float dampening = 2.0f * std::sqrt(values.m_cameraSpringConstant);

	// 目標から離れているほど強く引き、速く回っているほど強く止める
	const float acceleration = values.m_cameraSpringConstant * diff - dampening * m_azimuthVelocity;

	if (values.m_isCameraRotationEnabled == true)
	{
		m_azimuthVelocity += acceleration * deltaTimeSeconds;
		m_azimuthRadians  += m_azimuthVelocity * deltaTimeSeconds;
	}
	else
	{
		// 回転をオンに戻したときに、止めた瞬間の勢いが残って急に回り出さないようにする
		m_azimuthVelocity = 0.0f;
	}

	//--------------------------------------------------------------
	// 2体が画面から出ないよう、カメラの距離を変える
	//--------------------------------------------------------------
	// 画面の端に近づいたら引き、余裕があれば寄る。ZOOM_OUT_EDGE と ZOOM_IN_EDGE の間では動かさない
	const float edgeDistance = ComputeEdgeDistance();    // 画面の外に出ているとマイナス
	if (edgeDistance < ZOOM_OUT_EDGE)
	{
		m_distance += ZOOM_SPEED_PER_SECOND * deltaTimeSeconds;
	}
	else if (edgeDistance > ZOOM_IN_EDGE)
	{
		m_distance -= ZOOM_SPEED_PER_SECOND * deltaTimeSeconds;
	}
	m_distance = std::clamp(m_distance, values.m_cameraMinDistance, values.m_cameraMaxDistance);

	//--------------------------------------------------------------
	// 角度と距離から、カメラの位置と向きを決める
	//--------------------------------------------------------------
	// DebugValues の角度は真上から測るため、マイナスを掛けて見下ろす向きにする
	const float elevationRadians = -RADIANS_PER_DEGREE * values.m_cameraElevationDegrees;

	// ToCartesian は原点から測った位置を返すため、2体の真ん中まで動かす
	const CPolor3D polar(m_distance, elevationRadians, m_azimuthRadians);
	m_position = center + polar.ToCartesian();

	// 上の向きが視線と平行になるとビュー行列を作れないため、視線から直角に起こした向きを使う
	const CPolor3D polarUp(m_distance, elevationRadians + RADIANS_PER_DEGREE * RIGHT_ANGLE_DEGREES, m_azimuthRadians);
	m_up = polarUp.ToCartesian();

	// m_lookat を書かないと、原点を見たままになる
	m_lookat = center;
}

//----------------------------------------------------------------------------
//! 画面の奥の向き
//----------------------------------------------------------------------------
Vector3 FollowCamera::ComputeScreenForward() const
{
	// カメラから注視点への向きが、画面の奥
	Vector3 forward = m_lookat - m_position;

	// 高さを残すと、奥へ進むプレイヤーが地面に潜るため、高さを 0 にする
	forward.y = 0.0f;

	// 長さが 0 でも、Normalize は NaN ではなく 0 を返す
	forward.Normalize();
	return forward;
}

//----------------------------------------------------------------------------
//! 画面の右の向き
//----------------------------------------------------------------------------
Vector3 FollowCamera::ComputeScreenRight() const
{
	const Vector3 forward = ComputeScreenForward();

	// 左手系では、(x, z) を向いたときの右は (z, -x)
	return Vector3(forward.z, 0.0f, -forward.x);
}

//----------------------------------------------------------------------------
//! ステージの位置を、画面の位置に直す
//----------------------------------------------------------------------------
Vector3 FollowCamera::ComputeScreenPosition(const Vector3& worldPosition) const
{
	// 画面の位置からステージの位置に直す UnprojectSimpleMath の逆向きの計算
	// ワールド座標をそのまま渡すため、ワールド行列は単位行列にする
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

//----------------------------------------------------------------------------
//! 2体の真ん中の位置
//----------------------------------------------------------------------------
Vector3 FollowCamera::ComputeCenter() const
{
	// 2体がそろうまでは、今の注視点のままにする
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return m_lookat;
	}

	const Vector3 leftPos  = m_leftPlayer->GetSRT().pos;
	const Vector3 rightPos = m_rightPlayer->GetSRT().pos;

	Vector3 center = (leftPos + rightPos) * 0.5f;
	// プレイヤーは上下にゆれて浮いているため、高さを使うとカメラもゆれる。高さは 0 にする
	center.y = 0.0f;
	return center;
}

//----------------------------------------------------------------------------
//! 目標の方位角
//----------------------------------------------------------------------------
float FollowCamera::ComputeAzimuth() const
{
	// 2体がそろうまでは、今の角度のままにする
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return m_azimuthRadians;
	}

	const Vector3 leftPos  = m_leftPlayer->GetSRT().pos;
	const Vector3 rightPos = m_rightPlayer->GetSRT().pos;

	const float deltaX = rightPos.x - leftPos.x;    // 右のプレイヤーの X から、左のプレイヤーの X を引いた差
	const float deltaZ = rightPos.z - leftPos.z;    // Z も同じように引いた差

	// 2体が重なっていると、線の向きが決まらずに角度が飛ぶため、今の角度を保つ
	if (deltaX * deltaX + deltaZ * deltaZ < MIN_SEPARATION * MIN_SEPARATION)
	{
		return m_azimuthRadians;
	}

	// 方位角は +X から +Z へ測る（atan2(z, x)）。そこから直角にずらして、2体の横に回り込む
	return std::atan2(deltaZ, deltaX) + RADIANS_PER_DEGREE * AZIMUTH_OFFSET_DEGREES;
}

//----------------------------------------------------------------------------
//! 2体のうち、画面の端に一番近いものの距離
//----------------------------------------------------------------------------
float FollowCamera::ComputeEdgeDistance() const
{
	// 2体がそろうまでは、引きも寄りもしない
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return ZOOM_IN_EDGE;
	}

	// 前のフレームに映した範囲（ビュー行列 × プロジェクション行列）
	const Matrix4x4 viewProj = m_viewmtx * m_projmtx;

	// 行列から、左・右・下・上の面を取り出す（授業 GM31 の GetPlanefromProjectionmatrix と同じ計算）
	// x・y・z・w に、平面の式 ax + by + cz + d = 0 の a・b・c・d が入る
	const Vector4 planes[SIDE_PLANE_COUNT] =
	{
		Vector4(viewProj._14 + viewProj._11, viewProj._24 + viewProj._21, viewProj._34 + viewProj._31, viewProj._44 + viewProj._41),    // 左
		Vector4(viewProj._14 - viewProj._11, viewProj._24 - viewProj._21, viewProj._34 - viewProj._31, viewProj._44 - viewProj._41),    // 右
		Vector4(viewProj._14 + viewProj._12, viewProj._24 + viewProj._22, viewProj._34 + viewProj._32, viewProj._44 + viewProj._42),    // 下
		Vector4(viewProj._14 - viewProj._12, viewProj._24 - viewProj._22, viewProj._34 - viewProj._32, viewProj._44 - viewProj._42),    // 上
	};

	const Vector3 positions[] =
	{
		m_leftPlayer->GetSRT().pos,
		m_rightPlayer->GetSRT().pos
	};

	//---- 2体と4つの面の距離を全部比べ、一番近いものを選ぶ ----
	float nearest = std::numeric_limits<float>::max();    // float で一番大きい値から始め、近いものに置き換えていく
	for (const Vector4& plane : planes)
	{
		// 法線の長さで割ると、平面の式の値が、そのまま面までの距離（メートル）になる
		const float normalLength =
			std::sqrt(plane.x * plane.x + plane.y * plane.y + plane.z * plane.z);

		// カメラがまだ一度も描いていないと行列が空で、面を作れない
		if (normalLength < MIN_NORMAL_LENGTH)
		{
			return ZOOM_IN_EDGE;
		}

		for (const Vector3& pos : positions)
		{
			// 面の内側ならプラス、外側ならマイナスの距離（授業 GM11 の平面と点の距離）
			// 体の半径を引き、体のはしが面に触れたときに 0 になるようにする
			const float signedDistance =
				(plane.x * pos.x + plane.y * pos.y + plane.z * pos.z + plane.w)
				/ normalLength - Player::BODY_RADIUS;
			nearest = std::min(nearest, signedDistance);
		}
	}

	return nearest;
}
