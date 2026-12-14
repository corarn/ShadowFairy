//----------------------------------------------------------------------------
//! @file  Field.cpp
//! @brief ステージ「月の広場」の部品を並べるクラス Field の実装
//----------------------------------------------------------------------------
#include "Field.h"
#include <cmath>
#include "FieldProp.h"
#include "StoneFloor.h"
#include "game/common/SeededRandom.h"
#include "game/common/Units.h"

namespace
{
	//============================================================================
	//! @name レイヤーと乱数の種
	//============================================================================
	//!@{

	//! 部品を置くレイヤー。0 が背景、1 が敵、2 がプレイヤー、3 が UI
	constexpr int PROP_LAYER = 0;

	//! 並びを毎回同じにする乱数の種。AI 版と同じ数にすると、同じ並びになる
	constexpr uint32_t PROP_SEED = 11;

	//!@}

	//============================================================================
	//! @name 角度
	//============================================================================
	//!@{

	constexpr float FULL_TURN_RADIANS    = 2.0f * PI;    //!< 1周
	constexpr float QUARTER_TURN_RADIANS = PI / 2.0f;    //!< 4分の1周
	constexpr float EIGHTH_TURN_RADIANS  = PI / 4.0f;    //!< 8分の1周

	//!@}
	//============================================================================
	//! @name 広場のふちの門と手すり
	//============================================================================
	//!@{

	constexpr int   GATE_COUNT               = 4;       //!< 門の数。東西南北に置く
	constexpr int   RAILS_PER_QUARTER        = 7;       //!< 門と門の間の、手すりの区切りの数
	constexpr float RAILING_THICKNESS        = 0.3f;    //!< 手すりの厚さ（メートル）
	constexpr float RAILING_LENGTH           = 2.0f;    //!< 手すりのモデルで、1区切りの長さ（メートル）

	//! 手すりを置く、広場の中心からの距離（メートル）。手すりの内側の面を、遊べる範囲の円に合わせる
	constexpr float RAIL_DISTANCE            = Field::ARENA_RADIUS + RAILING_THICKNESS / 2.0f;
	constexpr float GATE_POST_DISTANCE       = Field::ARENA_RADIUS + 0.31f;    //!< 門の柱を置く、広場の中心からの距離（メートル）

	//! 門の真ん中から柱までの角度。柱と柱の間が約 2.7 メートルになる
	constexpr float GATE_POST_ANGLE_RADIANS  = 0.1196f;

	//! 門の真ん中から手すりの始まりまでの角度。柱の太さのぶん、柱までの角度より大きい
	constexpr float RAIL_START_ANGLE_RADIANS = 0.151f;

	//!@}
	//============================================================================
	//! @name 手すりの外にある草の輪
	//============================================================================
	//!@{

	constexpr int   RIM_FLOWER_COUNT      = 16;                             //!< 花の株の数
	constexpr int   RIM_CRYSTAL_COUNT     = 8;                              //!< 小さな水晶の数
	constexpr float RIM_LANTERN_DISTANCE  = Field::ARENA_RADIUS + 0.85f;    //!< ランタンを置く、広場の中心からの距離（メートル）
	constexpr float RIM_CRYSTAL_DISTANCE  = 12.9f;                          //!< 小さな水晶を置く、広場の中心からの距離（メートル）

	//!@}
	//============================================================================
	//! @name 斜めの4方向に張り出す、一段低い庭
	//============================================================================
	//!@{

	constexpr float GARDEN_DISTANCE = 18.3f;    //!< 広場の中心から庭の中心まで（メートル）
	constexpr float GARDEN_HEIGHT   = -1.3f;    //!< 庭の地面の高さ（メートル）。広場より 1.3 メートル低い
	constexpr float PEDESTAL_TOP    = 1.1f;     //!< 水晶の台の高さ（メートル）
	constexpr int   GARDEN_FLOWER_COUNT = 6;    //!< 庭1つに置く花の株の数

	//!@}
	//============================================================================
	//! @name 東西の橋と、南北の石段
	//============================================================================
	//!@{

