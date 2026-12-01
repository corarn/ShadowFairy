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
#include "system/scenemanager.h"   // SceneManager::SetCurrentScene
#include <iostream>
#include <chrono>
#include <string>

namespace
{
	// 羽なし体
	constexpr const char* PLAYER_MODEL_PATH            = "assets/model/ShadowFairy_R5/ShadowFairy_R5_Body.gmdl";
	// 羽は付け根が原点なので、回すと付け根が軸になる
	constexpr const char* PLAYER_WING_LEFT_MODEL_PATH  = "assets/model/ShadowFairy_R5/ShadowFairy_R5_WingL.gmdl";
	constexpr const char* PLAYER_WING_RIGHT_MODEL_PATH = "assets/model/ShadowFairy_R5/ShadowFairy_R5_WingR.gmdl";
	
	// レイヤー：0=背景 1=敵 2=プレイヤー 3=UI
	constexpr int PLAYER_LAYER = 2;

	// 原点をはさんで左右に置く
	constexpr float PLAYER_START_OFFSET_X = 2.0f;

	constexpr const char* RING_MODEL_PATH = "assets/model/obj/cylinder.gmdl";
	constexpr int         RING_LAYER      = 2;

	// 敵モデル
	constexpr const char* ENEMY_MODEL_PATH = "assets/model/enemy01_model/enemy01.gmdl";

	// 地面は一番奥（先に描いて上から塗り重ねる）
	constexpr int FIELD_LAYER = 0;

	// HPバーは一番手前（3D を全部描いた後に重ねる）
	constexpr int HP_BAR_LAYER = 3;

	// ステージの床の明るさと、円のなめらかさ
	// 色は大理石の画像で決まるので、ここは画像に掛ける明るさ。月の光が強いので 1.0 だと床が白く飛ぶ。暗すぎると黒いプレイヤーが床に溶けるので、大理石が明るい灰色に見えるくらいにした
	const Color   FLOOR_COLOR    = Color(0.25f, 0.25f, 0.25f, 1.0f);
	constexpr int FLOOR_DIVISION = 64;                                  // ふちの角の数

	// 広場全体の光の粒。タイトルの AMBIENT_LIGHTS を、1m＝約100ピクセル（プレイ画面の写真から目で測った値）でメートルに直した
	// 数と濃さは、タイトルのまま広さに合わせた 300個・0.35〜0.9 だと雪に見えたので、半分の数と薄めの濃さにして落ち着かせた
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

	// 空中でまたたく星。多いとまたたきではなく、ちらつきに見えるので、光の点より少なくする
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

	// 上から落ちてくる花びら。多いと敵が見えにくくなるので少なめ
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

	// 広場をふらふら飛ぶ光る蝶。目を引くので、数は少なく（多いとプレイヤーや敵から目がそれる）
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

	m_ambientLights.Init(AMBIENT_LIGHTS);
	m_twinklingStars.Init(TWINKLING_STARS);
	m_fallingPetals.Init(FALLING_PETALS);
	m_flutteringButterflies.Init(FLUTTERING_BUTTERFLIES);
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

	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;
	m_ambientLights.Update(deltaTimeSeconds);
	m_twinklingStars.Update(deltaTimeSeconds);
	m_fallingPetals.Update(deltaTimeSeconds);
	m_flutteringButterflies.Update(deltaTimeSeconds);
}

void PlayScene::Draw(uint64_t deltaTimeMicroseconds)
{
	// ビュー行列と射影行列を GPU へ（これより前に描かない）
	m_camera->Draw();

	// 全部このシェーダーで描く（オブジェクトごとに言い直さない）
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();

	// 3D の物（地面〜プレイヤーとリング）
	DrawGameObjects(deltaTimeMicroseconds, FIELD_LAYER, PLAYER_LAYER);

	// 光の粒は 3D の後・UI の前（HpBar・EnemyHpBar が行列を 2D に書き換えるので、UI の後だと広場に出ない）
	const Matrix4x4 viewMatrix = m_camera->GetViewMatrix();
	m_ambientLights.Draw(viewMatrix);
	m_twinklingStars.Draw(viewMatrix);
	m_fallingPetals.Draw(viewMatrix);
	m_flutteringButterflies.Draw(viewMatrix);

	// UI（HP バー）
	DrawGameObjects(deltaTimeMicroseconds, HP_BAR_LAYER, HP_BAR_LAYER);
}

void PlayScene::Dispose()
{
	m_ambientLights.Dispose();
	m_twinklingStars.Dispose();
	m_fallingPetals.Dispose();
	m_flutteringButterflies.Dispose();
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

	RegisterGmdlModel(Player::MESH_KEY,            PLAYER_MODEL_PATH);
	RegisterGmdlModel(Player::WING_LEFT_MESH_KEY,  PLAYER_WING_LEFT_MODEL_PATH);
	RegisterGmdlModel(Player::WING_RIGHT_MESH_KEY, PLAYER_WING_RIGHT_MODEL_PATH);

	RegisterGmdlModel(RingWeapon::MESH_KEY, RING_MODEL_PATH);

	RegisterGmdlModel(Enemy::MESH_KEY, ENEMY_MODEL_PATH);

	// ステージの部品（名前をそのまま MeshManager のキーにする）
	for (const char* modelName : Field::MODEL_NAMES)
	{
		const std::string modelPath = std::string(Field::MODEL_FOLDER) + modelName + ".gmdl";
		RegisterGmdlModel(modelName, modelPath.c_str());
	}

	// ステージの床（.gmdl ではないので、先生の円柱を薄くして作る）
	auto floorMesh = std::make_unique<CCylinderMesh>();
	floorMesh->Init(FLOOR_DIVISION, Field::FLOOR_RADIUS, Field::FLOOR_THICKNESS, FLOOR_COLOR);
	auto floorRenderer = std::make_unique<CMeshRenderer>();
	floorRenderer->Init(*floorMesh);
	MeshManager::RegisterMesh<CCylinderMesh>(Field::FLOOR_MESH_KEY, std::move(floorMesh));
	MeshManager::RegisterMeshRenderer<CMeshRenderer>(Field::FLOOR_MESH_KEY, std::move(floorRenderer));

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

void PlayScene::DrawGameObjects(uint64_t deltaTimeMicroseconds, int firstLayer, int lastLayer)
{
	// 奥のレイヤーから描いて手前で上書きする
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