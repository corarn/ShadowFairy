//----------------------------------------------------------------------------
//! @file   WorldParticles.h
//! @brief  広場に浮かぶ粒の基底クラス WorldParticles の宣言
//! @detail 光の粒・花びら・蝶など、広場の空中に浮かぶ粒で共通する処理をまとめます。
//----------------------------------------------------------------------------
#pragma once
#include <vector>                  // 値メンバーの型 std::vector
#include <d3d11.h>                 // 値メンバーの型 ID3D11VertexShader など
#include <wrl/client.h>            // 値メンバーの型 Microsoft::WRL::ComPtr
#include "system/CommonTypes.h"    // 値メンバーの型 Vector3・Color
#include "system/CTexture.h"       // 値メンバーの型 CTexture

//============================================================================
//! 広場（ワールド座標、メートル）に浮かぶ粒の基底クラス
//! @detail 出し直し・経過時間・描画は基底クラスで行い、粒1つの動き方は派生クラスで決めます。
//!         派生クラスは、粒と同じ数・同じ番号で自分の値の配列を持ちます。
//!         基底クラスは派生クラスの値を知らないため、派生クラスを足しても基底クラスは変わりません。
//============================================================================
class WorldParticles
{
public:
	//--------------------------------------------------------------
	//! @name 初期化と後片付け
	//--------------------------------------------------------------
	//!@{

	//  派生クラスで継承して使うため、virtual にする
	virtual ~WorldParticles() = default;

	//!@}
	//--------------------------------------------------------------
	//! @name 更新と描画
	//--------------------------------------------------------------
	//!@{

	//  全部の粒の経過時間を進め、寿命が来た粒を出し直し、動かす
	//! @param [in] deltaTimeSeconds 前のフレームからの経過時間（秒）
	void Update(float deltaTimeSeconds);

	//  全部の粒を、インスタンシングで1回の命令にまとめて描く
	//! @param [in] viewMatrix 粒をカメラに向けるためのビュー行列。このクラスはカメラを知らないため、シーンから渡す
	//! @detail 粒を建物に隠すため、3D の物を描いて深度が決まった後に呼びます。
	void Draw(const Matrix4x4& viewMatrix);

	//!@}
	//--------------------------------------------------------------
	//! @name 初期化と後片付け
	//--------------------------------------------------------------
	//!@{

	//  GPU に作ったものを手放す
	void Dispose();

	//!@}

protected:
	//--------------------------------------------------------------
	//! 粒の重ね方
	//! @detail 光る粒は加算にします。光らない粒（花びら）は、明るい床の上で白く飛ばないよう、ふつうに重ねます。
	//--------------------------------------------------------------
	enum class ParticleBlend
	{
		Additive,      //!< 加算。重なるほど明るく光る
		AlphaBlend,    //!< 下の色に、透明度のぶんだけ重ねる
	};

	//--------------------------------------------------------------
	//! 粒1つの、描くのに必要な値。どの派生クラスでも同じ
	//--------------------------------------------------------------
	struct Particle
	{
		Vector3 m_position = Vector3(0.0f, 0.0f, 0.0f);        //!< 中心の位置（メートル）
		float   m_size     = 0.0f;                             //!< 四角形の1辺の長さ（メートル）
		Color   m_color    = Color(1.0f, 1.0f, 1.0f, 1.0f);    //!< 色だけを使う。濃さは m_alpha
		float   m_alpha    = 0.0f;                             //!< 濃さ

		//! 画面の中で回す角度。カメラから見て、時計の針のように回る
		float m_rotationRadians = 0.0f;

		//! 横幅の倍率。縮めると、裏返る、または羽ばたくように見える
		float m_widthScale      = 1.0f;

		float m_ageSeconds  = 0.0f;    //!< 出てからの時間（秒）。基底クラスで進める
		float m_lifeSeconds = 1.0f;    //!< 寿命（秒）。派生クラスの Respawn で決める
	};

	//--------------------------------------------------------------
	//! @name 派生クラスから呼ぶ処理
	//--------------------------------------------------------------
	//!@{

	//  粒と GPU に送る準備を作る。派生クラスの Init から呼ぶ
	//! @param [in] count       粒の数
	//! @param [in] texturePath 粒の画像のパス
	//! @param [in] blend       粒の重ね方。作った後は変わらないため、ここで1回だけ指定する
	//! @detail 中で派生クラスの Respawn と Move を呼びます。派生クラスは、自分の配列を先に count 個にしておきます。
	void CreateParticles(int count, const char* texturePath, ParticleBlend blend);

