//----------------------------------------------------------------------------
//! @file  FieldProp.cpp
//! @brief ステージに置く部品 FieldProp の実装
//----------------------------------------------------------------------------
#include "FieldProp.h"
#include "system/renderer.h"
#include "system/meshmanager.h"
#include "system/CShader.h"
#include "game/common/ShaderKeys.h"

//----------------------------------------------------------------------------
//! 所有者のシーンを指定した生成
//----------------------------------------------------------------------------
FieldProp::FieldProp(SceneBase* scene)
	: GameObject(scene)
{
}

//----------------------------------------------------------------------------
//! 何もしない。モデルは Place で決める
//----------------------------------------------------------------------------
void FieldProp::Init()
{
}

//----------------------------------------------------------------------------
//! 何もしない。置いた部品は動かない
//----------------------------------------------------------------------------
void FieldProp::Update(uint64_t deltaTimeMicroseconds)
{
}

//----------------------------------------------------------------------------
//! 照らし方に合ったシェーダーで、モデルを描く
//----------------------------------------------------------------------------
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

	// 元のシェーダーに戻さないと、この後に描く敵やプレイヤーまで、月の光で描かれる
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();
}

//----------------------------------------------------------------------------
//! 何もしない。モデルの持ち主は MeshManager
//----------------------------------------------------------------------------
void FieldProp::Dispose()
{
}

//----------------------------------------------------------------------------
//! モデルと、位置・向き・大きさを決める
//----------------------------------------------------------------------------
void FieldProp::Place(const char* meshKey, const Vector3& position, float yawRadians, float scale)
{
	m_srt.pos   = position;
	m_srt.rot   = Vector3(0.0f, yawRadians, 0.0f);
	m_srt.scale = Vector3(scale, scale, scale);

	m_meshRenderer = MeshManager::getRenderer<CMeshRenderer>(meshKey);
}

//----------------------------------------------------------------------------
//! X の向きの長さだけを伸ばす。手すりを、円に沿ってすき間なく並べるため
//----------------------------------------------------------------------------
void FieldProp::StretchX(float ratio)
{
	m_srt.scale.x *= ratio;
}

//----------------------------------------------------------------------------
//! 自分で光るかを決める
//----------------------------------------------------------------------------
void FieldProp::SetGlowing(bool isGlowing)
{
	m_isGlowing = isGlowing;
}
