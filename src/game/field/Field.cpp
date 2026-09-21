#include "Field.h"
#include <cassert>
#include "system/renderer.h"

void Field::init()
{
	// 地面は原点から動かない。だから update では何もしない
	m_srt.pos   = Vector3(0.0f, 0.0f, 0.0f);
	m_srt.rot   = Vector3(0.0f, 0.0f, 0.0f);
	m_srt.scale = Vector3(1.0f, 1.0f, 1.0f);

	// 光の当たり方。地面はテカらせたくないので Specular は０のまま
	MATERIAL setting;
	setting.Ambient       = Color(0, 0, 0, 0);
	setting.Diffuse       = Color(1, 1, 1, 1);
	setting.Emission      = Color(0, 0, 0, 0);
	setting.Specular      = Color(0, 0, 0, 0);
	setting.Shiness       = 0;
	setting.TextureEnable = true;
	material.Create(setting);

	// パスを打ち間違えても文字列はコンパイルで止まらない。ここで気づけるようにする
	const bool textureLoaded = texture.Load(TEXTURE_PATH);
	assert(textureLoaded == true);

	// 最後の true が「XZ平面として作る」の意味。false だと壁のように立ってしまう
	planeMesh.Init
	(
		DIVIDE_X, DIVIDE_Z,
		FIELD_SIZE_X, FIELD_SIZE_Z,
		Color(1, 1, 1, 1),
		Vector3(0, 1, 0),
		true
	);

	planeRenderer.Init(planeMesh);
}

void Field::update(uint64_t deltatime)
{
	// 地面は動かない。凸凹にするのも init で1回やれば済む
}

void Field::draw(uint64_t deltatime)
{
	Matrix4x4 worldMatrix = m_srt.GetMatrix();
	Renderer::SetWorldMatrix(&worldMatrix);

	// シェーダーは PlayScene が１回設定済み。ここでは地面だけのものを渡す
	material.SetGPU();
	texture.SetGPU();

	planeRenderer.Draw();
}

void Field::dispose()
{
}