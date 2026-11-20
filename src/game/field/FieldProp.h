#pragma once
#include "gameobject/gameobject.h"

class CMeshRenderer;

class FieldProp : public GameObject
{
public:
	explicit FieldProp(SceneBase* scene);

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	void Place(const char* meshKey, const Vector3& position, float yawRadians, float scale);
	void StretchX(float ratio);  // 手すりを円に沿ってすき間なく並べるため、長さだけ伸ばす
	void SetGlowing(bool isGlowing);

	static constexpr const char* STAGE_SHADER_KEY      = "StageShader";      // 月の光で照らす
	static constexpr const char* STAGE_GLOW_SHADER_KEY = "StageGlowShader";  // 自分で光る（光を受けない）

private:
	// 描画に使うモデル
	CMeshRenderer* m_meshRenderer = nullptr;

	bool m_isGlowing = false;
};