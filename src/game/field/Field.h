//----------------------------------------------------------------------------
//! @file  Field.h
//! @brief ステージ「月の広場」の部品を並べるクラス Field の宣言
//----------------------------------------------------------------------------
#pragma once
#include "gameobject/gameobject.h"    // 基底クラス GameObject

//! 並べる部品。ポインタで返すだけなので、完全な定義は FieldProp.h にある
class FieldProp;

//! 並びに使う乱数。参照で受け取るだけなので、完全な定義は game/common/SeededRandom.h にある
class SeededRandom;

//============================================================================
//! ステージ「月の広場」の部品（FieldProp）を並べるクラス
//! @detail 並びは種を決めた乱数で作るため、毎回同じになります。
//!         描くのは並べた FieldProp で、このクラスは何も描きません。
//============================================================================
class Field : public GameObject
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  所有者のシーンを指定した生成
	//! @param [in] scene このステージの所有者であるシーン
	explicit Field(SceneBase* scene);

	//!@}
	//--------------------------------------------------------------
	//! @name GameObject の継承関数
	//--------------------------------------------------------------
	//!@{

	//  地面・床・広場のふち・庭・橋・石段・遠くの島・城を並べる
	void Init() override;

	//  何もしない。地面は動かない
	//! @param [in] deltaTimeMicroseconds 使わない
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  何もしない。描くのは並べた FieldProp
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  何もしない
	void Dispose() override;

	//!@}
	//--------------------------------------------------------------
	//! @name 戦う広場の範囲
	//--------------------------------------------------------------
	//!@{

	//! 月の広場で、中心の X（メートル）。敵を出す範囲に使うため、ステージを変えたら測り直す
	static constexpr float ARENA_CENTER_X = 0.0f;
	static constexpr float ARENA_CENTER_Z = 0.0f;    //!< 月の広場で、中心の Z（メートル）。X と同じく測り直す

	//! 手すりの内側の面までの半径（メートル）。AI 版の Game::ARENA_RADIUS と同じ
	static constexpr float ARENA_RADIUS   = 11.0f;

	//!@}
	//--------------------------------------------------------------
	//! @name 床の円い板
	//--------------------------------------------------------------
	//!@{

	//! 床の板のモデルを登録する名前。シーンで作って MeshManager に登録し、StoneFloor で大理石の画像を敷いて描く
	static constexpr const char* FLOOR_MESH_KEY  = "stage_floor";

	//! 床の半径（メートル）。手すりの足元で床が切れて見えないよう、手すりの外まで少し広くする
	static constexpr float       FLOOR_RADIUS    = ARENA_RADIUS + 1.2f;

	//! 床の厚さ（メートル）。岩の上の面（y=-0.04）より上に収まる薄さ
	static constexpr float       FLOOR_THICKNESS = 0.03f;

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 部品のモデルの名前（MeshManager のキーにもそのまま使う）
	//--------------------------------------------------------------
	//!@{

	static constexpr const char* PLAZA_MODEL          = "stage_plaza";
	static constexpr const char* GARDEN_MODEL         = "stage_garden";
	static constexpr const char* ISLAND_LARGE_MODEL   = "stage_island_a";
	static constexpr const char* ISLAND_SMALL_MODEL   = "stage_island_b";
	static constexpr const char* ISLAND_LONG_MODEL    = "stage_island_c";
	static constexpr const char* BRIDGE_MODEL         = "stage_bridge";
	static constexpr const char* STAIRS_MODEL         = "stage_stairs";
	static constexpr const char* PINE_MODEL           = "stage_pine";
	static constexpr const char* PINE_TALL_MODEL      = "stage_pine_tall";
	static constexpr const char* FLOWERS_MODEL        = "stage_flowers";
	static constexpr const char* FLOWERS_GLOW_MODEL   = "stage_flowers_glow";
	static constexpr const char* TOWER_MODEL          = "stage_tower";
	static constexpr const char* ARCHWAY_MODEL        = "stage_archway";
	static constexpr const char* GATEPOST_MODEL       = "stage_gatepost";
	static constexpr const char* GATEPOST_GLOW_MODEL  = "stage_gatepost_glow";
	static constexpr const char* GAZEBO_MODEL         = "stage_gazebo";
	static constexpr const char* GAZEBO_GLOW_MODEL    = "stage_gazebo_glow";
	static constexpr const char* CASTLE_MODEL         = "stage_castle";
	static constexpr const char* CASTLE_GLOW_MODEL    = "stage_castle_glow";
	static constexpr const char* MOON_STATUE_MODEL    = "stage_moon";
	static constexpr const char* RUIN_MODEL           = "stage_ruin";
	static constexpr const char* RUBBLE_MODEL         = "stage_rubble";
	static constexpr const char* PEDESTAL_MODEL       = "stage_pedestal";
	static constexpr const char* CRYSTAL_BIG_MODEL    = "stage_crystal_big";
	static constexpr const char* CRYSTAL_BASE_MODEL   = "stage_crystal_base";
	static constexpr const char* BALUSTRADE_MODEL     = "lobby_balustrade";
	static constexpr const char* LANTERN_MODEL        = "lobby_lantern";
	static constexpr const char* LANTERN_GLOW_MODEL   = "lobby_lantern_glow";
	static constexpr const char* CRYSTAL_MODEL        = "lobby_crystal";
	static constexpr const char* BANNER_MODEL         = "lobby_banner";

	//!@}

