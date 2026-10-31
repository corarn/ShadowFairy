#pragma once
#include "gameobject/gameobject.h"
#include "game/common/Hp.h"

class CStaticMeshRenderer;

// プレイヤー1体。キーを生成後に渡すので、同じクラスから2体を別々に動かせる
class Player : public GameObject
{
public:
	explicit Player(SceneBase* scene);  // 親に SceneBase* を渡すのは GameObject の決まり

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;
	
	void SetMoveKeys(int up, int down, int left, int right);                 // 生成後に PlayScene が呼ぶ
	void SetCameraDirections(const Vector3& forward, const Vector3& right);  // カメラが回っても「画面の奥」へ進むため

	static void RefillSharedHp();            // PlayScene::init で呼ぶ（static は前のプレイの値が残る）
	static bool IsSharedHpEmpty();           // PlaySceneがゲームオーバーにするか決める
	static void DamageSharedHp(int amount);  // 攻撃が当たった時に、攻撃した側が呼ぶ
	static float GetSharedHpRatio();         // HpBar の長さ（0.0 〜 1.0）

	// モデルの登録名（羽は羽ばたくので体と別）
	static constexpr const char* MESH_KEY            = "player";
	static constexpr const char* WING_LEFT_MESH_KEY  = "playerWingLeft";
	static constexpr const char* WING_RIGHT_MESH_KEY = "playerWingRight";

	static constexpr float BODY_RADIUS = 0.33f;  // 当たりの大きさ。キャラの大きさが変わったら見直す

private:
	static Hp m_sharedHp;  // 2体で1つ（普通のメンバーだと2個できる）

	// 操作に使うキー
	int m_upKey    = 0;
	int m_downKey  = 0;
	int m_leftKey  = 0;
	int m_rightKey = 0;

	// 描画に使うモデル（持ち主は MeshManager）
	CStaticMeshRenderer* m_meshRenderer      = nullptr;
	CStaticMeshRenderer* m_wingLeftRenderer  = nullptr;
	CStaticMeshRenderer* m_wingRightRenderer = nullptr;

	float m_elapsedSeconds = 0.0f;  // 浮遊と羽ばたきの sin のもと

	// 画面の奥と右のワールドでの向き。初期値は開始時のカメラ（-Z から +Z を見る）
	Vector3 m_screenForward = Vector3(0.0f, 0.0f, 1.0f);
	Vector3 m_screenRight   = Vector3(1.0f, 0.0f, 0.0f);

	void Move(uint64_t deltaTimeMicroseconds);
	void Hover(uint64_t deltaTimeMicroseconds);   // 上下に揺らして浮いて見せる
	void DrawWings(const Matrix4x4& bodyMatrix);  // 羽を付け根で回して体にくっつける

	static constexpr int SHARED_MAX_HP = 10;

	static constexpr float MOVE_SPEED_PER_SECOND = 6.0f;

	// モデルの向き・大きさ
	static constexpr float MODEL_FACING_OFFSET_DEGREES = 180.0f;  // モデルの正面が -Z なので反転
	static constexpr float MODEL_SCALE                 = 1.0f;    // 最初から身長1.2m（1単位 = 1m）
	static constexpr float MODEL_PITCH_DEGREES         = 0.0f;    // 最初から Y が上

	// 浮遊
	static constexpr float HOVER_CENTER        = 0.4f;  // 地面からの高さ
	static constexpr float HOVER_AMPLITUDE     = 0.2f;  // 上下の振れ幅
	static constexpr float HOVER_CYCLE_SECONDS = 2.0f;  // 1往復の時間

	// 左の羽の付け根（右は X だけ反対。左右の差は3mmなので鏡で済ませる）
	static constexpr float WING_ROOT_X =  0.167f;
	static constexpr float WING_ROOT_Y =  0.571f;
	static constexpr float WING_ROOT_Z = -0.067f;  // Maya では +。assimp の左手系変換で反転する

	// 羽ばたき（-15度〜50度）
	static constexpr float FLAP_CYCLE_SECONDS     = 0.5f;   // 浮遊より速くして、羽で浮いて見せる
	static constexpr float FLAP_CENTER_DEGREES    = 17.5f;
	static constexpr float FLAP_AMPLITUDE_DEGREES = 32.5f;
};