//----------------------------------------------------------------------------
//! @file  FollowCamera.h
//! @brief 2体のプレイヤーの真ん中を追いかけるカメラ FollowCamera の宣言
//----------------------------------------------------------------------------
#pragma once

#include "system/camera.h"        // 基底クラス Camera
#include "game/common/Units.h"    // メンバーの最初の値に使う RADIANS_PER_DEGREE

class Player;

//============================================================================
//! 2体のプレイヤーの真ん中を、角度と距離で追いかけるカメラ
//! @detail カメラの向きは、2体を結ぶ線に合わせます。左のプレイヤーは、いつも画面の左に映ります。
//!         プレイヤーが動くため、カメラの位置は毎フレーム計算し直します。
//============================================================================
class FollowCamera : public Camera
{
public:
	//  追いかける2体を指定した生成
	//! @param [in] left  左に映すプレイヤー。持ち主はシーン
	//! @param [in] right 右に映すプレイヤー。持ち主はシーン
	explicit FollowCamera(Player* left, Player* right);

	//  1フレームぶん、カメラの角度と距離を目標へ近づける
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(uint64_t deltaTimeMicroseconds);

	//  画面の奥の向き
	//! @return 地面の上の、長さ 1 の向き。プレイヤーの入力をカメラの向きに合わせるために使う
	Vector3 ComputeScreenForward() const;

	//  画面の右の向き
	//! @return 地面の上の、長さ 1 の向き。プレイヤーの入力をカメラの向きに合わせるために使う
	Vector3 ComputeScreenRight() const;

	//  ステージの位置を、画面の位置に直す
	//! @param  [in] worldPosition ステージの位置（メートル）
	//! @return 画面の位置（ピクセル）。左上が (0, 0)
	//! @detail 行列は Camera::Draw の中で作られるため、Draw の後に呼んでください。
	Vector3 ComputeScreenPosition(const Vector3& worldPosition) const;

private:
	// 追いかける2体。持ち主はシーン
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;

	//! 今の方位角（ラジアン）。2体が重なったときは、この角度のままにする
	float m_azimuthRadians  = RADIANS_PER_DEGREE * AZIMUTH_OFFSET_DEGREES;

	//! 方位角が変わる速さ（ラジアン毎秒）。ばねで回すため、次のフレームへ持ち越す
	float m_azimuthVelocity = 0.0f;

	//! 今の、注視点からカメラまでの距離（メートル）。2体が画面の端に近づいたら伸ばす
	//! 最初の値は、コンストラクタで DebugValues の一番寄った距離を入れる
	float m_distance = 0.0f;

	//  2体の真ん中の位置
	//! @return 高さを 0 にした真ん中の位置。2体がそろうまでは今の注視点
	Vector3 ComputeCenter() const;

	//  目標の方位角
	//! @return 2体を結ぶ線から直角にずらした角度（ラジアン）
	float ComputeAzimuth() const;

	//  2体のうち、画面の端に一番近いものの距離
	//! @return 前のフレームに映した範囲（フラスタム）の左・右・下・上の面までの距離（メートル）。体の半径を引いた値
	float ComputeEdgeDistance() const;

	//! 2体を結ぶ線から、カメラの方位角をずらす角度（度）。直角にずらし、2体を横に並べて映す
	//! メンバーの最初の値（宣言の = ）に使うため、.h に置く
	static constexpr float AZIMUTH_OFFSET_DEGREES = 90.0f;
};