	constexpr float BRIDGE_CENTER   = 17.6f;     //!< 広場の中心から橋の中心まで（メートル）
	constexpr float STAIRS_DISTANCE = 12.5f;     //!< 広場の中心から石段まで（メートル）
	constexpr float TERRACE_DISTANCE = 20.9f;    //!< 広場の中心から、石段を下りた先の島まで（メートル）

	//! 石段を下りた先にある島の高さ（メートル）。石段のモデルが下りる高さと同じ
	constexpr float TERRACE_HEIGHT  = -1.6f;

	//!@}
	//============================================================================
	//! @name 松
	//============================================================================
	//!@{

	//! 細くて背の高い松を選ぶ割合。同じ形が並ぶと作り物のように見えるため、2種類を混ぜる
	constexpr float TALL_PINE_RATIO = 0.35f;

	//! 背の高い松はモデルが高いため、少し小さくする
	constexpr float TALL_PINE_SCALE = 0.9f;

	//!@}
	//============================================================================
	//! @name 水晶・ランタン・城
	//============================================================================
	//!@{

	//! 小さな水晶を、1つごとにずらす向き（ラジアン）。約 109 度
	constexpr float CRYSTAL_YAW_STEP_RADIANS = 1.9f;

	//! 橋と石段の壁の上のランタンは、地面に立つランタンより小さくする
	constexpr float PATH_LANTERN_SCALE = 0.7f;

	//! 谷の向こうにある城の位置（メートル）
	const Vector3 CASTLE_POSITION = Vector3(-16.0f, -12.0f, -118.0f);

	//!@}

	//----------------------------------------------------------------------------
	//! 広場の中心から見た向きと距離で決まる点
	//! @param  [in] angleRadians 向き。+X が 0 で、+Z のほうへ増える
	//! @param  [in] distance     中心からの距離
	//! @param  [in] height       点の高さ
	//! @return 点の位置
	//----------------------------------------------------------------------------
	Vector3 Polar(float angleRadians, float distance, float height)
	{
		return Vector3(std::cos(angleRadians) * distance, height, std::sin(angleRadians) * distance);
	}

	//----------------------------------------------------------------------------
	//! その向きに置いた物の正面（モデルの +Z）を、広場の中心へ向ける回転
	//! @param  [in] angleRadians 広場の中心から見た、物を置いた向き
	//! @return Y 軸まわりの回転
	//----------------------------------------------------------------------------
	float FaceCenter(float angleRadians)
	{
		return std::atan2(-std::cos(angleRadians), -std::sin(angleRadians));
	}

	//----------------------------------------------------------------------------
	//! その向きに置いた物の正面を、広場の外へ向ける回転
	//! @param  [in] angleRadians 広場の中心から見た、物を置いた向き
	//! @return Y 軸まわりの回転
	//----------------------------------------------------------------------------
	float FaceOutward(float angleRadians)
	{
		return std::atan2(std::cos(angleRadians), std::sin(angleRadians));
	}

	//----------------------------------------------------------------------------
	//! 庭の中の点
	//! @param  [in] center       庭の中心
	//! @param  [in] angleRadians 広場の中心から見た庭の向き
	//! @param  [in] outward      広場の外へ何 m 進むか
	//! @param  [in] along        庭のふちに沿って何 m 進むか
	//! @param  [in] height       庭の地面から何 m 上か
	//! @return 点の位置
	//----------------------------------------------------------------------------
	Vector3 GardenPoint(const Vector3& center, float angleRadians, float outward, float along, float height)
	{
		const float outX = std::cos(angleRadians);    // 広場の外へ向かう向きの X
		const float outZ = std::sin(angleRadians);    // 広場の外へ向かう向きの Z
		return Vector3(center.x + outX * outward - outZ * along, GARDEN_HEIGHT + height, center.z + outZ * outward + outX * along);
	}

