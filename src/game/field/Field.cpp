#include "Field.h"
#include <cassert>
#include "system/renderer.h"

Field::Field(SceneBase* scene)
	: gameobject(scene)
{
}

void Field::init()
{
	// 地面は原点から動かない
	m_srt.pos   = Vector3(0.0f, 0.0f, 0.0f);
	m_srt.rot   = Vector3(0.0f, 0.0f, 0.0f);
	m_srt.scale = Vector3(1.0f, 1.0f, 1.0f);

	// 地面はテカらせないので Specular は 0
	MATERIAL setting;
	setting.Ambient       = Color(0, 0, 0, 0);
	setting.Diffuse       = Color(1, 1, 1, 1);
	setting.Emission      = Color(0, 0, 0, 0);
	setting.Specular      = Color(0, 0, 0, 0);
	setting.Shiness       = 0;
	setting.TextureEnable = true;
	material.Create(setting);

	// パスの打ち間違いはコンパイルで止まらないので、ここで止める
	const bool textureLoaded = texture.Load(TEXTURE_PATH);
	assert(textureLoaded == true);

	// 最後の true = XZ平面（false だと壁のように立つ）
	planeMesh.Init
	(
		DIVIDE_X, DIVIDE_Z,
		FIELD_SIZE_X_M, FIELD_SIZE_Z_M,
		Color(1, 1, 1, 1),
		Vector3(0, 1, 0),
		true
	);

	planeRenderer.Init(planeMesh);
}

void Field::update(uint64_t deltatime)
{
	// 地面は動かない
}

void Field::draw(uint64_t deltatime)
{
	Matrix4x4 worldMatrix = m_srt.GetMatrix();
	Renderer::SetWorldMatrix(&worldMatrix);

	// シェーダーは PlayScene が設定済み。地面だけのものを渡す
	material.SetGPU();
	texture.SetGPU();

	planeRenderer.Draw();
}

void Field::dispose()
{
}