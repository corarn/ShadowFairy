#include "Field.h"
#include <cmath>  // std::sin, std::cos, std::atan2, std::sqrt
#include "FieldProp.h"
#include "StoneFloor.h"
#include "game/common/SeededRandom.h"
#include "game/common/Units.h"

namespace
{
	// レイヤー：0=背景 1=敵 2=プレイヤー 3=UI
	constexpr int PROP_LAYER = 0;

	// 並びを毎回同じにする種（AI 版と同じ数にすると、同じ並びになる）
	constexpr uint32_t PROP_SEED = 11;

	// 角度
	constexpr float FULL_TURN_RADIANS    = 2.0f * PI;
	constexpr float QUARTER_TURN_RADIANS = PI / 2.0f;
	constexpr float EIGHTH_TURN_RADIANS  = PI / 4.0f;

	// 広場のふち：門・手すり
	constexpr int   GATE_COUNT               = 4;     // 門は東西南北
	constexpr int   RAILS_PER_QUARTER        = 7;     // 門と門の間の手すりの区切りの数
	constexpr float RAILING_THICKNESS        = 0.3f;
	constexpr float RAILING_LENGTH           = 2.0f;  // 手すりのモデル1区切りの長さ
	constexpr float RAIL_DISTANCE            = Field::ARENA_RADIUS + RAILING_THICKNESS / 2.0f;  // 内側の面を遊べる範囲の円に合わせる
	constexpr float GATE_POST_DISTANCE       = Field::ARENA_RADIUS + 0.31f;
	constexpr float GATE_POST_ANGLE_RADIANS  = 0.1196f;  // 門の真ん中から柱まで（柱と柱の間が約2.7m）
	constexpr float RAIL_START_ANGLE_RADIANS = 0.151f;   // 門の真ん中から手すりの始まりまで（柱の太さのぶん大きい）

	// 広場のふち：手すりの外の草の輪
	constexpr int   RIM_FLOWER_COUNT      = 16;
	constexpr int   RIM_CRYSTAL_COUNT     = 8;
	constexpr float RIM_LANTERN_DISTANCE  = Field::ARENA_RADIUS + 0.85f;
	constexpr float RIM_CRYSTAL_DISTANCE  = 12.9f;

	// 斜めの4方向に張り出す、一段低い庭
	constexpr float GARDEN_DISTANCE = 18.3f;
	constexpr float GARDEN_HEIGHT   = -1.3f;
	constexpr float PEDESTAL_TOP    = 1.1f;   // 水晶の台の高さ
	constexpr int   GARDEN_FLOWER_COUNT = 6;

	// 東西の橋と、南北の石段
	constexpr float BRIDGE_CENTER   = 17.6f;
	constexpr float STAIRS_DISTANCE = 12.5f;
	constexpr float TERRACE_DISTANCE = 20.9f;
	constexpr float TERRACE_HEIGHT  = -1.6f;  // 石段を下りた先の島の高さ（石段のモデルが下りる高さと同じ）

	// 松
	constexpr float TALL_PINE_RATIO = 0.35f;  // 細くて背の高い松を選ぶ割合（同じ形が並ぶと作り物っぽく見える）
	constexpr float TALL_PINE_SCALE = 0.9f;   // 背の高い松はモデルが高いので、少し小さくする

	// 小さな水晶：1つごとに向きをずらす角度
	constexpr float CRYSTAL_YAW_STEP_RADIANS = 1.9f;

	// 橋と石段の壁の上のランタンは、地面に立つものより小さくする
	constexpr float PATH_LANTERN_SCALE = 0.7f;

	// 谷の向こうの城
	const Vector3 CASTLE_POSITION = Vector3(-16.0f, -12.0f, -118.0f);

	// 中心から見た向きと距離から、点を出す。向きは +X が 0 で、+Z のほうへ増える
	Vector3 Polar(float angleRadians, float distance, float height)
	{
		return Vector3(std::cos(angleRadians) * distance, height, std::sin(angleRadians) * distance);
	}

	// その向きに置いた物の正面（モデルの +Z）を、広場の中心へ向ける回転
	float FaceCenter(float angleRadians)
	{
		return std::atan2(-std::cos(angleRadians), -std::sin(angleRadians));
	}