	//----------------------------------------------------------------------------
	//! 浮き島の種類に合ったモデルの名前
	//! @param  [in] kind       島の種類。0 で大きい島、1 で小さい島、2 で細長い島
	//! @param  [in] largeModel 大きい島のモデルの名前
	//! @param  [in] smallModel 小さい島のモデルの名前
	//! @param  [in] longModel  細長い島のモデルの名前
	//! @return kind が 0 なら largeModel、1 なら smallModel、それ以外なら longModel
	//----------------------------------------------------------------------------
	const char* IslandModel(int kind, const char* largeModel, const char* smallModel, const char* longModel)
	{
		if (kind == 0)
		{
			return largeModel;
		}
		if (kind == 1)
		{
			return smallModel;
		}
		return longModel;
	}

}    // namespace

//----------------------------------------------------------------------------
//! 所有者のシーンを指定した生成
//----------------------------------------------------------------------------
Field::Field(SceneBase* scene)
	: GameObject(scene)
{
}

//----------------------------------------------------------------------------
//! 地面・床・広場のふち・庭・橋・石段・遠くの島・城を並べる
//----------------------------------------------------------------------------
void Field::Init()
{
	// 置く順番は AI 版の ArenaScene と同じにする。順番を変えると乱数の並びが変わり、配置も変わる
	SeededRandom random(PROP_SEED);

	// 地面は、月の広場の、上が平らな岩
	AddProp(PLAZA_MODEL, Vector3(0.0f, 0.0f, 0.0f), 0.0f);

	// 大理石の床は、画像と床のシェーダーを使うため、FieldProp ではなく StoneFloor で置く
	// 置く高さは StoneFloor の中で決める
	m_ownerscene->AddGameObject<StoneFloor>(PROP_LAYER);

	PlaceRim(random);

	// 斜めの4方向に、一段低い庭を置く
	for (int i = 0; i < GATE_COUNT; i++)
	{
		PlaceGarden(EIGHTH_TURN_RADIANS + QUARTER_TURN_RADIANS * static_cast<float>(i), random);
	}

	// 東西の門の先は、橋と島。南北の門の先は、石段と島で、奥の島にあずまや、手前の島に三日月の像を置く
	PlaceBridgeIsland(1.0f, random);
	PlaceBridgeIsland(-1.0f, random);
	PlaceStairTerrace(1.0f, true, random);
	PlaceStairTerrace(-1.0f, false, random);

	PlaceFarIslands(random);
	PlacePathLanterns();
	PlaceCastle();
}

//----------------------------------------------------------------------------
//! 何もしない。地面は動かない
//----------------------------------------------------------------------------
void Field::Update(uint64_t deltaTimeMicroseconds)
{
}

//----------------------------------------------------------------------------
//! 何もしない。描くのは並べた FieldProp
//----------------------------------------------------------------------------
void Field::Draw(uint64_t deltaTimeMicroseconds)
{
}

//----------------------------------------------------------------------------
//! 何もしない
//----------------------------------------------------------------------------
void Field::Dispose()
{
}

//----------------------------------------------------------------------------
//! 月の光で照らす部品を1つ置く
//----------------------------------------------------------------------------
FieldProp* Field::AddProp(const char* modelName, const Vector3& position, float yawRadians, float scale)
{
	FieldProp* prop = m_ownerscene->AddGameObject<FieldProp>(PROP_LAYER);
	prop->Place(modelName, position, yawRadians, scale);
	return prop;
}

//----------------------------------------------------------------------------
//! 自分で光る部品を1つ置く
//----------------------------------------------------------------------------
FieldProp* Field::AddGlowProp(const char* modelName, const Vector3& position, float yawRadians, float scale)
{
	FieldProp* prop = AddProp(modelName, position, yawRadians, scale);
	prop->SetGlowing(true);
	return prop;
}

