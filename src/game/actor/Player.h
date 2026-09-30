#pragma once
#include "gameobject/gameobject.h"
#include "game/common/Hp.h"

class CStaticMeshRenderer;

// 上下左右のキーで移動。使うキーは生成後PlaySceneから渡されるので
// 同じクラスから2体作って別々に動かせる。
// 見た目のモデルはMeshManagerから借りる（実体はそれが持ってる）
class Player : public gameobject
{
public:
	// シーンから生成される。親に SceneBase* を渡すのは gameobject の決まり
	explicit Player(SceneBase* scene) : gameobject(scene)
	{
	}

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

	// 生成後に PlayScene が呼ぶ。2体で違うキーを渡すことで、同じクラスが別々に動く
	void SetMoveKeys(int up, int down, int left, int right);

	// 毎フレーム PlayScene が呼ぶ。カメラが回っても「画面の奥へ進む」ようにするため
	void SetCameraDirections(const Vector3& forward, const Vector3& right);

	// PlayScene::init が呼ぶ。共有HPは static なので、2回目のプレイでは前のプレイの値が残っているから
	static void RefillSharedHp();

	// 使うモデルの登録名。PlayScene がこの名前で MeshManager に登録する
	static constexpr const char* MESH_KEY = "player";

	// 羽は体と別のモデル。羽ばたきで体とは違う動きをするから
	static constexpr const char* WING_LEFT_MESH_KEY  = "playerWingLeft";
	static constexpr const char* WING_RIGHT_MESH_KEY = "playerWingRight";

	// 体の当たりの大きさ。0.33がちょうどよかった。もしまたキャラの大きさとか変わったら変更する
	static constexpr float BODY_RADIUS_M = 0.33f;

private:
	// 2体で1つの HP。普通のメンバーにすると1体ごとに1個ずつ、2個できてしまうので static にする
	static Hp sharedHp;

	// 2D版と同じ。遊んでみてから調整する
	static constexpr int SHARED_MAX_HP = 10;

	// ---操作に使うキー。生成後にPlaySceneから設定される---
	int upKey    = 0;
	int downKey  = 0;
	int leftKey  = 0;
	int rightKey = 0;

	//  描画に使うモデル。持ち主は MeshManager なので、ここは借りているだけ
	CStaticMeshRenderer* meshRenderer = nullptr;
	CStaticMeshRenderer* wingLeftRenderer  = nullptr;
	CStaticMeshRenderer* wingRightRenderer = nullptr;

	// 始まってからの経過秒。sin に渡す角度のもとなので毎フレーム覚えておく
	float elapsedSeconds = 0.0f;

	// 画面の奥と右が、ワールドのどっち向きか。PlayScene から毎フレーム配られる
	// 初期値は開始時のカメラ（-Z 側から +Z を見る）に合わせる。配られる前の1フレーム目で使う
	Vector3 screenForward = Vector3(0.0f, 0.0f, 1.0f);
	Vector3 screenRight   = Vector3(1.0f, 0.0f, 0.0f);

	// キー入力を読んで位置を動かす。update から呼ぶ
	void Move(uint64_t deltatime);

	// 時間で上下に揺らして、浮いているように見せる。update から呼ぶ
	void Hover(uint64_t deltatime);

	// 羽を付け根で上下に回して、体にくっつけて描く。draw から呼ぶ
	void DrawWings(const Matrix4x4& bodyMatrix);

	// 1秒あたりに進む距離。実際の見え方は動かしてから調整する。PER_SECは単位
	static constexpr float MOVE_SPEED_PER_SEC = 6.0f;

	// モデルの正面が奥行（-Z）に作られているから反転させている。
	static constexpr float MODEL_FACING_OFFSET_DEG = 180.0f;

	// モデルは最初から身長1.2m（１単位＝１m）で作ってあるので拡大しない
	static constexpr float MODEL_SCALE = 1.0f;

	// モデルはengineと同じY軸が上向きで作ってあるので倒さない
	static constexpr float MODEL_PITCH_DEG = 0.0f;

	// 揺れの中心の高さ。地面からこれだけ浮く
	static constexpr float HOVER_CENTER_M = 0.4f;

	// 中心から上下にこれだけ動く
	static constexpr float HOVER_AMPLITUDE_M = 0.2f;

	// 1往復にかかる時間
	static constexpr float HOVER_CYCLE_SEC = 2.0f;

	// 左の羽の付け根の、体の原点からの位置。右の羽は X だけ反対側
	// （左右の付け根は3mmしか違わないので、同じ値を鏡に映して使う）
	static constexpr float WING_ROOT_X_M = 0.167f;
	static constexpr float WING_ROOT_Y_M = 0.571f;
	// Maya では +0.067。assimp が左手系に変換するときに Z の符号が反転する
	static constexpr float WING_ROOT_Z_M = -0.067f;

	// 羽ばたき1回にかかる時間。浮遊（2秒）より速くして、羽で浮いているように見せる
	static constexpr float FLAP_CYCLE_SEC = 0.5f;

	// 羽ばたきの中心の角度と、そこから上下に振れる角度。-15度（下）から50度（上）まで動く
	static constexpr float FLAP_CENTER_DEG    = 17.5f;
	static constexpr float FLAP_AMPLITUDE_DEG = 32.5f;
};