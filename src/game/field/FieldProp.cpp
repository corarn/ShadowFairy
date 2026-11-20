#include "FieldProp.h"
#include "system/renderer.h"
#include "system/meshmanager.h"
#include "system/CShader.h"
#include "game/common/ShaderKeys.h"

FieldProp::FieldProp(SceneBase* scene) 
	: GameObject(scene)
{
}

void FieldProp::Init()
{
	// どのモデルかはPlaceで決まる
	// （AddGameObject は Init を先に呼ぶので、ここではまだ分からない）
}

void FieldProp::Update(uint64_t deltaTimeMicroseconds)
{
	// 置いた小物は動かない
}

void FieldProp::Draw(uint64_t deltaTimeMicroseconds)
{
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	const char* shaderKey = m_isGlowing ? STAGE_GLOW_SHADER_KEY : STAGE_SHADER_KEY;
	ShaderManager::getShader<CShader>(shaderKey)->SetGPU();

	Matrix4x4 worldMatrix = m_srt.GetMatrix();
	Renderer::SetWorldMatrix(&worldMatrix);
	m_meshRenderer->Draw();

	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();  // 戻さないと、このあとに描く敵やプレイヤーまで月の光で描かれる
}

void FieldProp::Dispose()
{
}

void FieldProp::Place(const char* meshKey, const Vector3& position, float yawRadians, float scale)
{
	m_srt.pos   = position;
	m_srt.rot   = Vector3(0.0f, yawRadians, 0.0f);
	m_srt.scale = Vector3(scale, scale, scale);

	m_meshRenderer = MeshManager::getRenderer<CMeshRenderer>(meshKey);
}

void FieldProp::StretchX(float ratio)
{
	m_srt.scale.x *= ratio;
}

void FieldProp::SetGlowing(bool isGlowing)
{
	m_isGlowing = isGlowing;
}