//----------------------------------------------------------------------------
//! 広場のふちに、門・手すり・ランタン・花・小さな水晶を置く
//----------------------------------------------------------------------------
void Field::PlaceRim(SeededRandom& random)
{
	//---- 門。東西南北に、柱を2本ずつ置く ----
	for (int gate = 0; gate < GATE_COUNT; gate++)
	{
		const float angle = QUARTER_TURN_RADIANS * static_cast<float>(gate);
		for (float side = -1.0f; side <= 1.0f; side += 2.0f)
		{
			const float postAngle = angle + side * GATE_POST_ANGLE_RADIANS;
			const Vector3 position = Polar(postAngle, GATE_POST_DISTANCE, 0.0f);
			AddProp(GATEPOST_MODEL, position, FaceCenter(postAngle));
			AddGlowProp(GATEPOST_GLOW_MODEL, position, FaceCenter(postAngle));
		}
	}

	//---- 手すり。門と門の間を7区切りずつ、円に沿わせて並べる ----
	// まっすぐな手すりの両端を円の上に置くため、手すりの真ん中は円より少し内側に来る
	const float span = QUARTER_TURN_RADIANS - RAIL_START_ANGLE_RADIANS * 2.0f;                  // 門の両わきの柱を除いた、手すりを並べる角度
	const float step = span / static_cast<float>(RAILS_PER_QUARTER);                            // 手すり1区切りぶんの角度
	const float railStretch = 2.0f * RAIL_DISTANCE * std::sin(step / 2.0f) / RAILING_LENGTH;    // 両端が円に届くよう、モデルを横に伸ばす倍率
	for (int quarter = 0; quarter < GATE_COUNT; quarter++)
	{
		for (int i = 0; i < RAILS_PER_QUARTER; i++)
		{
			const float angle = QUARTER_TURN_RADIANS * static_cast<float>(quarter) + RAIL_START_ANGLE_RADIANS + step * (static_cast<float>(i) + 0.5f);
			FieldProp* rail = AddProp(BALUSTRADE_MODEL, Polar(angle, RAIL_DISTANCE * std::cos(step / 2.0f), 0.0f), FaceCenter(angle));
			rail->StretchX(railStretch);
		}
	}

	//---- ランタン。門と門の真ん中（斜めの4か所）で、手すりのすぐ外に置く ----
	for (int quarter = 0; quarter < GATE_COUNT; quarter++)
	{
		const float angle = EIGHTH_TURN_RADIANS + QUARTER_TURN_RADIANS * static_cast<float>(quarter);
		AddLantern(Polar(angle, RIM_LANTERN_DISTANCE, 0.0f), FaceCenter(angle));
	}

	//---- 手すりの外にある草の輪に、花と小さな水晶をぐるりと並べる ----
	for (int i = 0; i < RIM_FLOWER_COUNT; i++)
	{
		const float angle = FULL_TURN_RADIANS * (static_cast<float>(i) + 0.5f) / static_cast<float>(RIM_FLOWER_COUNT) + random.NextRange(-0.07f, 0.07f);
		const float distance = random.NextRange(12.75f, 13.05f);
		AddFlowers(Polar(angle, distance, 0.0f), random);
	}
	for (int i = 0; i < RIM_CRYSTAL_COUNT; i++)
	{
		const float angle = FULL_TURN_RADIANS * (static_cast<float>(i) + 0.5f) / static_cast<float>(RIM_CRYSTAL_COUNT);
		AddCrystal(Polar(angle, RIM_CRYSTAL_DISTANCE, 0.0f), random.NextRange(0.34f, 0.46f));
	}
}

