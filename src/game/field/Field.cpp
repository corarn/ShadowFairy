#include "Field.h"
#include <iostream>   // std::cout
#include "system/renderer.h"

Field::Field(SceneBase* scene)
	: gameobject(scene)
{
}

void Field::init()
{
	// 地面は原点から動かない
	m_srt.pos   = Vector3(0.0f, -15.0f, 0.0f);  // ここでstageの高さ決める
	m_srt.rot   = Vector3(0.0f, 0.0f, 0.0f);
	m_srt.scale = Vector3(STAGE_SCALE, STAGE_SCALE, STAGE_SCALE);

	// モデルを読んで、GPU に描かせる道具を作る（PlayScene::RegisterModel と同じ）
	stageMesh.Load(MODEL_PATH, TEXTURE_DIR);
	stageRenderer.Init(stageMesh);

	// 【仮】モデルの大きさを測る。大きさと高さを決めたら消す
	Vector3 minCorner = stageMesh.GetVertices()[0].Position;
	Vector3 maxCorner = minCorner;
	for (const VERTEX_3D& vertex : stageMesh.GetVertices())
	{
		minCorner = Vector3::Min(minCorner, vertex.Position);  // 一番小さい x,y,z を残す
		maxCorner = Vector3::Max(maxCorner, vertex.Position);  // 一番大きい x,y,z を残す
	}
	std::cout << "stage min " << minCorner.x << " " << minCorner.y << " " << minCorner.z << std::endl;
	std::cout << "stage max " << maxCorner.x << " " << maxCorner.y << " " << maxCorner.z << std::endl;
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