	//  index 番目の粒
	//! @param  [in] index 粒の番号
	//! @return 書き換えられる粒
	Particle& GetParticle(int index);

	//  粒の数
	int GetParticleCount() const;

	//  min 以上 max 未満のランダムな数。派生クラスの全部で使うため、基底クラスに1つだけ置く
	//! @param  [in] min 一番小さい値
	//! @param  [in] max 一番大きい値（この値は出ない）
	//! @return min 以上 max 未満の数
	static float RandomRange(float min, float max);

	//  円柱の中のランダムな1点。円柱の中心に集まらず、むらなく散らばる
	//! @param  [in] centerX   円柱の中心の X
	//! @param  [in] centerZ   円柱の中心の Z
	//! @param  [in] radius    円柱の半径
	//! @param  [in] minHeight 一番低い高さ
	//! @param  [in] maxHeight 一番高い高さ
	//! @return 円柱の中の1点
	static Vector3 RandomPointInCylinder
	(
		float centerX,
		float centerZ,
		float radius,
		float minHeight,
		float maxHeight
	);

	//!@}
	//--------------------------------------------------------------
	//! @name 派生クラスで決める動き
	//--------------------------------------------------------------
	//!@{

	//  index 番目を、出たばかりの粒にする
	//! @param [in] index 粒の番号
	//! @detail 経過時間は基底クラスで 0 にしてから呼びます。寿命・大きさ・色も派生クラスで決めます。
	virtual void Respawn(int index) = 0;

	//  index 番目を1フレームぶん動かし、位置と濃さを決める
	//! @param [in] index            粒の番号
	//! @param [in] deltaTimeSeconds 前のフレームからの経過時間（秒）
	//! @detail 出し直した直後にも呼びます。
	virtual void Move(int index, float deltaTimeSeconds) = 0;

	//!@}

private:
	//--------------------------------------------------------------
	//! GPU に送る粒1つぶんの値
	//! @detail worldParticlesVS.hlsl の ParticleInstance と同じ並びで、48 バイトです。
	//--------------------------------------------------------------
	struct InstanceData
	{
		Vector3 m_center          = Vector3(0.0f, 0.0f, 0.0f);        //!< 中心の位置（メートル）
		float   m_size            = 0.0f;                             //!< 四角形の1辺の長さ（メートル）
		Color   m_color           = Color(1.0f, 1.0f, 1.0f, 1.0f);    //!< 色と濃さ
		float   m_rotationRadians = 0.0f;                             //!< 画面の中で回す角度
		float   m_widthScale      = 1.0f;                             //!< 横幅の倍率
		Vector2 m_padding         = Vector2(0.0f, 0.0f);              //!< 16 バイトにそろえるための空き
	};

	//--------------------------------------------------------------
	//! @name 粒と画像
	//--------------------------------------------------------------
	//!@{

	std::vector<Particle> m_particles;        //!< 全部の粒
	std::vector<InstanceData> m_instances;    //!< 毎フレーム作り直さないよう、持っておく

	CTexture m_texture;    //!< 1つの派生クラスの粒は、全部同じ画像

	ParticleBlend m_blend = ParticleBlend::Additive;    //!< 粒の重ね方

	//!@}
	//--------------------------------------------------------------
	//! @name 所有する Direct3D のリソース
	//--------------------------------------------------------------
	//!@{

	//! インスタンシングで描く頂点シェーダー
	//! CShader では頂点バッファを使う前提なので、シェーダーとバッファは自分で持つ
	Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_pixelShader;       //!< インスタンシングで描くピクセルシェーダー
	Microsoft::WRL::ComPtr<ID3D11Buffer>             m_instanceBuffer;    //!< 全部の粒の値を入れて GPU に送るバッファ
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_instanceView;      //!< シェーダーから m_instanceBuffer を読むためのビュー

	//! 深度は比べるが、書き込まない設定
	//! 書き込むと、手前の粒の透明なすみで、奥の粒が四角く消える
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthTestOnlyState;

	//!@}
	//--------------------------------------------------------------
	//! @name 内部処理
	//--------------------------------------------------------------
	//!@{

	//  経過時間を 0 にしてから、派生クラスの Respawn を呼ぶ
	//! @param [in] index 粒の番号
	void RespawnParticle(int index);

	//  シェーダー・バッファ・深度の設定を作る
	void CreateGpuResources();

	//!@}
};