//----------------------------------------------------------------------------
//! 広場の斜め外の、一段低い庭を置く
//----------------------------------------------------------------------------
void Field::PlaceGarden(float angleRadians, SeededRandom& random)
{
	const Vector3 center = Polar(angleRadians, GARDEN_DISTANCE, GARDEN_HEIGHT);
	const float yaw = FaceCenter(angleRadians);
	AddProp(GARDEN_MODEL, center, yaw);

	// 台と、台の上に浮かぶ水晶
	AddProp(PEDESTAL_MODEL, GardenPoint(center, angleRadians, -1.9f, 0.0f, 0.0f), yaw);
	AddCrystal(GardenPoint(center, angleRadians, -1.9f, 0.0f, PEDESTAL_TOP + 0.35f), 1.35f);

	// 台の両わきの旗
	AddProp(BANNER_MODEL, GardenPoint(center, angleRadians, -1.3f, 2.6f, 0.0f), yaw);
	AddProp(BANNER_MODEL, GardenPoint(center, angleRadians, -1.3f, -2.6f, 0.0f), yaw);

	// 奥の両わきの崩れた塔（片方は低い）と、松
	AddProp(TOWER_MODEL, GardenPoint(center, angleRadians, 1.6f, 3.6f, 0.0f), yaw + 0.3f);
	AddProp(TOWER_MODEL, GardenPoint(center, angleRadians, 2.0f, -3.5f, 0.0f), yaw - 0.2f, 0.78f);
	AddPine(GardenPoint(center, angleRadians, 3.0f, 1.5f, 0.0f), 0.95f, 1.25f, random);
	AddPine(GardenPoint(center, angleRadians, 3.3f, -1.2f, 0.0f), 0.85f, 1.10f, random);
	AddPine(GardenPoint(center, angleRadians, 1.4f, 0.4f, 0.0f), 0.70f, 0.90f, random);

	// がれきは広場に近い側に置く。低いため、広場の中を隠さない
	AddProp(RUBBLE_MODEL, GardenPoint(center, angleRadians, -2.6f, -3.6f, 0.0f), yaw + 0.7f, 0.9f);
	AddProp(RUBBLE_MODEL, GardenPoint(center, angleRadians, 0.4f, 3.2f, 0.0f), yaw - 1.1f, 0.75f);

	// 花と小さな水晶
	for (int i = 0; i < GARDEN_FLOWER_COUNT; i++)
	{
		const float outward = random.NextRange(-3.3f, 0.6f);
		const float along   = random.NextRange(-4.4f, 4.4f);
		AddFlowers(GardenPoint(center, angleRadians, outward, along, 0.05f), random);
	}
	AddCrystal(GardenPoint(center, angleRadians, -0.4f, 1.5f, 0.0f), 0.55f);
	AddCrystal(GardenPoint(center, angleRadians, -0.2f, -1.7f, 0.0f), 0.42f);

	// 広場に近い側のはしのランタン
	AddLantern(GardenPoint(center, angleRadians, -3.2f, 3.4f, 0.0f), yaw);
}

//----------------------------------------------------------------------------
//! 東か西の門の先に、石の橋と、その先の島を置く
//----------------------------------------------------------------------------
void Field::PlaceBridgeIsland(float side, SeededRandom& random)
{
	const float angle = (side > 0.0f) ? 0.0f : PI;
	const float yaw = FaceCenter(angle);

	// 橋は、広場の崖のふちから島まで。橋の歩く面と、島の上面の高さはそろえてある
	AddProp(BRIDGE_MODEL, Vector3(side * BRIDGE_CENTER, 0.0f, 0.0f), 0.0f);
	AddIsland(0, Vector3(side * 27.0f, 0.0f, 0.0f), angle + 0.3f, 5.0f, 0, random);
	AddProp(ARCHWAY_MODEL, Vector3(side * 30.6f, 0.0f, 0.0f), QUARTER_TURN_RADIANS);

	// 橋を渡りきった所の両わきに、旗・ランタン・松・花を置く
	for (float z = -1.0f; z <= 1.0f; z += 2.0f)
	{
		AddProp(BANNER_MODEL, Vector3(side * 23.4f, 0.0f, z * 2.4f), yaw);
		AddLantern(Vector3(side * 22.5f, 0.0f, z * 1.8f), yaw);
		AddPine(Vector3(side * 28.4f, 0.0f, z * 3.5f), 0.9f, 1.25f, random);
		AddFlowers(Vector3(side * 25.0f, 0.05f, z * 3.3f), random);
		AddFlowers(Vector3(side * 27.2f, 0.05f, z * 1.6f), random);
	}

	// 島の片側に大きな水晶の群れ、反対側に崩れた柱の遺跡を置く
	AddBigCrystal(Vector3(side * 26.0f, 0.0f, 3.1f), side * 0.6f, 0.95f);
	AddProp(RUIN_MODEL, Vector3(side * 26.6f, 0.0f, -3.0f), yaw + 0.4f);
	AddCrystal(Vector3(side * 24.6f, 0.0f, -1.9f), 0.50f);
}