	// 正面を、広場の外へ向ける回転
	float FaceOutward(float angleRadians)
	{
		return std::atan2(std::cos(angleRadians), std::sin(angleRadians));
	}

	// 庭の中の場所を「外へ何m・ふちに沿って何m・庭の地面から何m上」で出す
	Vector3 GardenPoint(const Vector3& center, float angleRadians, float outward, float along, float height)
	{
		const float outX = std::cos(angleRadians);
		const float outZ = std::sin(angleRadians);
		return Vector3(center.x + outX * outward - outZ * along, GARDEN_HEIGHT + height, center.z + outZ * outward + outX * along);
	}

	// 浮き島の種類（0=大きい 1=小さい 2=細長い）からモデルの名前を選ぶ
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
}

Field::Field(SceneBase* scene)
	: GameObject(scene)
{
}

void Field::Init()
{
	SeededRandom random(PROP_SEED);

	// 地面（月の広場の、上が平らな岩）
	AddProp(PLAZA_MODEL, Vector3(0.0f, 0.0f, 0.0f), 0.0f);

	// 床（大理石）。画像と床のシェーダーを使うので FieldProp ではなく StoneFloor（置く高さは StoneFloor が決める）
	m_ownerscene->AddGameObject<StoneFloor>(PROP_LAYER);

	PlaceRim(random);

	// 斜めの4方向に、一段低い庭
	for (int i = 0; i < GATE_COUNT; i++)
	{
		PlaceGarden(EIGHTH_TURN_RADIANS + QUARTER_TURN_RADIANS * static_cast<float>(i), random);
	}

	// 東西の門の先は橋と島。南北の門の先は石段と島（奥はあずまや、手前は三日月の像）
	PlaceBridgeIsland(1.0f, random);
	PlaceBridgeIsland(-1.0f, random);
	PlaceStairTerrace(1.0f, true, random);
	PlaceStairTerrace(-1.0f, false, random);

	PlaceFarIslands(random);
	PlacePathLanterns();
	PlaceCastle();
}

void Field::Update(uint64_t deltaTimeMicroseconds)
{
	// 地面は動かない
}

void Field::Draw(uint64_t deltaTimeMicroseconds)
{
	// 描くのは並べた FieldProp
}

void Field::Dispose()
{
}

FieldProp* Field::AddProp(const char* modelName, const Vector3& position, float yawRadians, float scale)
{
	FieldProp* prop = m_ownerscene->AddGameObject<FieldProp>(PROP_LAYER);
	prop->Place(modelName, position, yawRadians, scale);
	return prop;
}

FieldProp* Field::AddGlowProp(const char* modelName, const Vector3& position, float yawRadians, float scale)
{
	FieldProp* prop = AddProp(modelName, position, yawRadians, scale);
	prop->SetGlowing(true);
	return prop;
}

