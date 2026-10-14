#include "Field.h"
#include <iostream>   // std::cout
#include "system/renderer.h"

Field::Field(SceneBase* scene)
	: gameobject(scene)
{
}

void Field::init()
{
	// 床が y=0 に来るように下げる（プレイヤーも敵も y=0 を地面として動いている）
	m_srt.pos   = Vector3(0.0f, -STAGE_FLOOR_HEIGHT * STAGE_SCALE, 0.0f);
	m_srt.rot   = Vector3(0.0f, 0.0f, 0.0f);
	m_srt.scale = Vector3(STAGE_SCALE, STAGE_SCALE, STAGE_SCALE);

	// モデルを読んで、GPU に描かせる道具を作る（PlayScene::RegisterModel と同じ）
	stageMesh.Load(MODEL_PATH, TEXTURE_DIR);
	stageRenderer.Init(stageMesh);
}

void Field::update(uint64_t deltatime)
{
	// 地面は動かない
}

void Field::draw(uint64_t deltatime)
{
	Matrix4x4 worldMatrix = m_srt.GetMatrix();
	Renderer::SetWorldMatrix(&worldMatrix);

	// マテリアルとテクスチャは CStaticMeshRenderer が自分で設定（敵と同じ）
	stageRenderer.Draw();
}

void Field::dispose()
{
}