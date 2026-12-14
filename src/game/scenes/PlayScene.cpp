//----------------------------------------------------------------------------
//! @file  PlayScene.cpp
//! @brief 遊ぶ画面 PlayScene の実装
//----------------------------------------------------------------------------
#include "PlayScene.h"
#include "system/meshmanager.h"
#include "system/CGmdlMesh.h"
#include "system/CGmdlMeshRenderer.h"
#include "system/CCylinderMesh.h"
#include "system/CShader.h"
#include "system/CylinderDrawer.h"
#include "game/actor/Player.h"
#include "game/actor/RingWeapon.h"
#include "game/actor/Enemy.h"
#include "game/actor/EnemySpawner.h"
#include "game/field/Field.h"
#include "game/field/FieldProp.h"
#include "game/field/StoneFloor.h"
#include "game/collision/Collision.h"
#include "game/ui/HpBar.h"
#include "game/ui/EnemyHpBar.h"
#include "game/common/ShaderKeys.h"
#include "game/debug/DebugWindow.h"
#include "system/AudioEngine.h"
#include "system/scenemanager.h"
#include <iostream>
#include <chrono>
#include <string>

namespace
{
	//============================================================================
	//! @name プレイヤー
	//============================================================================
	//!@{

	//! 羽のない体のモデル
	constexpr const char* PLAYER_MODEL_PATH            = "assets/model/ShadowFairy_R5/ShadowFairy_R5_Body.gmdl";

	// 羽のモデルは付け根が原点なので、回すと付け根が軸になる
	constexpr const char* PLAYER_WING_LEFT_MODEL_PATH  = "assets/model/ShadowFairy_R5/ShadowFairy_R5_WingL.gmdl";
	constexpr const char* PLAYER_WING_RIGHT_MODEL_PATH = "assets/model/ShadowFairy_R5/ShadowFairy_R5_WingR.gmdl";

	//! プレイヤーを置くレイヤー。0 が背景、1 が敵、2 がプレイヤー、3 が UI
	constexpr int PLAYER_LAYER = 2;

	//! 始めにプレイヤーを置く位置。原点をはさんで、左右にこの距離だけ離す
	constexpr float PLAYER_START_OFFSET_X = 2.0f;

	//!@}
	//============================================================================
	//! @name リングと敵
	//============================================================================
	//!@{

	constexpr const char* RING_MODEL_PATH = "assets/model/obj/cylinder.gmdl";
	constexpr int         RING_LAYER      = 2;

	constexpr const char* ENEMY_MODEL_PATH = "assets/model/enemy01_model/enemy01.gmdl";

	//!@}
	//============================================================================
	//! @name ステージと UI
	//============================================================================
	//!@{

	//! ステージは一番奥のレイヤーに置き、先に描いて、上から塗り重ねる
	constexpr int FIELD_LAYER = 0;

	//! HP バーは一番手前のレイヤーに置き、3D の物を全部描いた後に重ねる
	constexpr int HP_BAR_LAYER = 3;

	//! 床の明るさ。色は大理石の画像で決まるため、画像に掛ける明るさにする
	//! 月の光が強いため、1.0 では床が白く飛ぶ。暗すぎると、黒いプレイヤーが床に溶け込んで見えない
	//! 大理石が明るい灰色に見えるくらいにした
	const Color   FLOOR_COLOR    = Color(0.25f, 0.25f, 0.25f, 1.0f);
	constexpr int FLOOR_DIVISION = 64;                                  //!< 床のふちの角の数

	//!@}
	//============================================================================
	//! @name 広場に浮かぶ粒
	//============================================================================
	//!@{