// 広場のふち：門・手すり・ランタン・花・小さな水晶
void Field::PlaceRim(SeededRandom& random)
{
	// 門：東西南北に、柱を2本ずつ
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

	// 手すり：門と門の間を7区切りずつ、円に沿わせて並べる。
	// まっすぐな手すりの両端を円の上に置くので、真ん中は円より少し内側に来る
	const float span = QUARTER_TURN_RADIANS - RAIL_START_ANGLE_RADIANS * 2.0f;
	const float step = span / static_cast<float>(RAILS_PER_QUARTER);
	const float railStretch = 2.0f * RAIL_DISTANCE * std::sin(step / 2.0f) / RAILING_LENGTH;
	for (int quarter = 0; quarter < GATE_COUNT; quarter++)
	{
		for (int i = 0; i < RAILS_PER_QUARTER; i++)
		{
			const float angle = QUARTER_TURN_RADIANS * static_cast<float>(quarter) + RAIL_START_ANGLE_RADIANS + step * (static_cast<float>(i) + 0.5f);
			FieldProp* rail = AddProp(BALUSTRADE_MODEL, Polar(angle, RAIL_DISTANCE * std::cos(step / 2.0f), 0.0f), FaceCenter(angle));
			rail->StretchX(railStretch);
		}
	}

	// ランタン：門と門の真ん中（斜めの4か所）の、手すりのすぐ外
	for (int quarter = 0; quarter < GATE_COUNT; quarter++)
	{
		const float angle = EIGHTH_TURN_RADIANS + QUARTER_TURN_RADIANS * static_cast<float>(quarter);
		AddLantern(Polar(angle, RIM_LANTERN_DISTANCE, 0.0f), FaceCenter(angle));
	}

	// 手すりの外の草の輪に、花と小さな水晶をぐるりと並べる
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

// 広場の斜め外の、一段低い庭。広場に近い側に台と大きな水晶と旗、奥に崩れた塔と松
void Field::PlaceGarden(float angleRadians, SeededRandom& random)
{
	const Vector3 center = Polar(angleRadians, GARDEN_DISTANCE, GARDEN_HEIGHT);
	const float yaw = FaceCenter(angleRadians);
	AddProp(GARDEN_MODEL, center, yaw);

	// 台と、その上に浮かぶ水晶
	AddProp(PEDESTAL_MODEL, GardenPoint(center, angleRadians, -1.9f, 0.0f, 0.0f), yaw);
	AddCrystal(GardenPoint(center, angleRadians, -1.9f, 0.0f, PEDESTAL_TOP + 0.35f), 1.35f);

	// 旗（台の両わき）
	AddProp(BANNER_MODEL, GardenPoint(center, angleRadians, -1.3f, 2.6f, 0.0f), yaw);
	AddProp(BANNER_MODEL, GardenPoint(center, angleRadians, -1.3f, -2.6f, 0.0f), yaw);

	// 崩れた塔（奥の両わき。片方は低い）と松
	AddProp(TOWER_MODEL, GardenPoint(center, angleRadians, 1.6f, 3.6f, 0.0f), yaw + 0.3f);
	AddProp(TOWER_MODEL, GardenPoint(center, angleRadians, 2.0f, -3.5f, 0.0f), yaw - 0.2f, 0.78f);
	AddPine(GardenPoint(center, angleRadians, 3.0f, 1.5f, 0.0f), 0.95f, 1.25f, random);
	AddPine(GardenPoint(center, angleRadians, 3.3f, -1.2f, 0.0f), 0.85f, 1.10f, random);
	AddPine(GardenPoint(center, angleRadians, 1.4f, 0.4f, 0.0f), 0.70f, 0.90f, random);

	// がれき（広場に近い側。低いので広場の中を隠さない）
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

	// ランタン（広場に近い側のはし）
	AddLantern(GardenPoint(center, angleRadians, -3.2f, 3.4f, 0.0f), yaw);
}

// 東（side = 1）か西（side = -1）の門の先：石の橋と、その先の島。島の奥にアーチの壁
void Field::PlaceBridgeIsland(float side, SeededRandom& random)
{
	const float angle = (side > 0.0f) ? 0.0f : PI;
	const float yaw = FaceCenter(angle);

	// 橋は広場の崖のふちから島まで。歩く面と島の上の面の高さをそろえてある
	AddProp(BRIDGE_MODEL, Vector3(side * BRIDGE_CENTER, 0.0f, 0.0f), 0.0f);
	AddIsland(0, Vector3(side * 27.0f, 0.0f, 0.0f), angle + 0.3f, 5.0f, 0, random);
	AddProp(ARCHWAY_MODEL, Vector3(side * 30.6f, 0.0f, 0.0f), QUARTER_TURN_RADIANS);

	// 橋を渡りきった所の両わきに、旗・ランタン・松・花
	for (float z = -1.0f; z <= 1.0f; z += 2.0f)
	{
		AddProp(BANNER_MODEL, Vector3(side * 23.4f, 0.0f, z * 2.4f), yaw);
		AddLantern(Vector3(side * 22.5f, 0.0f, z * 1.8f), yaw);
		AddPine(Vector3(side * 28.4f, 0.0f, z * 3.5f), 0.9f, 1.25f, random);
		AddFlowers(Vector3(side * 25.0f, 0.05f, z * 3.3f), random);
		AddFlowers(Vector3(side * 27.2f, 0.05f, z * 1.6f), random);
	}

	// 島の片側に大きな水晶の群れ、反対側に崩れた柱の遺跡
	AddBigCrystal(Vector3(side * 26.0f, 0.0f, 3.1f), side * 0.6f, 0.95f);
	AddProp(RUIN_MODEL, Vector3(side * 26.6f, 0.0f, -3.0f), yaw + 0.4f);
	AddCrystal(Vector3(side * 24.6f, 0.0f, -1.9f), 0.50f);
}

// 奥（side = 1）か手前（side = -1）の門の先：下りの石段と、その先の一段低い島
void Field::PlaceStairTerrace(float side, bool hasGazebo, SeededRandom& random)
{
	const float angle = (side > 0.0f) ? QUARTER_TURN_RADIANS : -QUARTER_TURN_RADIANS;

	// 石段のモデルは正面（+Z）へ下りていくので、外へ下りる向きに置く
	AddProp(STAIRS_MODEL, Vector3(0.0f, 0.0f, side * STAIRS_DISTANCE), FaceOutward(angle));
	AddIsland(2, Vector3(0.0f, TERRACE_HEIGHT, side * TERRACE_DISTANCE), FaceOutward(angle), 4.0f, 0, random);

	// 石段を下りた所の両わきに、ランタン・松・花・小さな水晶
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
		// あずまや。中の灯りが光る
		AddProp(GAZEBO_MODEL, center, 0.0f);
		AddGlowProp(GAZEBO_GLOW_MODEL, center, 0.0f);
	}
	else
	{
		// 三日月の像。くぼみの中に水晶が浮かんでいる
		constexpr float CRESCENT_HEIGHT = 2.0f;
		AddProp(MOON_STATUE_MODEL, center, FaceCenter(angle));
		AddCrystal(Vector3(center.x, center.y + CRESCENT_HEIGHT, center.z), 0.8f);

		// 像の奥の両わきに、大きな水晶の群れ
		constexpr float STATUE_CRYSTAL_SIDE = 4.4f;
		constexpr float STATUE_CRYSTAL_BACK = 2.0f;
		for (float x = -1.0f; x <= 1.0f; x += 2.0f)
		{
			AddBigCrystal(Vector3(x * STATUE_CRYSTAL_SIDE, TERRACE_HEIGHT, center.z + side * STATUE_CRYSTAL_BACK), x * 0.9f, 0.75f);
		}
	}
}

