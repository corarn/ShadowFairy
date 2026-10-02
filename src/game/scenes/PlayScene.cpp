#include "PlayScene.h"
#include "system/meshmanager.h"
#include "system/CStaticMesh.h"
#include "system/CStaticMeshRenderer.h"
#include "system/CShader.h"
#include "system/Inputmanager.h"   // DIK_W などのキー定数を使うため
#include "game/actor/Player.h"
#include "game/actor/RingWeapon.h"
#include "game/actor/Enemy.h"
#include "game/field/Field.h"
#include "game/collision/Collision.h"

namespace
{
	// シェーダーとモデルの登録キー
	constexpr const char* SHADER_3D_KEY = "Shader3D";

	// 羽なし体
	constexpr const char* PLAYER_MODEL_PATH = "assets/model/ShadowFairy_R5/ShadowFairy_R5_Body.fbx";
	// 羽は付け根が原点になるように作ってあるので、回すとそのまま付け根が軸になる
	constexpr const char* PLAYER_WING_LEFT_MODEL_PATH  = "assets/model/ShadowFairy_R5/ShadowFairy_R5_WingL.fbx";
	constexpr const char* PLAYER_WING_RIGHT_MODEL_PATH = "assets/model/ShadowFairy_R5/ShadowFairy_R5_WingR.fbx";
	// 妖精のテクスチャは FBX に埋め込まれているので、外部のフォルダは参照されない
	constexpr const char* PLAYER_TEXTURE_DIR = "";
	// 描画順のレイヤー。0=背景 1=敵 2=プレイヤー 3=UI を想定している
	constexpr int         PLAYER_LAYER = 2;

	// 2体の初期位置。原点をはさんで左右に置く
	constexpr float FAIRY_START_OFFSET_X = 2.0f;

	constexpr const char* RING_MODEL_PATH = "assets/model/obj/cylinder.obj";
	// リングが .mtl が外部の画像を指すので、その置き場所がいる
	constexpr const char* RING_TEXTURE_DIR = "assets/model/obj";
	constexpr int         RING_LAYER = 2;

	// 仮の敵。後で差し替える
	constexpr const char* ENEMY_MODEL_PATH = "assets/model/obj/enemy.obj";
	constexpr const char* ENEMY_TEXTURE_DIR = "assets/model/obj";
	constexpr int         ENEMY_LAYER = 1;

	// 地面は一番奥。先に描いて、上から妖精やリングで塗り重ねる
	constexpr int FIELD_LAYER = 0;
}

PlayScene::PlayScene()
{
}

void PlayScene::init()
{
	LoadResources();

	// 共有HPを満タンに戻す。リザルトからもう一度遊んだとき、前のプレイの減ったHPで始まらないように
	Player::RefillSharedHp();

	// 地面。返り値を使わないのは、生成後に渡す設定が何もないから。
	addGameObject<Field>(FIELD_LAYER);

	// 左手用の妖精。キーを渡すのは init の後（addGameObject の中で init は済んでいる）
	leftFairy = addGameObject<Player>(PLAYER_LAYER);
	leftFairy->SetMoveKeys
	(
		DIK_W,
		DIK_S,
		DIK_A,
		DIK_D
	);
	leftFairy->setPosition(Vector3(-FAIRY_START_OFFSET_X, 0.0f, 0.0f));

	// 右手用の妖精。同じクラスから作り、違うキーを渡すだけで別々に動く
	rightFairy = addGameObject<Player>(PLAYER_LAYER);
	rightFairy->SetMoveKeys
	(
		DIK_UP,
		DIK_DOWN,
		DIK_LEFT,
		DIK_RIGHT
	);
	rightFairy->setPosition(Vector3(FAIRY_START_OFFSET_X, 0.0f, 0.0f));

	// ２体が揃ってからカメラを作る。コンストラクタで両方を渡すため
	camera = std::make_unique<FollowCamera>(leftFairy, rightFairy);

	// 作った直後に1回だけ位置を決める。タイトルから切り替わると
	// update より先に draw が呼ばれ、位置と注視点が同じ (0,0,0) のままだと落ちるため
	camera->Update(0);

	// 2体を結ぶリング。妖精の後に作る理由は２つ
	// ① SetPlayers に渡す leftFairy, rightFairy がまだ存在しない
	// ② 更新順が妖精の後になり、同じフレームの位置を読める
	RingWeapon* ring = addGameObject<RingWeapon>(RING_LAYER);
	ring->SetPlayers(leftFairy, rightFairy);
}