	//! 広場全体の光の点
	//! @detail タイトルの AMBIENT_LIGHTS を、1m = 約 100 ピクセル（プレイの画面の写真から目で測った値）でメートルに直しました。
	//!         数と濃さを、タイトルのまま広さに合わせた 300 個・0.35〜0.9 にすると、雪に見えました。
	//!         そのため、数を半分にし、濃さを薄めにして落ち着かせています。
	constexpr WorldFloatingLights::Settings AMBIENT_LIGHTS =
	{
		.m_count                 = 150,
		.m_spawnCenterX          = Field::ARENA_CENTER_X,
		.m_spawnCenterZ          = Field::ARENA_CENTER_Z,
		.m_spawnRadius           = Field::ARENA_RADIUS,
		.m_minSpawnHeight        = 0.2f,
		.m_maxSpawnHeight        = 4.0f,
		.m_minRiseSpeedPerSecond = 0.12f,
		.m_maxRiseSpeedPerSecond = 0.35f,
		.m_minSwayAmplitude      = 0.08f,
		.m_maxSwayAmplitude      = 0.3f,
		.m_minSwayCycleSeconds   = 3.0f,
		.m_maxSwayCycleSeconds   = 6.0f,
		.m_minSize               = 0.06f,
		.m_maxSize               = 0.2f,
		.m_minPeakAlpha          = 0.25f,
		.m_maxPeakAlpha          = 0.6f,
		.m_minLifeSeconds        = 5.0f,
		.m_maxLifeSeconds        = 10.0f,
	};

	//! 空中でまたたく星。多いと、またたきではなく、ちらつきに見えるため、光の点より少なくする
	constexpr TwinklingStars::Settings TWINKLING_STARS =
	{
		.m_count          = 60,
		.m_spawnCenterX   = Field::ARENA_CENTER_X,
		.m_spawnCenterZ   = Field::ARENA_CENTER_Z,
		.m_spawnRadius    = Field::ARENA_RADIUS,
		.m_minSpawnHeight = 0.3f,
		.m_maxSpawnHeight = 4.0f,
		.m_minSize        = 0.15f,
		.m_maxSize        = 0.4f,
		.m_minPeakAlpha   = 0.7f,
		.m_maxPeakAlpha   = 1.0f,
		.m_minLifeSeconds = 0.8f,
		.m_maxLifeSeconds = 2.0f,
	};

	//! 上から落ちてくる花びら。多いと敵が見えにくくなるため、少なめにする
	constexpr FallingPetals::Settings FALLING_PETALS =
	{
		.m_count                   = 40,
		.m_spawnCenterX            = Field::ARENA_CENTER_X,
		.m_spawnCenterZ            = Field::ARENA_CENTER_Z,
		.m_spawnRadius             = Field::ARENA_RADIUS,
		.m_minSpawnHeight          = 2.0f,
		.m_maxSpawnHeight          = 5.0f,
		.m_minFallSpeedPerSecond   = 0.3f,
		.m_maxFallSpeedPerSecond   = 0.6f,
		.m_minSwayAmplitude        = 0.1f,
		.m_maxSwayAmplitude        = 0.4f,
		.m_minSwayCycleSeconds     = 2.0f,
		.m_maxSwayCycleSeconds     = 4.0f,
		.m_minSpinRadiansPerSecond = 0.5f,
		.m_maxSpinRadiansPerSecond = 2.0f,
		.m_minFlipCycleSeconds     = 1.5f,
		.m_maxFlipCycleSeconds     = 3.0f,
		.m_minSize                 = 0.12f,
		.m_maxSize                 = 0.2f,
		.m_minPeakAlpha            = 0.8f,
		.m_maxPeakAlpha            = 1.0f,
		.m_minLifeSeconds          = 6.0f,
		.m_maxLifeSeconds          = 12.0f,
	};

