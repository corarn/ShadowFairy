#include "Enemy.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"

Enemy::Enemy(SceneBase* scene)
	: gameobject(scene)
{

}

void Enemy::init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	meshRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
}

void Enemy::update(uint64_t deltatime)
{

}

void Enemy::draw(uint64_t deltatime)
{
	if (meshRenderer == nullptr)
	{
		return;
	}

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);  // 自分がどこにいるかをGPUへ
	meshRenderer->Draw();
}

void Enemy::dispose()
{

}


void Enemy::SetPlayers(Player* left, Player* right)
{
	// 2体を覚えておく
	leftFairy = left;
	rightFairy = right;
}