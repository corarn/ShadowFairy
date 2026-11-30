#pragma once
#include <vector>
#include <d3d11.h>
#include <wrl/client.h>
#include "system/CommonTypes.h"
#include "system/CTexture.h"

// 広場（世界の座標・メートル）に浮かぶ粒の親。生まれ直し・年齢・描画は親がやり、粒1つの動き方は子が決める
// 子は粒と同じ数・同じ番号で自分の値の列を持つ（親は子の値を知らない。子を足しても親は変わらない）
// カメラは知らない。粒をカメラに向けるためのビュー行列は、シーンが Draw に渡す
// 全部の粒をインスタンシングで1回の命令にまとめて描く
class WorldParticles
{
public:
	virtual ~WorldParticles() = default;

	void Update(float deltaTimeSeconds);
	void Draw(const Matrix4x4& viewMatrix);  // 建物に隠れるよう、3D の物を描いて深さが決まった後に呼ぶ
	void Dispose();

protected:
	// 粒の重ね方。光る粒は足し算、光らない粒（花びら）は明るい床の上で白く飛ばないよう、ふつうに重ねる
	enum class ParticleBlend
	{
		Additive,    // 足し算（重なるほど明るく光る）
		AlphaBlend,  // 下の色に、透明度のぶんだけかぶせる
	};

	// 粒1つの、描くのに要る値（どの子でも同じ）
	struct Particle
	{
		Vector3 m_position = Vector3(0.0f, 0.0f, 0.0f);
		float   m_size     = 0.0f;                           // 四角の一辺
		Color   m_color    = Color(1.0f, 1.0f, 1.0f, 1.0f);  // 色だけ使う（濃さは m_alpha）
		float   m_alpha    = 0.0f;

		float m_rotationRadians = 0.0f;  // 画面の中で回す角度（カメラから見て時計の針のように回る）
		float m_widthScale      = 1.0f;  // 横幅の倍率。縮めると裏返る・羽ばたくように見える

		float m_ageSeconds  = 0.0f;  // 親が進める
		float m_lifeSeconds = 1.0f;  // 子が Respawn で決める
	};

	// 子の Init から呼ぶ。中で子の Respawn と Move を呼ぶので、子は自分の列を先に count 個にしておく
	// 重ね方は作ったあと変わらないので、ここで1回だけ受け取る
	void CreateParticles(int count, const char* texturePath, ParticleBlend blend);

	Particle& GetParticle(int index);
	int GetParticleCount() const;

	// 子が全員使うので親に1つだけ置く
	static float RandomRange(float min, float max);
	static Vector3 RandomPointInCylinder  // 円柱の中にむらなく1点（真ん中に集まらない）
	(
		float centerX,
		float centerZ,
		float radius,
		float minHeight,
		float maxHeight
	);

	// index 番目を、生まれたばかりの粒にする（年齢は親が 0 にしてから呼ぶ。一生・大きさ・色も子が決める）
	virtual void Respawn(int index) = 0;

	// index 番目を1フレームぶん動かし、位置と濃さを決める（生まれ直した直後にも呼ぶ）
	virtual void Move(int index, float deltaTimeSeconds) = 0;

private:
	// GPU に渡す粒1つぶん（worldParticlesVS.hlsl の ParticleInstance と同じ並び・48バイト）
	struct InstanceData
	{
		Vector3 m_center          = Vector3(0.0f, 0.0f, 0.0f);
		float   m_size            = 0.0f;
		Color   m_color           = Color(1.0f, 1.0f, 1.0f, 1.0f);  // 色と濃さ
		float   m_rotationRadians = 0.0f;
		float   m_widthScale      = 1.0f;
		Vector2 m_padding         = Vector2(0.0f, 0.0f);            // 16バイトにそろえるための空き
	};

	std::vector<Particle> m_particles;
	std::vector<InstanceData> m_instances;  // 毎フレーム作り直さないよう持っておく

	CTexture m_texture;  // 1つの子の粒は全部同じ画像

	ParticleBlend m_blend = ParticleBlend::Additive;

	// インスタンシング用（借り物の CShader は頂点バッファがある前提なので自分で持つ）
	Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_pixelShader;
	Microsoft::WRL::ComPtr<ID3D11Buffer>             m_instanceBuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_instanceView;

	// 深さは比べるが書かない（書くと、手前の粒の透明なすみが奥の粒を四角く消す）
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthTestOnlyState;

	void RespawnParticle(int index);  // 年齢を 0 にしてから子の Respawn を呼ぶ
	void CreateGpuResources();
};