	//! 広場をふらふら飛ぶ光る蝶。目を引くため、数は少なくする。多いと、プレイヤーや敵から目がそれる
	constexpr FlutteringButterflies::Settings FLUTTERING_BUTTERFLIES =
	{
		.m_count                   = 10,
		.m_spawnCenterX            = Field::ARENA_CENTER_X,
		.m_spawnCenterZ            = Field::ARENA_CENTER_Z,
		.m_spawnRadius             = Field::ARENA_RADIUS,
		.m_minSpawnHeight          = 0.5f,
		.m_maxSpawnHeight          = 3.0f,
		.m_minSpeedPerSecond       = 0.5f,
		.m_maxSpeedPerSecond       = 1.0f,
		.m_minTurnRadiansPerSecond = 0.8f,
		.m_maxTurnRadiansPerSecond = 2.0f,
		.m_minTurnCycleSeconds     = 2.0f,
		.m_maxTurnCycleSeconds     = 5.0f,
		.m_minFlapCycleSeconds     = 0.25f,
		.m_maxFlapCycleSeconds     = 0.4f,
		.m_minBobAmplitude         = 0.1f,
		.m_maxBobAmplitude         = 0.3f,
		.m_minBobCycleSeconds      = 1.5f,
		.m_maxBobCycleSeconds      = 3.0f,
		.m_minSize                 = 0.25f,
		.m_maxSize                 = 0.35f,
		.m_minPeakAlpha            = 0.85f,
		.m_maxPeakAlpha            = 1.0f,
		.m_minLifeSeconds          = 10.0f,
		.m_maxLifeSeconds          = 20.0f,
	};

	//!@}

}    // namespace

// .h で宣言した static メンバー変数の実体
bool PlayScene::m_isResourceLoaded = false;

//----------------------------------------------------------------------------
//! 何もしない。物は Init で作る
//----------------------------------------------------------------------------
PlayScene::PlayScene()
{
}

//----------------------------------------------------------------------------
//! モデルとシェーダーを読み込み、ステージ・プレイヤー・リング・カメラ・UI・広場の粒を作る
//----------------------------------------------------------------------------
void PlayScene::Init()
{
	//--------------------------------------------------------------
	// 読み込み。ステージを作り終わるまでの時間を測り、DebugWindow に出す
	//--------------------------------------------------------------
	const auto startTime = std::chrono::steady_clock::now();
	LoadResources();

	// 調整用のウィンドウ。2回目のプレイでは登録しない
	DebugWindow::Register();

	AudioEngine::PlayBgm(L"game.wav");

	// もう一度遊んだときに、前のプレイで減った HP で始まらないようにする
	Player::RefillSharedHp();

	// ステージは、作った後に渡す設定がないため、戻り値を使わない
	AddGameObject<Field>(FIELD_LAYER);
	const auto endTime = std::chrono::steady_clock::now();
	const uint64_t elapsedMicroseconds = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
	DebugWindow::SetLoadTime(elapsedMicroseconds);

	//--------------------------------------------------------------
	// プレイヤー・カメラ・リング・敵
	//--------------------------------------------------------------
	// 左手で動かすプレイヤー。AddGameObject の中で Init は済んでいる
	m_leftPlayer = AddGameObject<Player>(PLAYER_LAYER);
	m_leftPlayer->SetSide(PlayerSide::Left);
	m_leftPlayer->SetPosition(Vector3(
		-PLAYER_START_OFFSET_X, 0.0f, 0.0f));

	// 右手で動かすプレイヤー。左右の指定を変えるだけで、別々に動く
	m_rightPlayer = AddGameObject<Player>(PLAYER_LAYER);
	m_rightPlayer->SetSide(PlayerSide::Right);
	m_rightPlayer->SetPosition(Vector3(
		PLAYER_START_OFFSET_X, 0.0f, 0.0f));

	// カメラのコンストラクタに2体を渡すため、2体を作った後にカメラを作る
	m_camera = std::make_unique<FollowCamera>(m_leftPlayer, m_rightPlayer);

	// Update より先に Draw が呼ばれると、位置と注視点が (0, 0, 0) のままになり、プログラムが止まるため、先に1回決める
	m_camera->Update(0);

	// リングはプレイヤーの後に作る。SetPlayers に2体が必要なのと、
	// 更新の順番がプレイヤーの後になり、同じフレームのプレイヤーの位置を読めるため
	m_ring = AddGameObject<RingWeapon>(RING_LAYER);
	m_ring->SetPlayers(m_leftPlayer, m_rightPlayer);

	// 敵そのものは、EnemySpawner の Update で出す
	m_enemySpawner = std::make_unique<EnemySpawner>(this, m_leftPlayer, m_rightPlayer);

	//--------------------------------------------------------------
	// UI と広場の粒
	//--------------------------------------------------------------
	EnemyHpBar* enemyHpBar = AddGameObject<EnemyHpBar>(HP_BAR_LAYER);
	enemyHpBar->SetEnemies(m_enemySpawner->GetEnemies());
	enemyHpBar->SetCamera(m_camera.get());
	m_hpBar = AddGameObject<HpBar>(HP_BAR_LAYER);

	m_ambientLights.Init(AMBIENT_LIGHTS);
	m_twinklingStars.Init(TWINKLING_STARS);
	m_fallingPetals.Init(FALLING_PETALS);
	m_flutteringButterflies.Init(FLUTTERING_BUTTERFLIES);
}

