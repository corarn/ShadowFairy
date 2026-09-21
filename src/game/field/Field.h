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
	// 地面はシーンに1枚しかなく、後で自分の頂点を書き換えるため。
	// 借り物だと書き換えが他と共有になってしまう
	CPlaneMesh planeMesh;
	CMeshRenderer planeRenderer;

	// CMeshRenderer::Draw() はマテリアルもテクスチャも設定しないので、自分で持って渡す
	CMaterial material;
	CTexture texture;

	// 地面の広さ
	static constexpr float FIELD_SIZE_X = 1000.0f;
	static constexpr float FIELD_SIZE_Z = 1000.0f;

	// 格子の分割数。凸凹にしたときの滑らかさを決める。平らな今は見た目に出ない
	static constexpr int DIVIDE_X = 10;
	static constexpr int DIVIDE_Z = 10;

	static constexpr const char* TEXTURE_PATH = "assets/texture/Grass01.jpg";
};