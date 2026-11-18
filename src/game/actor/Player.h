#pragma once
#include "gameobject/gameobject.h"
#include "game/common/Hp.h"
#include "game/common/InputLayer.h"

class CStaticMeshRenderer;
class CMeshRenderer;

// プレイヤー1体。側（左・右）を生成後に渡すので、同じクラスから2体を別々に動かせる
class Player : public GameObject
{
public:
	explicit Player(SceneBase* scene);  // 親に SceneBase* を渡すのは GameObject の決まり

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;
	
	void SetSide(PlayerSide side);                                           // 生成後に PlayScene が呼ぶ
	void SetCameraDirections(const Vector3& forward, const Vector3& right);  // カメラが回っても「画面の奥」へ進むため

	static void RefillSharedHp();            // PlayScene::init で呼ぶ（static は前のプレイの値が残る）
	static bool IsSharedHpEmpty();           // PlaySceneがゲームオーバーにするか決める
	static void DamageSharedHp(int amount);  // 攻撃が当たった時に、攻撃した側が呼ぶ
	static float GetSharedHpRatio();         // HpBar の長さ（0.0 〜 1.0）

	// モデルの登録名（羽は羽ばたくので体と別）
	static constexpr const char* MESH_KEY            = "player";
	static constexpr const char* WING_LEFT_MESH_KEY  = "playerWingLeft";
	static constexpr const char* WING_RIGHT_MESH_KEY = "playerWingRight";

	static constexpr const char* RIM_LIGHT_SHADER_KEY = "ShaderRimLight";  // ふちを光らせるシェーダーの登録名

	static constexpr float BODY_RADIUS = 0.33f;  // 当たりの大きさ。キャラの大きさが変わったら見直す

private:
	static Hp m_sharedHp;  // 2体で1つ（普通のメンバーだと2個できる）

	PlayerSide m_side = PlayerSide::Left;  // どちらの手で動かすか

	// 描画に使うモデル（持ち主は MeshManager）
	CMeshRenderer*       m_meshRenderer      = nullptr;
	CStaticMeshRenderer* m_wingLeftRenderer  = nullptr;
	CStaticMeshRenderer* m_wingRightRenderer = nullptr;

	float m_elapsedSeconds = 0.0f;  // 浮遊と羽ばたきの sin のもと

	// 画面の奥と右のワールドでの向き。初期値は開始時のカメラ（-Z から +Z を見る）
	Vector3 m_screenForward = Vector3(0.0f, 0.0f, 1.0f);
	Vector3 m_screenRight   = Vector3(1.0f, 0.0f, 0.0f);

	void Move(uint64_t deltaTimeMicroseconds);
	void Hover(uint64_t deltaTimeMicroseconds);   // 上下に揺らして浮いて見せる
	void DrawWings(const Matrix4x4& bodyMatrix);  // 羽を付け根で回して体にくっつける
};