//----------------------------------------------------------------------------
//! 物を動かし、当たり判定を調べ、クリアとゲームオーバーを判定し、カメラを動かす
//----------------------------------------------------------------------------
void PlayScene::Update(uint64_t deltaTimeMicroseconds)
{
	UpdateGameObjects(deltaTimeMicroseconds);

	// カメラで追う前に、重なった2体を離す
	SeparatePlayers(m_leftPlayer, m_rightPlayer);

	// 敵が倒れたときに飛ばす向きの計算に使う
	const Vector3 ringWeaponPos = m_ring->GetSRT().pos;

	// 当たり判定の関数で調べた結果を、敵に渡す。倒れた敵は Dying になり、ヒットストップの後に消える
	for (Enemy* enemy : m_enemySpawner->GetEnemies())
	{
		const bool isRingHitting = IsRingHittingEnemy(m_ring, enemy);
		enemy->UpdateRingHit(isRingHitting, ringWeaponPos);
	}

	m_enemySpawner->Update();

	// クリアかゲームオーバーになったら、このシーンはもう画面に出ないため、この後のカメラは動かさない
	if (m_enemySpawner->IsAllDefeated())
	{
		std::cout << "クリア" << std::endl;
		SceneManager::SetCurrentScene("ClearScene");
		return;
	}
	if (Player::IsSharedHpEmpty())
	{
		std::cout << "ゲームオーバー" << std::endl;
		SceneManager::SetCurrentScene("GameOverScene");
		return;
	}

	// カメラはプレイヤーの後に動かす。逆だと、1フレーム前のプレイヤーの位置を追う
	m_camera->Update(deltaTimeMicroseconds);

	// カメラが決まってから、画面の向きをプレイヤーに渡す。プレイヤーは次のフレームで、今見ている画面の向きを使う
	const Vector3 screenForward = m_camera->ComputeScreenForward();
	const Vector3 screenRight   = m_camera->ComputeScreenRight();
	m_leftPlayer->SetCameraDirections(screenForward, screenRight);
	m_rightPlayer->SetCameraDirections(screenForward, screenRight);

	m_hpBar->SetRatio(Player::GetSharedHpRatio());

	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;
	m_ambientLights.Update(deltaTimeSeconds);
	m_twinklingStars.Update(deltaTimeSeconds);
	m_fallingPetals.Update(deltaTimeSeconds);
	m_flutteringButterflies.Update(deltaTimeSeconds);
}

