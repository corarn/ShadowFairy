#pragma once
#include "gameobject/gameobject.h"
#include "system/CTexture.h"

class CMeshRenderer;

// 広場の床（大理石）。床の円い板（PlayScene が作って MeshManager に預ける）に、大理石の画像を広場の座標で敷きつめる
// 月の光は FieldProp と同じ。FieldProp と分けたのは、床だけ画像を使い、シェーダーも画像を読むものに替えるから
class StoneFloor : public GameObject
{
public:
	explicit StoneFloor(SceneBase* scene);

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	static constexpr const char* FLOOR_SHADER_KEY = "StageFloorShader";  // 月の光で照らし、大理石の画像を読む

private:
	CMeshRenderer* m_meshRenderer = nullptr;  // 持ち主は MeshManager

	CTexture m_texture;
};
