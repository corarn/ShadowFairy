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

	// ステージの位置（メートル）を画面の位置（ピクセル・左上が (0,0)）に直す。
	// 行列は Camera::Draw で作られるので、m_camera->Draw() の後に呼ぶ
	Vector3 ComputeScreenPosition(const Vector3& worldPosition) const;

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

	// メンバの最初の値（宣言の所の = ）に使うので .h に置く
	static constexpr float AZIMUTH_OFFSET_DEGREES = 90.0f;
	static constexpr float MIN_DISTANCE           = 10.0f;  // これより寄らない（今までの距離）
};