public:
	//--------------------------------------------------------------
	//! @name モデルの読み込み
	//--------------------------------------------------------------
	//!@{

	//! 部品のモデルを置くフォルダ。シーンで、このフォルダのモデルを全部 MeshManager に登録する
	static constexpr const char* MODEL_FOLDER = "assets/model/moon_plaza/";

	//! MODEL_FOLDER の中で、登録するモデルの名前
	static constexpr const char* MODEL_NAMES[] =
	{
		PLAZA_MODEL, GARDEN_MODEL, ISLAND_LARGE_MODEL, ISLAND_SMALL_MODEL, ISLAND_LONG_MODEL,
		BRIDGE_MODEL, STAIRS_MODEL, PINE_MODEL, PINE_TALL_MODEL, FLOWERS_MODEL, FLOWERS_GLOW_MODEL,
		TOWER_MODEL, ARCHWAY_MODEL, GATEPOST_MODEL, GATEPOST_GLOW_MODEL, GAZEBO_MODEL, GAZEBO_GLOW_MODEL,
		CASTLE_MODEL, CASTLE_GLOW_MODEL, MOON_STATUE_MODEL, RUIN_MODEL, RUBBLE_MODEL, PEDESTAL_MODEL,
		CRYSTAL_BIG_MODEL, CRYSTAL_BASE_MODEL, BALUSTRADE_MODEL, LANTERN_MODEL, LANTERN_GLOW_MODEL,
		CRYSTAL_MODEL, BANNER_MODEL,
	};

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 部品を1つ置く
	//--------------------------------------------------------------
	//!@{

	//  月の光で照らす部品を1つ置く
	//! @param  [in] modelName  モデルの名前
	//! @param  [in] position   置く位置
	//! @param  [in] yawRadians Y 軸まわりの向き
	//! @param  [in] scale      大きさの倍率
	//! @return 置いた部品。持ち主はシーン
	FieldProp* AddProp(const char* modelName, const Vector3& position, float yawRadians, float scale = 1.0f);

	//  自分で光る部品を1つ置く
	//! @param  [in] modelName  モデルの名前
	//! @param  [in] position   置く位置
	//! @param  [in] yawRadians Y 軸まわりの向き
	//! @param  [in] scale      大きさの倍率
	//! @return 置いた部品。持ち主はシーン
	FieldProp* AddGlowProp(const char* modelName, const Vector3& position, float yawRadians, float scale = 1.0f);

	//!@}
	//--------------------------------------------------------------
	//! @name 場所ごとにまとめて置く
	//--------------------------------------------------------------
	//!@{

	//  広場のふちに、門・手すり・ランタン・花・小さな水晶を置く
	//! @param [in,out] random 並びに使う乱数
	void PlaceRim(SeededRandom& random);

	//  広場の斜め外の、一段低い庭を置く
	//! @param [in]     angleRadians 広場の中心から見た庭の向き
	//! @param [in,out] random       並びに使う乱数
	//! @detail 広場に近い側に台と大きな水晶と旗、奥に崩れた塔と松を置きます。
	void PlaceGarden(float angleRadians, SeededRandom& random);

	//  東か西の門の先に、石の橋と、その先の島を置く
	//! @param [in]     side   1 で東、-1 で西
	//! @param [in,out] random 並びに使う乱数
	//! @detail 島の奥には、アーチの壁を置きます。
	void PlaceBridgeIsland(float side, SeededRandom& random);

	//  奥か手前の門の先に、下りの石段と、その先の一段低い島を置く
	//! @param [in]     side      1 で奥、-1 で手前
	//! @param [in]     hasGazebo true であずまや、false で三日月の像を置く
	//! @param [in,out] random    並びに使う乱数
	void PlaceStairTerrace(float side, bool hasGazebo, SeededRandom& random);

	//  広場を囲む輪に、遠くの島を高さと大きさを変えて置く。谷の広がりを見せるため
	//! @param [in,out] random 並びに使う乱数
	void PlaceFarIslands(SeededRandom& random);

	//  遠くの島を1つ置き、島の種類に合わせた建物を上に置く
	//! @param [in]     kind         島の種類。0 で大きい島、1 で小さい島、2 で細長い島
	//! @param [in]     angleDegrees 広場の中心から見た向き（度）
	//! @param [in]     distance     広場の中心からの距離
	//! @param [in]     height       島の高さ
	//! @param [in]     radius       島の上面の、おおよその半径
	//! @param [in]     pineCount    島に置く松の数
	//! @param [in]     index        島の番号。島ごとに向きをずらすのに使う
	//! @param [in,out] random       並びに使う乱数
	void PlaceFarIsland(int kind, float angleDegrees, float distance, float height, float radius, int pineCount, int index, SeededRandom& random);

	//  橋の壁と、石段の両わきの壁の上に、ランタンを並べる。明かりの列で道を示す
	void PlacePathLanterns();

	//  谷の向こうに城を置く。窓と月の紋章だけが光る
	void PlaceCastle();

	//!@}
	//--------------------------------------------------------------
	//! @name 部品を組み合わせて置く
	//--------------------------------------------------------------
	//!@{

	//  浮き島を1つ置き、上に松を置く
	//! @param [in]     kind       島の種類。0 で大きい島、1 で小さい島、2 で細長い島
	//! @param [in]     position   置く位置
	//! @param [in]     yawRadians Y 軸まわりの向き
	//! @param [in]     radius     島の上面の、おおよその半径
	//! @param [in]     pineCount  島に置く松の数
	//! @param [in,out] random     並びに使う乱数
	void AddIsland(int kind, const Vector3& position, float yawRadians, float radius, int pineCount, SeededRandom& random);

	//  松を1本置く。細くて背の高い松か、ふつうの松かをランダムに選ぶ
	//! @param [in]     position 置く位置
	//! @param [in]     minScale 大きさの倍率の一番小さい値
	//! @param [in]     maxScale 大きさの倍率の一番大きい値
	//! @param [in,out] random   並びに使う乱数
	void AddPine(const Vector3& position, float minScale, float maxScale, SeededRandom& random);

	//  花の株を1つ置く。葉と茎のモデルに、花びらのモデルを重ねる
	//! @param [in]     position 置く位置
	//! @param [in,out] random   並びに使う乱数
	void AddFlowers(const Vector3& position, SeededRandom& random);

	//  ランタンを1つ置く。鉄の部分と、光る火の部分を重ねる
	//! @param [in] position   置く位置
	//! @param [in] yawRadians Y 軸まわりの向き
	//! @param [in] scale      大きさの倍率
	void AddLantern(const Vector3& position, float yawRadians, float scale = 1.0f);

	//  小さな水晶を1つ置く。水晶ごとに向きをずらす
	//! @param [in] position 置く位置
	//! @param [in] scale    大きさの倍率
	void AddCrystal(const Vector3& position, float scale);

	//  大きな水晶の群れを1つ置く。根元の岩と、光る水晶を重ねる
	//! @param [in] position   置く位置
	//! @param [in] yawRadians Y 軸まわりの向き
	//! @param [in] scale      大きさの倍率
	void AddBigCrystal(const Vector3& position, float yawRadians, float scale);

	//!@}
	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	int m_crystalCount = 0;    //!< 小さな水晶を置いた数。水晶ごとに向きをずらすのに使う

	//!@}
};
