#include "PlayScene.h"
#include "system/meshmanager.h"
#include "system/CStaticMesh.h"
#include "system/CStaticMeshRenderer.h"
#include "system/CGmdlMesh.h"
#include "system/CGmdlMeshRenderer.h"
#include "system/CShader.h"
#include "system/CylinderDrawer.h"
#include "game/actor/Player.h"
#include "game/actor/RingWeapon.h"
#include "game/actor/Enemy.h"
#include "game/actor/EnemySpawner.h"
#include "game/field/Field.h"
#include "game/collision/Collision.h"
#include "game/ui/HpBar.h"
#include "game/ui/EnemyHpBar.h"
#include "game/common/ShaderKeys.h"
#include "game/debug/DebugWindow.h"
#include "system/AudioEngine.h"
#include "system/scenemanager.h"   // SceneManager::SetCurrentScene
#include <iostream>
#include <chrono>

namespace
{
	// 羽なし体
	constexpr const char* PLAYER_MODEL_PATH            = "assets/model/ShadowFairy_R5/ShadowFairy_R5_Body.gmdl";
	// 羽は付け根が原点なので、回すと付け根が軸になる
	constexpr const char* PLAYER_WING_LEFT_MODEL_PATH  = "assets/model/ShadowFairy_R5/ShadowFairy_R5_WingL.fbx";
	constexpr const char* PLAYER_WING_RIGHT_MODEL_PATH = "assets/model/ShadowFairy_R5/ShadowFairy_R5_WingR.fbx";
	// テクスチャは FBX に埋め込み済み
	constexpr const char* PLAYER_TEXTURE_DIRECTORY     = "";
	// レイヤー：0=背景 1=敵 2=プレイヤー 3=UI
	constexpr int         PLAYER_LAYER                 = 2;

	// 原点をはさんで左右に置く
	constexpr float PLAYER_START_OFFSET_X = 2.0f;

	constexpr const char* RING_MODEL_PATH        = "assets/model/obj/cylinder.obj";
	// .mtl が外部の画像を指すので置き場所がいる
	constexpr const char* RING_TEXTURE_DIRECTORY = "assets/model/obj";
	constexpr int         RING_LAYER             = 2;

	// 敵モデル
	constexpr const char* ENEMY_MODEL_PATH        = "assets/model/enemy01_model/enemy01.fbx";
	constexpr const char* ENEMY_TEXTURE_DIRECTORY = "assets/model/enemy01_model";

	// 地面は一番奥（先に描いて上から塗り重ねる）
	constexpr int FIELD_LAYER = 0;

	// HPバーは一番手前（3D を全部描いた後に重ねる）
	constexpr int HP_BAR_LAYER = 3;
}

// static メンバーの実体（クラスの中は宣言だけ）
bool PlayScene::m_isResourceLoaded = false;

PlayScene::PlayScene()
{
}

void PlayScene::Init()
{
	const auto startTime = std::chrono::steady_clock::now();  // ロード全体の測り始め
	LoadResources();

	// 調整用のウィンドウ（2回目のプレイでは登録しない）
	DebugWindow::Register();

	// ゲームの曲
	AudioEngine::PlayBgm(L"game.wav");

	// もう一度遊んだとき、前のプレイの減った HP で始まらないように
	Player::RefillSharedHp();

	// 地面（生成後に渡す設定がないので返り値は使わない）
	AddGameObject<Field>(FIELD_LAYER);
	const auto endTime = std::chrono::steady_clock::now();  // 測り終わり
	const uint64_t elapsedMicroseconds = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
	DebugWindow::SetLoadTime(elapsedMicroseconds);

	// 左手用のプレイヤー（addGameObject の中で init は済んでいる）
	m_leftPlayer = AddGameObject<Player>(PLAYER_LAYER);
	m_leftPlayer->SetSide(PlayerSide::Left);
	m_leftPlayer->SetPosition(Vector3(
		-PLAYER_START_OFFSET_X, 0.0f, 0.0f));

	// 右手用のプレイヤー（違う側を渡すだけで別々に動く）
	m_rightPlayer = AddGameObject<Player>(PLAYER_LAYER);
	m_rightPlayer->SetSide(PlayerSide::Right);
	m_rightPlayer->SetPosition(Vector3(
		PLAYER_START_OFFSET_X, 0.0f, 0.0f));

	// 2体がそろってからカメラを作る（コンストラクタで両方渡すため）
	m_camera = std::make_unique<FollowCamera>(m_leftPlayer, m_rightPlayer);

	// update より先に draw が呼ばれると、位置と注視点が (0,0,0) で落ちるので先に1回決める
	m_camera->Update(0);

	// リングはプレイヤーの後に作る（SetPlayers に渡す2体が要る・更新順が後になり同じフレームの位置を読める）
	m_ring = AddGameObject<RingWeapon>(RING_LAYER);
	m_ring->SetPlayers(m_leftPlayer, m_rightPlayer);

	// 敵を出す係（敵そのものは update で出す）
	m_enemySpawner = std::make_unique<EnemySpawner>(this, m_leftPlayer, m_rightPlayer);

	// 敵の HP バー
	EnemyHpBar* enemyHpBar = AddGameObject<EnemyHpBar>(HP_BAR_LAYER);
	enemyHpBar->SetEnemies(m_enemySpawner->GetEnemies());
	enemyHpBar->SetCamera(m_camera.get());
	m_hpBar = AddGameObject<HpBar>(HP_BAR_LAYER);
}