// 遠くの島。広場を囲む輪に、高さと大きさを変えて置く（谷の広がりを見せる）
void Field::PlaceFarIslands(SeededRandom& random)
{
	PlaceFarIsland(2,  22.0f, 34.0f, -3.0f, 4.2f, 5, 0, random);
	PlaceFarIsland(0,  68.0f, 37.0f, -2.2f, 5.0f, 4, 1, random);
	PlaceFarIsland(1, 112.0f, 33.0f, -3.6f, 3.2f, 3, 2, random);
	PlaceFarIsland(2, 158.0f, 36.0f, -2.6f, 4.2f, 5, 3, random);
	PlaceFarIsland(0, 202.0f, 35.0f, -3.2f, 5.0f, 4, 4, random);
	PlaceFarIsland(1, 248.0f, 33.0f, -2.0f, 3.2f, 3, 5, random);
	PlaceFarIsland(2, 292.0f, 37.0f, -3.4f, 4.2f, 5, 6, random);
	PlaceFarIsland(0, 338.0f, 34.0f, -2.4f, 5.0f, 4, 7, random);
}

void Field::PlaceFarIsland(int kind, float angleDegrees, float distance, float height, float radius, int pineCount, int index, SeededRandom& random)
{
	const float angle = angleDegrees * RADIANS_PER_DEGREE;
	const Vector3 position = Polar(angle, distance, height);
	AddIsland(kind, position, FaceCenter(angle), radius, pineCount, random);

	// index は、島ごとに向きをずらすのに使う
	const float indexAngle = static_cast<float>(index);

	// 大きい島には崩れた塔と大きな水晶の群れ。小さい島には遺跡。細長い島にはアーチの壁とがれき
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

// 橋の壁の上と、石段の両わきの壁の上に並べるランタン（灯りの列が道を示す）
void Field::PlacePathLanterns()
{
	// 橋：手すりの壁（中心から ±1.08・高さ 0.54）の上に、左右で互い違いに2つずつ
	constexpr float BRIDGE_WALL_SIDE = 1.08f;
	constexpr float BRIDGE_WALL_TOP  = 0.54f;
	constexpr float BRIDGE_LANTERN_ALONG = 1.4f;
	for (float side = -1.0f; side <= 1.0f; side += 2.0f)
	{
		const float yaw = (side > 0.0f) ? -QUARTER_TURN_RADIANS : QUARTER_TURN_RADIANS;
		AddLantern(Vector3(side * (BRIDGE_CENTER - BRIDGE_LANTERN_ALONG), BRIDGE_WALL_TOP, BRIDGE_WALL_SIDE), yaw, PATH_LANTERN_SCALE);
		AddLantern(Vector3(side * (BRIDGE_CENTER + BRIDGE_LANTERN_ALONG), BRIDGE_WALL_TOP, -BRIDGE_WALL_SIDE), yaw, PATH_LANTERN_SCALE);
	}

	// 石段：両わきの壁の、半分ほど下りた所
	constexpr float STAIR_WALL_SIDE = 1.75f;
	constexpr float STAIR_MIDDLE    = 14.75f;
	constexpr float STAIR_WALL_TOP  = -0.4f;
	for (float side = -1.0f; side <= 1.0f; side += 2.0f)
	{
		const float yaw = (side > 0.0f) ? PI : 0.0f;
		for (float x = -1.0f; x <= 1.0f; x += 2.0f)
		{
			AddLantern(Vector3(x * STAIR_WALL_SIDE, STAIR_WALL_TOP, side * STAIR_MIDDLE), yaw, PATH_LANTERN_SCALE);
		}
	}
}

// 谷の向こうの城。窓と月の紋章だけ光る
void Field::PlaceCastle()
{
	AddProp(CASTLE_MODEL, CASTLE_POSITION, 0.0f);
	AddGlowProp(CASTLE_GLOW_MODEL, CASTLE_POSITION, 0.0f);
}

// 浮き島を1つ置き、上に松を生やす。radius は島の上の面のおおよその半径
void Field::AddIsland(int kind, const Vector3& position, float yawRadians, float radius, int pineCount, SeededRandom& random)
{
	AddProp(IslandModel(kind, ISLAND_LARGE_MODEL, ISLAND_SMALL_MODEL, ISLAND_LONG_MODEL), position, yawRadians);

	for (int i = 0; i < pineCount; i++)
	{
		// ふちから落ちないよう、真ん中寄りに生やす
		const float angle = random.NextRange(0.0f, FULL_TURN_RADIANS);
		const float distance = radius * random.NextRange(0.1f, 0.62f);
		AddPine(Vector3(position.x + std::cos(angle) * distance, position.y, position.z + std::sin(angle) * distance), 0.75f, 1.35f, random);
	}

	// AI 版はここで滝の幅を決めている。滝はまだ無いが、乱数の並びをそろえるため1つ進める
	random.NextFloat();
}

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

// 花の株（葉と茎のモデルに、花びらのモデルを重ねる）
void Field::AddFlowers(const Vector3& position, SeededRandom& random)
{
	const float yaw   = random.NextRange(0.0f, FULL_TURN_RADIANS);
	const float scale = random.NextRange(0.8f, 1.25f);
	AddProp(FLOWERS_MODEL, position, yaw, scale);
	AddProp(FLOWERS_GLOW_MODEL, position, yaw, scale);  // AI 版でも光は弱い（0.18）ので、月の光で照らす側にした
}

// ランタン（鉄の部分と、光る火の部分を重ねる）
void Field::AddLantern(const Vector3& position, float yawRadians, float scale)
{
	AddProp(LANTERN_MODEL, position, yawRadians, scale);
	AddGlowProp(LANTERN_GLOW_MODEL, position, yawRadians, scale);
}

void Field::AddCrystal(const Vector3& position, float scale)
{
	const float yaw = static_cast<float>(m_crystalCount) * CRYSTAL_YAW_STEP_RADIANS;
	AddGlowProp(CRYSTAL_MODEL, position, yaw, scale);
	m_crystalCount++;
}

// 大きな水晶の群れ（根元の岩と、光る水晶）
void Field::AddBigCrystal(const Vector3& position, float yawRadians, float scale)
{
	AddProp(CRYSTAL_BASE_MODEL, position, yawRadians, scale);
	AddGlowProp(CRYSTAL_BIG_MODEL, position, yawRadians, scale);
}