//----------------------------------------------------------------------------
//! 3D の物、広場の粒、UI の順に描く
//----------------------------------------------------------------------------
void PlayScene::Draw(uint64_t deltaTimeMicroseconds)
{
	// ビュー行列と射影行列を GPU へ送る。これより前には描かない
	m_camera->Draw();

	// 3D の物は、全部このシェーダーで描く。違うシェーダーで描く物は、描いた後にこのシェーダーへ戻す
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();

	// 3D の物（ステージからプレイヤーとリングまで）
	DrawGameObjects(deltaTimeMicroseconds, FIELD_LAYER, PLAYER_LAYER);

	// 広場の粒は、3D の物の後、UI の前に描く
	// HpBar と EnemyHpBar で行列を 2D に書き換えるため、UI の後に描くと広場に出ない
	const Matrix4x4 viewMatrix = m_camera->GetViewMatrix();
	m_ambientLights.Draw(viewMatrix);
	m_twinklingStars.Draw(viewMatrix);
	m_fallingPetals.Draw(viewMatrix);
	m_flutteringButterflies.Draw(viewMatrix);

	// UI（HP バー）
	DrawGameObjects(deltaTimeMicroseconds, HP_BAR_LAYER, HP_BAR_LAYER);
}

//----------------------------------------------------------------------------
//! 広場の粒が GPU に作ったものを手放す
//----------------------------------------------------------------------------
void PlayScene::Dispose()
{
	m_ambientLights.Dispose();
	m_twinklingStars.Dispose();
	m_fallingPetals.Dispose();
	m_flutteringButterflies.Dispose();
}


//----------------------------------------------------------------------------
//! モデルとシェーダーを読み込み、登録する。Init から1回だけ呼ぶ
//----------------------------------------------------------------------------
void PlayScene::LoadResources()
{
	// MeshManager と ShaderManager の中身は次のプレイでも残っているため、2回目からは読まない
	if (m_isResourceLoaded)
	{
		return;
	}

	//--------------------------------------------------------------
	// シェーダー
	//--------------------------------------------------------------
	// 3D のモデルを、頂点ごとに光を当てて描くシェーダー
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

	// ステージを月の光で照らすシェーダーと、ステージの光る部分を描くシェーダー
	auto stageShader = std::make_unique<CShader>();
	stageShader->Create("shader/stageVS.hlsl", "shader/stagePS.hlsl");
	ShaderManager::RegisterShader<CShader>(FieldProp::STAGE_SHADER_KEY, std::move(stageShader));

	auto stageGlowShader = std::make_unique<CShader>();
	stageGlowShader->Create("shader/stageGlowVS.hlsl", "shader/stagePS.hlsl");
	ShaderManager::RegisterShader<CShader>(FieldProp::STAGE_GLOW_SHADER_KEY, std::move(stageGlowShader));

	// 床を月の光で照らし、大理石の画像を敷くシェーダー
	auto stageFloorShader = std::make_unique<CShader>();
	stageFloorShader->Create("shader/stageFloorVS.hlsl", "shader/stageFloorPS.hlsl");
	ShaderManager::RegisterShader<CShader>(StoneFloor::FLOOR_SHADER_KEY, std::move(stageFloorShader));

	// 攻撃の予告の円を描く準備
	CylinderDrawerInit();
	Enemy::CreateWarningDepthState();

	//--------------------------------------------------------------
	// モデル
	//--------------------------------------------------------------
	RegisterGmdlModel(Player::MESH_KEY,            PLAYER_MODEL_PATH);
	RegisterGmdlModel(Player::WING_LEFT_MESH_KEY,  PLAYER_WING_LEFT_MODEL_PATH);
	RegisterGmdlModel(Player::WING_RIGHT_MESH_KEY, PLAYER_WING_RIGHT_MODEL_PATH);

	RegisterGmdlModel(RingWeapon::MESH_KEY, RING_MODEL_PATH);

	RegisterGmdlModel(Enemy::MESH_KEY, ENEMY_MODEL_PATH);

	// ステージの部品。モデルの名前を、そのまま MeshManager のキーにする
	for (const char* modelName : Field::MODEL_NAMES)
	{
		const std::string modelPath = std::string(Field::MODEL_FOLDER) + modelName + ".gmdl";
		RegisterGmdlModel(modelName, modelPath.c_str());
	}

	// ステージの床は .gmdl ではないため、CCylinderMesh の円柱を薄くして作る
	auto floorMesh = std::make_unique<CCylinderMesh>();
	floorMesh->Init(FLOOR_DIVISION, Field::FLOOR_RADIUS, Field::FLOOR_THICKNESS, FLOOR_COLOR);
	auto floorRenderer = std::make_unique<CMeshRenderer>();
	floorRenderer->Init(*floorMesh);
	MeshManager::RegisterMesh<CCylinderMesh>(Field::FLOOR_MESH_KEY, std::move(floorMesh));
	MeshManager::RegisterMeshRenderer<CMeshRenderer>(Field::FLOOR_MESH_KEY, std::move(floorRenderer));

	m_isResourceLoaded = true;
}