//----------------------------------------------------------------------------
//! 奥か手前の門の先に、下りの石段と、その先の一段低い島を置く
//----------------------------------------------------------------------------
void Field::PlaceStairTerrace(float side, bool hasGazebo, SeededRandom& random)
{
	const float angle = (side > 0.0f) ? QUARTER_TURN_RADIANS : -QUARTER_TURN_RADIANS;

	// 石段のモデルは正面（+Z）へ下りていくため、広場の外へ下りる向きに置く
	AddProp(STAIRS_MODEL, Vector3(0.0f, 0.0f, side * STAIRS_DISTANCE), FaceOutward(angle));
	AddIsland(2, Vector3(0.0f, TERRACE_HEIGHT, side * TERRACE_DISTANCE), FaceOutward(angle), 4.0f, 0, random);

	// 石段を下りた所の両わきに、ランタン・松・花・小さな水晶を置く
	for (float x = -1.0f; x <= 1.0f; x += 2.0f)
	{
		AddLantern(Vector3(x * 2.5f, TERRACE_HEIGHT, side * 17.5f), FaceCenter(angle));
		AddPine(Vector3(x * 6.4f, TERRACE_HEIGHT, side * 21.6f), 0.95f, 1.3f, random);
		AddPine(Vector3(x * 7.7f, TERRACE_HEIGHT, side * 20.0f), 0.7f, 0.95f, random);
		AddFlowers(Vector3(x * 3.6f, TERRACE_HEIGHT + 0.05f, side * 19.2f), random);
		AddFlowers(Vector3(x * 4.6f, TERRACE_HEIGHT + 0.05f, side * 22.6f), random);
		AddCrystal(Vector3(x * 4.4f, TERRACE_HEIGHT, side * 20.6f), random.NextRange(0.45f, 0.65f));
	}

	const Vector3 center = Vector3(0.0f, TERRACE_HEIGHT, side * (TERRACE_DISTANCE + 0.6f));
	if (hasGazebo)
	{
		// あずまや。中の明かりが光る
		AddProp(GAZEBO_MODEL, center, 0.0f);
		AddGlowProp(GAZEBO_GLOW_MODEL, center, 0.0f);
	}
	else
	{
		// 三日月の像。くぼみの中に水晶が浮かんでいる
		constexpr float CRESCENT_HEIGHT = 2.0f;    // 像の足元から、くぼみの水晶までの高さ（メートル）
		AddProp(MOON_STATUE_MODEL, center, FaceCenter(angle));
		AddCrystal(Vector3(center.x, center.y + CRESCENT_HEIGHT, center.z), 0.8f);

		// 像の奥の両わきに、大きな水晶の群れを置く
		constexpr float STATUE_CRYSTAL_SIDE = 4.4f;    // 石段の真ん中の線から、横へずらす距離（メートル）
		constexpr float STATUE_CRYSTAL_BACK = 2.0f;    // 像から奥へずらす距離（メートル）
		for (float x = -1.0f; x <= 1.0f; x += 2.0f)
		{
			AddBigCrystal(Vector3(x * STATUE_CRYSTAL_SIDE, TERRACE_HEIGHT, center.z + side * STATUE_CRYSTAL_BACK), x * 0.9f, 0.75f);
		}
	}
}

//----------------------------------------------------------------------------
//! 広場を囲む輪に、遠くの島を高さと大きさを変えて置く。谷の広がりを見せるため
//----------------------------------------------------------------------------
void Field::PlaceFarIslands(SeededRandom& random)
{
	// 引数は順に、島の種類、向き（度）、中心からの距離、高さ、半径、松の数、番号
	PlaceFarIsland(2,  22.0f, 34.0f, -3.0f, 4.2f, 5, 0, random);    // 細長い島
	PlaceFarIsland(0,  68.0f, 37.0f, -2.2f, 5.0f, 4, 1, random);    // 大きい島
	PlaceFarIsland(1, 112.0f, 33.0f, -3.6f, 3.2f, 3, 2, random);    // 小さい島
	PlaceFarIsland(2, 158.0f, 36.0f, -2.6f, 4.2f, 5, 3, random);    // 細長い島
	PlaceFarIsland(0, 202.0f, 35.0f, -3.2f, 5.0f, 4, 4, random);    // 大きい島
	PlaceFarIsland(1, 248.0f, 33.0f, -2.0f, 3.2f, 3, 5, random);    // 小さい島
	PlaceFarIsland(2, 292.0f, 37.0f, -3.4f, 4.2f, 5, 6, random);    // 細長い島
	PlaceFarIsland(0, 338.0f, 34.0f, -2.4f, 5.0f, 4, 7, random);    // 大きい島
}

