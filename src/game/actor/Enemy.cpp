#include "Enemy.h"
#include "Player.h"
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
	leftFairy  = left;
	rightFairy = right;
}

Player* Enemy::FindNearestPlayer() const
{
	// 2体がそろうまでは選べない
	if (leftFairy == nullptr || rightFairy == nullptr)
	{
		return nullptr;
	}

	const Vector3 enemyPos = getSRT().pos;

	// 敵から左右の猫への矢印。猫は浮いて上下しているだけなので、高さは見ない
	Vector3 toLeft  = leftFairy ->getSRT().pos - enemyPos;
	Vector3 toRight = rightFairy->getSRT().pos - enemyPos;
	toLeft.y  = 0.0f;
	toRight.y = 0.0f;

	// 比べるだけなので2乗のままでいい（平方根を省ける）
	if (toLeft.LengthSquared() <= toRight.LengthSquared())
	{
		return leftFairy;
	}
	return rightFairy;
}