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
	// メッシュを MeshManager から借りずに自分で持つ
	// 地面は Field しか使わないので、共有の置き場に預ける必要がない
	CPlaneMesh planeMesh;
	CMeshRenderer planeRenderer;

	// CMeshRenderer::Draw() はマテリアルもテクスチャも設定しないので、自分で持って渡す
	CMaterial material;
	CTexture texture;

	// 地面の広さ
	static constexpr float FIELD_SIZE_X_M = 100.0f;
	static constexpr float FIELD_SIZE_Z_M = 100.0f;

	// 格子の分割数。平らな地面では見た目に出ない
	static constexpr int DIVIDE_X = 10;
	static constexpr int DIVIDE_Z = 10;

	static constexpr const char* TEXTURE_PATH = "assets/texture/Grass01.jpg";
};