//----------------------------------------------------------------------------
//! 遠くの島を1つ置き、島の種類に合わせた建物を上に置く
//----------------------------------------------------------------------------
void Field::PlaceFarIsland(int kind, float angleDegrees, float distance, float height, float radius, int pineCount, int index, SeededRandom& random)
{
	const float angle = angleDegrees * RADIANS_PER_DEGREE;
	const Vector3 position = Polar(angle, distance, height);
	AddIsland(kind, position, FaceCenter(angle), radius, pineCount, random);

	const float indexAngle = static_cast<float>(index);    // 建物の向き（ラジアン）。島の番号をそのまま使い、島ごとに向きを変える

	// 大きい島には崩れた塔と大きな水晶の群れ、小さい島には遺跡、細長い島にはアーチの壁とがれきを置く
	if (kind == 0)
	{
		AddProp(TOWER_MODEL, Vector3(position.x + 1.6f, position.y, position.z - 1.2f), indexAngle, 1.2f);
		AddBigCrystal(Vector3(position.x - 1.4f, position.y, position.z + 1.0f), indexAngle * 1.3f, 1.1f);
	}
	else if (kind == 1)
	{
		AddProp(RUIN_MODEL, position, FaceCenter(angle) + 0.5f, 0.9f);
	}
	else
	{
		AddProp(ARCHWAY_MODEL, position, FaceCenter(angle));
		AddProp(RUBBLE_MODEL, Vector3(position.x + 1.5f, position.y, position.z - 1.0f), indexAngle);
	}
}

//----------------------------------------------------------------------------
//! 橋の壁と、石段の両わきの壁の上に、ランタンを並べる。明かりの列で道を示す
//----------------------------------------------------------------------------
void Field::PlacePathLanterns()
{
	//---- 橋。手すりの壁の上に、左右で互い違いに2つずつ置く ----
	constexpr float BRIDGE_WALL_SIDE = 1.08f;       // 橋の真ん中の線から、壁までの距離（メートル）
	constexpr float BRIDGE_WALL_TOP  = 0.54f;       // 壁の上面の高さ（メートル）
	constexpr float BRIDGE_LANTERN_ALONG = 1.4f;    // 橋の真ん中から、橋に沿ってずらす距離（メートル）
	for (float side = -1.0f; side <= 1.0f; side += 2.0f)
	{
		const float yaw = (side > 0.0f) ? -QUARTER_TURN_RADIANS : QUARTER_TURN_RADIANS;
		AddLantern(Vector3(side * (BRIDGE_CENTER - BRIDGE_LANTERN_ALONG), BRIDGE_WALL_TOP, BRIDGE_WALL_SIDE), yaw, PATH_LANTERN_SCALE);
		AddLantern(Vector3(side * (BRIDGE_CENTER + BRIDGE_LANTERN_ALONG), BRIDGE_WALL_TOP, -BRIDGE_WALL_SIDE), yaw, PATH_LANTERN_SCALE);
	}

	//---- 石段。両わきの壁で、半分ほど下りた所に置く ----
	constexpr float STAIR_WALL_SIDE = 1.75f;     // 石段の真ん中の線から、壁までの距離（メートル）
	constexpr float STAIR_MIDDLE    = 14.75f;    // 広場の中心から、石段の半分ほどの所まで（メートル）
	constexpr float STAIR_WALL_TOP  = -0.4f;     // 石段の半分ほどの所で、壁の上面の高さ（メートル）
	for (float side = -1.0f; side <= 1.0f; side += 2.0f)
	{
		const float yaw = (side > 0.0f) ? PI : 0.0f;
		for (float x = -1.0f; x <= 1.0f; x += 2.0f)
		{
			AddLantern(Vector3(x * STAIR_WALL_SIDE, STAIR_WALL_TOP, side * STAIR_MIDDLE), yaw, PATH_LANTERN_SCALE);
		}
	}
}

