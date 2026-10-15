#pragma once
#include "gameobject/gameobject.h"
#include "system/CStaticMesh.h"
#include "system/CStaticMeshRenderer.h"

class Field : public gameobject
{
public:
	explicit Field(SceneBase* scene);

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

private:
	// 地面は Field しか使わないので、MeshManager に預けず自分で持つ
	CStaticMesh m_stageMesh;
	CStaticMeshRenderer m_stageRenderer;

	static constexpr const char* MODEL_PATH  = "assets/model/stage model/stagemodel.fbx";
	static constexpr const char* TEXTURE_DIR = "assets/model/stage model";

	static constexpr float STAGE_SCALE        = 65.0f;
	static constexpr float STAGE_FLOOR_HEIGHT = 0.23f;  // モデルの中での床の高さ。この分だけ下げて床を y=0 に合わせる
}; 