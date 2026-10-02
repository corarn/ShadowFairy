#pragma once
#include "gameobject/gameobject.h"
#include "system/CPlaneMesh.h"
#include "system/CMeshRenderer.h"
#include "system/CMaterial.h"
#include "system/CTexture.h"
 
class Field : public gameobject
{
public:
	explicit Field(SceneBase* scene) : gameobject(scene)
	{
	}

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

private:
	// 地面は Field しか使わないので、MeshManager に預けず自分で持つ
	CPlaneMesh planeMesh;
	CMeshRenderer planeRenderer;

	// CMeshRenderer::Draw() はマテリアルもテクスチャも設定しないので自分で渡す
	CMaterial material;
	CTexture texture;

	// 地面の広さ
	static constexpr float FIELD_SIZE_X_M = 100.0f;
	static constexpr float FIELD_SIZE_Z_M = 100.0f;

	// 格子の分割数（平らなら見た目は変わらない）
	static constexpr int DIVIDE_X = 10;
	static constexpr int DIVIDE_Z = 10;

	static constexpr const char* TEXTURE_PATH = "assets/texture/Grass01.jpg";
};