//----------------------------------------------------------------------------
//! 谷の向こうに城を置く。窓と月の紋章だけが光る
//----------------------------------------------------------------------------
void Field::PlaceCastle()
{
	AddProp(CASTLE_MODEL, CASTLE_POSITION, 0.0f);
	AddGlowProp(CASTLE_GLOW_MODEL, CASTLE_POSITION, 0.0f);
}

//----------------------------------------------------------------------------
//! 浮き島を1つ置き、上に松を置く
//----------------------------------------------------------------------------
void Field::AddIsland(int kind, const Vector3& position, float yawRadians, float radius, int pineCount, SeededRandom& random)
{
	AddProp(IslandModel(kind, ISLAND_LARGE_MODEL, ISLAND_SMALL_MODEL, ISLAND_LONG_MODEL), position, yawRadians);

	for (int i = 0; i < pineCount; i++)
	{
		// 島のふちからはみ出さないよう、真ん中寄りに置く
		const float angle = random.NextRange(0.0f, FULL_TURN_RADIANS);
		const float distance = radius * random.NextRange(0.1f, 0.62f);
		AddPine(Vector3(position.x + std::cos(angle) * distance, position.y, position.z + std::sin(angle) * distance), 0.75f, 1.35f, random);
	}

	// AI 版では、ここで滝の幅を決めている。滝はまだないが、乱数の並びをそろえるため、乱数を1つ進める
	random.NextFloat();
}

//----------------------------------------------------------------------------
//! 松を1本置く。細くて背の高い松か、ふつうの松かをランダムに選ぶ
//----------------------------------------------------------------------------
void Field::AddPine(const Vector3& position, float minScale, float maxScale, SeededRandom& random)
{
	const bool  isTall = random.NextFloat() < TALL_PINE_RATIO;
	const float yaw    = random.NextRange(0.0f, FULL_TURN_RADIANS);
	const float scale  = random.NextRange(minScale, maxScale);
	if (isTall)
	{
		AddProp(PINE_TALL_MODEL, position, yaw, scale * TALL_PINE_SCALE);
	}
	else
	{
		AddProp(PINE_MODEL, position, yaw, scale);
	}
}

//----------------------------------------------------------------------------
//! 花の株を1つ置く。葉と茎のモデルに、花びらのモデルを重ねる
//----------------------------------------------------------------------------
void Field::AddFlowers(const Vector3& position, SeededRandom& random)
{
	const float yaw   = random.NextRange(0.0f, FULL_TURN_RADIANS);
	const float scale = random.NextRange(0.8f, 1.25f);
	AddProp(FLOWERS_MODEL, position, yaw, scale);
	// 花びらは、自分で光らせず、月の光で照らす。AI 版でも光は弱い（0.18）ため
	AddProp(FLOWERS_GLOW_MODEL, position, yaw, scale);
}

//----------------------------------------------------------------------------
//! ランタンを1つ置く。鉄の部分と、光る火の部分を重ねる
//----------------------------------------------------------------------------
void Field::AddLantern(const Vector3& position, float yawRadians, float scale)
{
	AddProp(LANTERN_MODEL, position, yawRadians, scale);
	AddGlowProp(LANTERN_GLOW_MODEL, position, yawRadians, scale);
}

//----------------------------------------------------------------------------
//! 小さな水晶を1つ置く。水晶ごとに向きをずらす
//----------------------------------------------------------------------------
void Field::AddCrystal(const Vector3& position, float scale)
{
	const float yaw = static_cast<float>(m_crystalCount) * CRYSTAL_YAW_STEP_RADIANS;
	AddGlowProp(CRYSTAL_MODEL, position, yaw, scale);
	m_crystalCount++;
}

//----------------------------------------------------------------------------
//! 大きな水晶の群れを1つ置く。根元の岩と、光る水晶を重ねる
//----------------------------------------------------------------------------
void Field::AddBigCrystal(const Vector3& position, float yawRadians, float scale)
{
	AddProp(CRYSTAL_BASE_MODEL, position, yawRadians, scale);
	AddGlowProp(CRYSTAL_BIG_MODEL, position, yawRadians, scale);
}