void PlayScene::update(uint64_t deltatime)
{
	UpdateGameObjects(deltatime);

	// 動いた結果めり込んでいたら離す。カメラには離した後の位置を追わせる
	SeparatePlayers(leftFairy, rightFairy);

	// 妖精の動きが終わってからカメラを動かす
	// 逆にすると、1フレーム前の位置を追いかけることになる
	camera->Update(deltatime);

	// カメラの位置が決まってから配る。前に置くと、1フレーム目は位置も注視点も (0,0,0) で奥が作れない
	// 猫が使うのは次のフレーム。つまり、プレイヤーが今見ている画面の奥と右になる
	const Vector3 screenForward = camera->ComputeScreenForward();
	const Vector3 screenRight   = camera->ComputeScreenRight();
	leftFairy ->SetCameraDirections(screenForward, screenRight);
	rightFairy->SetCameraDirections(screenForward, screenRight);
}

void PlayScene::draw(uint64_t deltatime)
{
	// ビュー行列と射影行列をGPUへ送る。これより前に描くと位置が確定しない
	camera->Draw();

	// これから描くものは全部このシェーダーで描く。オブジェクトごとに言い直さない。
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();

	DrawGameObjects(deltatime);
}

void PlayScene::dispose()
{
}


void PlayScene::LoadResources()
{
	// 頂点ライティング用のシェーダー。３Dモデルはこれで描く。
	auto shader = std::make_unique<CShader>();
	shader->Create("shader/vertexLightingVS.hlsl", "shader/vertexLightingPS.hlsl");
	ShaderManager::RegisterShader<CShader>(SHADER_3D_KEY, std::move(shader));

	RegisterModel(Player::MESH_KEY,            PLAYER_MODEL_PATH,            PLAYER_TEXTURE_DIR);
	RegisterModel(Player::WING_LEFT_MESH_KEY,  PLAYER_WING_LEFT_MODEL_PATH,  PLAYER_TEXTURE_DIR);
	RegisterModel(Player::WING_RIGHT_MESH_KEY, PLAYER_WING_RIGHT_MODEL_PATH, PLAYER_TEXTURE_DIR);
	RegisterModel(RingWeapon::MESH_KEY,        RING_MODEL_PATH,              RING_TEXTURE_DIR);
	RegisterModel(Enemy::MESH_KEY,             ENEMY_MODEL_PATH,             ENEMY_TEXTURE_DIR);
}

void PlayScene::UpdateGameObjects(uint64_t deltatime)
{
	// レイヤーごとに、生きているオブジェクトだけを更新する
	for (auto& objectList : m_gameobjects)  // objectList = ObjectList (vector 1本)
	{
		for (auto& object : objectList)     // object = unique_ptr<gameobject>
		{
			if (object && !object->isDestroyed())
			{
				object->update(deltatime);
			}
		}
	}
	
	// 破棄：レイヤーごとに、破棄フラグがたったものと抜け殻を取り除く
	for (auto& objectList : m_gameobjects)
	{
		std::erase_if(objectList,
			[](const std::unique_ptr<gameobject>& object)
			{
				return object == nullptr || object->isDestroyed();
			});
	}
	
	// 待合室のオブジェクトを本棚へ移す。レイヤー番号を保つため添字で回す
	for (uint32_t layer = 0; layer < LAYERMAX; layer++)
	{
		for (auto& object : m_pendingAddObjects[layer])
		{
			m_gameobjects[layer].push_back(std::move(object));
		}

		// move で中身を抜かれた抜け殻が残るので、まとめて捨てる
		m_pendingAddObjects[layer].clear();
	}
}

void PlayScene::DrawGameObjects(uint64_t deltatime)
{
	// レイヤー０から順に書く。奥のものを先に書き、手前で上書きする
	for (auto& objectList : m_gameobjects)
	{
		for (auto& object : objectList)
		{
			if (!object || object->isDestroyed())
			{
				continue;
			}

			object->draw(deltatime);
		}
	}
}

// モデル1つを読み込んで、名前で引けるように預ける
// テクスチャの置き場所はモデルごとに違うので、呼ぶ側から受け取る
void PlayScene::RegisterModel(const char* meshKey, const char* modelPath, const char* textureDir)
{
	// モデルのデータ本体
	auto mesh = std::make_unique<CStaticMesh>();
	mesh->Load(modelPath, textureDir);

	// そのデータをGPUに描かせるための道具
	auto meshRenderer = std::make_unique<CStaticMeshRenderer>();
	meshRenderer->Init(*mesh);

	MeshManager::RegisterMesh<CStaticMesh>(meshKey, std::move(mesh));
	MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(meshKey, std::move(meshRenderer));
}