void PlayScene::Update(uint64_t deltaTimeMicroseconds)
{
	UpdateGameObjects(deltaTimeMicroseconds);

	// めり込みを離してからカメラに追わせる
	SeparatePlayers(m_leftPlayer, m_rightPlayer);

	const Vector3 ringWeaponPos = m_ring->GetSRT().pos;  // 敵が倒れたときに飛ばす向きに使う

	// 審判に聞いて、答えを敵に渡す（倒れた敵は Dying になり、止まり終わってから消える）
	for (Enemy* enemy : m_enemySpawner->GetEnemies())
	{
		const bool isRingHitting = IsRingHittingEnemy(m_ring, enemy);
		enemy->UpdateRingHit(isRingHitting, ringWeaponPos);
	}

	// 倒れた敵を忘れて、足りないぶんを出す
	m_enemySpawner->Update();

	// 全部倒したらクリア
	if (m_enemySpawner->IsAllDefeated())
	{
		std::cout << "クリア" << std::endl;
		SceneManager::SetCurrentScene("ClearScene");
		return;  // このシーンはもう画面に出ないので、この先（カメラ）は回さない
	}
	// 体力が0になったらゲームオーバー
	if (Player::IsSharedHpEmpty())
	{
		std::cout << "ゲームオーバー" << std::endl;
		SceneManager::SetCurrentScene("GameOverScene");
		return;  // このシーンはもう画面に出ないので、この先（カメラ）は回さない
	}

	// プレイヤーの後にカメラ（逆だと1フレーム前の位置を追う）
	m_camera->Update(deltaTimeMicroseconds);

	// カメラが決まってから配る（プレイヤーは次のフレームで使う＝今見ている画面の向き）
	const Vector3 screenForward = m_camera->ComputeScreenForward();
	const Vector3 screenRight   = m_camera->ComputeScreenRight();
	m_leftPlayer->SetCameraDirections(screenForward, screenRight);
	m_rightPlayer->SetCameraDirections(screenForward, screenRight);

	m_hpBar->SetRatio(Player::GetSharedHpRatio());
}

void PlayScene::Draw(uint64_t deltaTimeMicroseconds)
{
	// ビュー行列と射影行列を GPU へ（これより前に描かない）
	m_camera->Draw();

	// 全部このシェーダーで描く（オブジェクトごとに言い直さない）
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();

	DrawGameObjects(deltaTimeMicroseconds);
}

void PlayScene::Dispose()
{
}


