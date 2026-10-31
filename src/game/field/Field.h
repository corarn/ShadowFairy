#pragma once
#include "gameobject/gameobject.h"
#include "system/CStaticMesh.h"
#include "system/CStaticMeshRenderer.h"

class Field : public GameObject
{
public:
	explicit Field(SceneBase* scene);

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	// 戦う広場（魔法陣のまわり）。敵を出す範囲に使う。ステージを変えたら測り直す
	static constexpr float ARENA_CENTER_X = -1.6f;  // 魔法陣の中心
	static constexpr float ARENA_CENTER_Z = 4.2f;
	static constexpr float ARENA_RADIUS   = 14.0f;  // 一番近いふちが約15.5m。体の太さのぶん内側

private:
	// 地面は Field しか使わないので、MeshManager に預けず自分で持つ
	CStaticMesh m_stageMesh;
	CStaticMeshRenderer m_stageRenderer;

	static constexpr const char* MODEL_PATH        = "assets/model/stage model/stagemodel.fbx";
	static constexpr const char* TEXTURE_DIRECTORY = "assets/model/stage model";

	static constexpr float STAGE_SCALE        = 65.0f;
	static constexpr float STAGE_FLOOR_HEIGHT = 0.23f;  // モデルの中での床の高さ。この分だけ下げて床を y=0 に合わせる
}; 