//----------------------------------------------------------------------------
//! 消える印がない物を動かし、印がある物を取り除き、追加待ちの物を加える
//----------------------------------------------------------------------------
void PlayScene::UpdateGameObjects(uint64_t deltaTimeMicroseconds)
{
	// objectList はレイヤー1つぶんの vector、object はその中の unique_ptr<GameObject>
	for (auto& objectList : m_gameobjects)
	{
		for (auto& object : objectList)
		{
			if (object && !object->IsDestroyed())
			{
				object->Update(deltaTimeMicroseconds);
			}
		}
	}

	// 消える印が付いた物と、move の後の空の unique_ptr を取り除く
	for (auto& objectList : m_gameobjects)
	{
		std::erase_if(objectList,
			[](const std::unique_ptr<GameObject>& object)
			{
				return object == nullptr || object->IsDestroyed();
			});
	}

	// 追加待ちの物を、本体の一覧へ移す。レイヤーの番号を保つため、添字で回す
	for (uint32_t layer = 0; layer < LAYERMAX; layer++)
	{
		for (auto& object : m_pendingAddObjects[layer])
		{
			m_gameobjects[layer].push_back(std::move(object));
		}

		// move の後の空の unique_ptr を捨てる
		m_pendingAddObjects[layer].clear();
	}
}

//----------------------------------------------------------------------------
//! firstLayer〜lastLayer のレイヤーの物だけを描く。firstLayer と lastLayer も含む
//----------------------------------------------------------------------------
void PlayScene::DrawGameObjects(uint64_t deltaTimeMicroseconds, int firstLayer, int lastLayer)
{
	// 奥のレイヤーから描き、手前のレイヤーで上から塗る
	for (int layer = firstLayer; layer <= lastLayer; ++layer)
	{
		for (auto& object : m_gameobjects[layer])
		{
			if (!object || object->IsDestroyed())
			{
				continue;
			}

			object->Draw(deltaTimeMicroseconds);
		}
	}
}

//----------------------------------------------------------------------------
//! .gmdl のモデルを1つ読み込み、MeshManager に登録する
//----------------------------------------------------------------------------
void PlayScene::RegisterGmdlModel(const char* meshKey, const char* modelPath)
{
	// .gmdl はコンバーターで前もって作ったファイルなので、ゲームの中ではモデルの解析をしない
	auto mesh = std::make_unique<CGmdlMesh>();
	if (!mesh->Load(modelPath))
	{
		// 読めなかった理由は CGmdlMesh::GetLastError で読める
		std::cout << "読めなかった：" << modelPath << " " << mesh->GetLastError() << std::endl;
	}

	auto meshRenderer = std::make_unique<CGmdlMeshRenderer>();
	meshRenderer->Init(*mesh);

	MeshManager::RegisterMesh<CGmdlMesh>(meshKey, std::move(mesh));
	MeshManager::RegisterMeshRenderer<CGmdlMeshRenderer>(meshKey, std::move(meshRenderer));
}