void PlayScene::LoadResources()
{
	// MeshManager と ShaderManager は次のプレイでも持ち続けているので、2回目からは読まない
	if (m_isResourceLoaded)
	{
		return;
	}

	// 3Dモデル用の頂点ライティングシェーダー
	auto shader = std::make_unique<CShader>();
	shader->Create("shader/vertexLightingVS.hlsl", "shader/vertexLightingPS.hlsl");
	ShaderManager::RegisterShader<CShader>(SHADER_3D_KEY, std::move(shader));

	// 当たった敵を白く塗るシェーダー
	auto hitFlashShader = std::make_unique<CShader>();
	hitFlashShader->Create("shader/vertexLightingVS.hlsl", "shader/hitFlashPS.hlsl");
	ShaderManager::RegisterShader<CShader>(Enemy::HIT_FLASH_SHADER_KEY, std::move(hitFlashShader));

	// プレイヤーのふちを光らせるシェーダー
	auto rimLightShader = std::make_unique<CShader>();
	rimLightShader->Create("shader/rimLightVS.hlsl", "shader/rimLightPS.hlsl");
	ShaderManager::RegisterShader<CShader>(Player::RIM_LIGHT_SHADER_KEY, std::move(rimLightShader));

	// リングを PBR で描くシェーダー
	auto ringPbrShader = std::make_unique<CShader>();
	ringPbrShader->Create("shader/ringPbrVS.hlsl", "shader/ringPbrPS.hlsl");
	ShaderManager::RegisterShader<CShader>(RingWeapon::RING_PBR_SHADER_KEY, std::move(ringPbrShader));

	// 攻撃の予告の円を描く準備
	CylinderDrawerInit();
	Enemy::CreateWarningDepthState();

	RegisterGmdlModel(Player::MESH_KEY,        PLAYER_MODEL_PATH);
	RegisterModel(Player::WING_LEFT_MESH_KEY,  PLAYER_WING_LEFT_MODEL_PATH,  PLAYER_TEXTURE_DIRECTORY);
	RegisterModel(Player::WING_RIGHT_MESH_KEY, PLAYER_WING_RIGHT_MODEL_PATH, PLAYER_TEXTURE_DIRECTORY);
	RegisterModel(RingWeapon::MESH_KEY,        RING_MODEL_PATH,              RING_TEXTURE_DIRECTORY);
	RegisterModel(Enemy::MESH_KEY,             ENEMY_MODEL_PATH,             ENEMY_TEXTURE_DIRECTORY);

	m_isResourceLoaded = true;
}

void PlayScene::UpdateGameObjects(uint64_t deltaTimeMicroseconds)
{
	// 生きているものだけ更新
	for (auto& objectList : m_gameobjects)  // objectList = ObjectList (vector 1本)
	{
		for (auto& object : objectList)     // object = unique_ptr<GameObject>
		{
			if (object && !object->IsDestroyed())
			{
				object->Update(deltaTimeMicroseconds);
			}
		}
	}
	
	// 破棄フラグが立ったものと抜け殻を取り除く
	for (auto& objectList : m_gameobjects)
	{
		std::erase_if(objectList,
			[](const std::unique_ptr<GameObject>& object)
			{
				return object == nullptr || object->IsDestroyed();
			});
	}
	
	// 待合室から本棚へ移す（レイヤー番号を保つため添字で回す）
	for (uint32_t layer = 0; layer < LAYERMAX; layer++)
	{
		for (auto& object : m_pendingAddObjects[layer])
		{
			m_gameobjects[layer].push_back(std::move(object));
		}

		// move の抜け殻を捨てる
		m_pendingAddObjects[layer].clear();
	}
}

void PlayScene::DrawGameObjects(uint64_t deltaTimeMicroseconds)
{
	// 奥のレイヤーから描いて手前で上書きする
	for (auto& objectList : m_gameobjects)
	{
		for (auto& object : objectList)
		{
			if (!object || object->IsDestroyed())
			{
				continue;
			}

			object->Draw(deltaTimeMicroseconds);
		}
	}
}

// モデル1つを読み込んで名前で預ける（テクスチャの置き場所はモデルごとに違う）
void PlayScene::RegisterModel(const char* meshKey,const char* modelPath,const char* textureDirectory)
{
	// モデルのデータ本体
	auto mesh = std::make_unique<CStaticMesh>();
	mesh->Load(modelPath, textureDirectory);
	
	// GPU に描かせる道具
	auto meshRenderer = std::make_unique<CStaticMeshRenderer>();
	meshRenderer->Init(*mesh);

	MeshManager::RegisterMesh<CStaticMesh>(meshKey, std::move(mesh));
	MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(meshKey, std::move(meshRenderer));
}

void PlayScene::RegisterGmdlModel(const char* meshKey, const char* modelPath)
{
	// 先生のコンバーターで作った .gmdl（パースはゲームの外で済んでいる）
	auto mesh = std::make_unique<CGmdlMesh>();
	if (!mesh->Load(modelPath))
	{
		// 読めない理由は CGmdlMesh::GetLastError が持っている
		std::cout << "読めなかった：" << modelPath << " " << mesh->GetLastError() << std::endl;
	}

	// GPU に描かせる道具
	auto meshRenderer = std::make_unique<CGmdlMeshRenderer>();
	meshRenderer->Init(*mesh);

	MeshManager::RegisterMesh<CGmdlMesh>(meshKey, std::move(mesh));
	MeshManager::RegisterMeshRenderer<CGmdlMeshRenderer>(meshKey, std::move(meshRenderer));
}