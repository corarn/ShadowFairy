#pragma once
#include "system/camera.h"
#include "game/common/Units.h"

class Player;

// 2体の中間点を、角度と距離で追いかけるカメラ（プレイヤーが動くので座標は毎フレーム計算する）
class FollowCamera : public Camera
{
public:
	explicit FollowCamera(Player* left, Player* right);  // PlayScene が直接作るのでここで受け取れる

	void Update(uint64_t deltaTimeMicroseconds);  // PlayScene の update から毎フレーム呼ぶ

	// 画面の奥と右（地面の上・長さ1）。プレイヤーの入力をカメラ基準にするため
	Vector3 ComputeScreenForward() const;
	Vector3 ComputeScreenRight() const;

private:
	// 追いかける2体（持ち主はシーン）
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;

	float m_azimuthRadians  = RADIANS_PER_DEGREE * AZIMUTH_OFFSET_DEGREES;  // 今の方位角。2体が重なったらこのまま
	float m_azimuthVelocity = 0.0f;                                         // ばねなので速度を持ち越す
	
	float m_distance = MIN_DISTANCE;  // 今の距離。画面の端に近づいたら伸ばす

	Vector3 ComputeCenter() const;
	float ComputeAzimuth() const;       // 2体を結ぶ線から出す
	float ComputeEdgeDistance() const;  // 2体のうち、画面の端（フラスタムの左右上下の面）に一番近い距離

	// 中間点を見下ろす角度と距離
	static constexpr float ELEVATION_DEGREES        = 35.0f;  // Y軸から測る（見下ろし角 = 90 - これ）
	static constexpr float AZIMUTH_OFFSET_DEGREES   = 90.0f;

	static constexpr float RIGHT_ANGLE_DEGREES     = 90.0f;  // 上方向は見下ろす向きから直角に起こす
	static constexpr float MIN_SEPARATION          = 0.01f;  // これより近いと線の向きが決まらない
	static constexpr float AZIMUTH_SPRING_CONSTANT = 4.0f;   // 回転の速さ

	// 2体が画面から出ないように引く・寄る（GM31 フラスタムカリング）
	static constexpr float MIN_DISTANCE          = 10.0f;   // これより寄らない（今までの距離）
	static constexpr float MAX_DISTANCE          = 30.0f;   // 引きすぎてキャラが豆粒にならないように
	static constexpr float ZOOM_OUT_EDGE         = 1.5f;    // 端までこれより近いと引く
	static constexpr float ZOOM_IN_EDGE          = 3.0f;    // 端までこれより遠いと寄る。間は動かさない（無いと震える）
	static constexpr float ZOOM_SPEED_PER_SECOND = 10.0f;   // 引く・寄る速さ
	static constexpr float MIN_NORMAL_LENGTH     = 0.0001f; // これより短いと面が作れない（まだ一度も描いていない）
	static constexpr int   SIDE_PLANE_COUNT      = 4;       // 左・右・下・上（手前と奥は見ない）
};