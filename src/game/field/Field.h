#pragma once
#include "gameobject/gameobject.h"
class CMeshRenderer;

class Field : public GameObject
{
public:
	explicit Field(SceneBase* scene);

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	static constexpr const char* MESH_KEY = "Field";  // PlayScene がこの名前でモデルを預ける

	// 戦う広場（魔法陣のまわり）。敵を出す範囲に使う。ステージを変えたら測り直す
	static constexpr float ARENA_CENTER_X = -1.6f;  // 魔法陣の中心
	static constexpr float ARENA_CENTER_Z = 4.2f;
	static constexpr float ARENA_RADIUS   = 14.0f;  // 一番近いふちが約15.5m。体の太さのぶん内側

private:
	// 描画に使うモデル（持ち主は MeshManager）
	CMeshRenderer* m_meshRenderer = nullptr;
}; 