#include "PlayScene.h"
#include "system/meshmanager.h"
#include "system/CStaticMesh.h"
#include "system/CStaticMeshRenderer.h"
#include "system/CShader.h"
#include "game/actor/Player.h"
#include "system/Inputmanager.h"   // DIK_W などのキー定数を使うため

namespace
{
	// シェーダーとモデルの登録キー
	constexpr const char* SHADER_3D_KEY = "Shader3D";

	constexpr const char* PLAYER_MODEL_PATH = "assets/model/obj/player.obj";
	constexpr const char* MODEL_TEXTURE_DIR = "assets/model/obj/";

	// 描画順のレイヤー。0=背景 1=敵 2=プレイヤー 3=UI を想定している
	constexpr int PLAYER_LAYER = 2;

	// 2体の初期位置。原点をはさんで左右に置く
	constexpr float FAIRY_START_OFFSET_X = 20.0f;
}


PlayScene::PlayScene()
{
}

void PlayScene::init()
{
	// 原点を斜め上から見下ろす位置に置く
	camera = std::make_unique<FreeCamera>
		(
			Vector3(0, 30, -100),  // カメラの位置
			Vector3(0, 0, 0),      // 注視点（どこを見るか）
			Vector3(0, 1, 0)       // 上方向（Y軸プラスが上）
		);

	LoadResources();

	// 左手用の妖精。キーを渡すのは init の後（addGameObject の中で init は済んでいる）
	Player* leftFairy = addGameObject<Player>(PLAYER_LAYER);
	leftFairy->SetMoveKeys(DIK_W, DIK_S, DIK_A, DIK_D);
	leftFairy->setPosition(Vector3(-FAIRY_START_OFFSET_X, 0.0f, 0.0f));

	// 右手用の妖精。同じクラスから作り、違うキーを渡すだけで別々に動く
	Player* rightFairy = addGameObject<Player>(PLAYER_LAYER);
	rightFairy->SetMoveKeys(DIK_UP, DIK_DOWN, DIK_LEFT, DIK_RIGHT);
	rightFairy->setPosition(Vector3(FAIRY_START_OFFSET_X, 0.0f, 0.0f));
}

void PlayScene::LoadResources()
{
	// 頂点ライティング用のシェーダー。３Dモデルはこれで描く。
	auto shader = std::make_unique<CShader>();
	shader->Create("shader/vertexLightingVS.hlsl", "shader/vertexLightingPS.hlsl");
	ShaderManager::RegisterShader<CShader>(SHADER_3D_KEY, std::move(shader));

	// モデルのデータ本体
	auto mesh = std::make_unique<CStaticMesh>();
	mesh->Load(PLAYER_MODEL_PATH, MODEL_TEXTURE_DIR);

	// そのデータをGPUに描かせるための道具
	auto meshRenderer = std::make_unique<CStaticMeshRenderer>();
	meshRenderer->Init(*mesh);

	// 名前で引けるように預ける。2体が同じモデルを共有するので、読み込みは１回きりで済む
	MeshManager::RegisterMesh<CStaticMesh>(Player::MESH_KEY, std::move(mesh));
	MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(Player::MESH_KEY, std::move(meshRenderer));
}

void PlayScene::update(uint64_t deltatime)
{
	UpdateGameObjects(deltatime);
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