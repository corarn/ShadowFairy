#include "Field.h"
#include "system/renderer.h"

namespace
{
	constexpr const char* MODEL_PATH        = "assets/model/stage model/stagemodel.fbx";
	constexpr const char* TEXTURE_DIRECTORY = "assets/model/stage model";

	constexpr float STAGE_SCALE        = 65.0f;
	constexpr float STAGE_FLOOR_HEIGHT = 0.23f;  // モデルの中での床の高さ。この分だけ下げて床を y=0 に合わせる
}

Field::Field(SceneBase* scene)
	: GameObject(scene)
{
}

void Field::Init()
{
	// 床が y=0 に来るように下げる（プレイヤーも敵も y=0 を地面として動いている）
	m_srt.pos   = Vector3(0.0f, -STAGE_FLOOR_HEIGHT * STAGE_SCALE, 0.0f);
	m_srt.rot   = Vector3(0.0f, 0.0f, 0.0f);
	m_srt.scale = Vector3(STAGE_SCALE, STAGE_SCALE, STAGE_SCALE);

	// モデルを読んで、GPU に描かせる道具を作る（PlayScene::RegisterModel と同じ）
	m_stageMesh.Load(MODEL_PATH, TEXTURE_DIRECTORY);
	m_stageRenderer.Init(m_stageMesh);
}

void Field::Update(uint64_t deltaTimeMicroseconds)
{
	// 地面は動かない
}

void Field::Draw(uint64_t deltaTimeMicroseconds)
{
	Matrix4x4 worldMatrix = m_srt.GetMatrix();
	Renderer::SetWorldMatrix(&worldMatrix);

	// マテリアルとテクスチャは CStaticMeshRenderer が自分で設定（敵と同じ）
	m_stageRenderer.Draw();
}

void Field::Dispose()
{
}