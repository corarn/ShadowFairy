#pragma once
#include "gameobject/gameobject.h"
class FieldProp;
class SeededRandom;

// ステージ「月の広場」。部品（FieldProp）を並べる係
class Field : public GameObject
{
public:
	explicit Field(SceneBase* scene);

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	// 戦う広場。敵を出す範囲に使う。ステージを変えたら測り直す
	static constexpr float ARENA_CENTER_X = 0.0f;   // 月の広場の中心
	static constexpr float ARENA_CENTER_Z = 0.0f;
	static constexpr float ARENA_RADIUS   = 11.0f;  // 手すりの内側の面（AI 版の Game::ARENA_RADIUS と同じ）

	// 床の円い板。PlayScene が作って MeshManager に預け、StoneFloor が大理石の画像を敷いて描く
	static constexpr const char* FLOOR_MESH_KEY  = "stage_floor";
	static constexpr float       FLOOR_RADIUS    = ARENA_RADIUS + 1.2f;  // 手すりの外まで少し広く（手すりの足元で床が切れて見えないように）
	static constexpr float       FLOOR_THICKNESS = 0.03f;                // 岩の上の面（y=-0.04）より上に収まる薄さ

private:
	// 部品のモデルの名前（MeshManager のキーにもそのまま使う）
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

public:
	// PlayScene が、このフォルダのモデルを全部 MeshManager に預ける
	static constexpr const char* MODEL_FOLDER = "assets/model/moon_plaza/";
	static constexpr const char* MODEL_NAMES[] =
	{
		PLAZA_MODEL, GARDEN_MODEL, ISLAND_LARGE_MODEL, ISLAND_SMALL_MODEL, ISLAND_LONG_MODEL,
		BRIDGE_MODEL, STAIRS_MODEL, PINE_MODEL, PINE_TALL_MODEL, FLOWERS_MODEL, FLOWERS_GLOW_MODEL,
		TOWER_MODEL, ARCHWAY_MODEL, GATEPOST_MODEL, GATEPOST_GLOW_MODEL, GAZEBO_MODEL, GAZEBO_GLOW_MODEL,
		CASTLE_MODEL, CASTLE_GLOW_MODEL, MOON_STATUE_MODEL, RUIN_MODEL, RUBBLE_MODEL, PEDESTAL_MODEL,
		CRYSTAL_BIG_MODEL, CRYSTAL_BASE_MODEL, BALUSTRADE_MODEL, LANTERN_MODEL, LANTERN_GLOW_MODEL,
		CRYSTAL_MODEL, BANNER_MODEL,
	};

private:
	// 部品を1つ置く
	FieldProp* AddProp(const char* modelName, const Vector3& position, float yawRadians, float scale = 1.0f);
	FieldProp* AddGlowProp(const char* modelName, const Vector3& position, float yawRadians, float scale = 1.0f);

	// 場所ごとにまとめて置く（AI 版の ArenaScene と同じ順番。乱数の並びが同じになるように）
	void PlaceRim(SeededRandom& random);
	void PlaceGarden(float angleRadians, SeededRandom& random);
	void PlaceBridgeIsland(float side, SeededRandom& random);
	void PlaceStairTerrace(float side, bool hasGazebo, SeededRandom& random);
	void PlaceFarIslands(SeededRandom& random);
	void PlaceFarIsland(int kind, float angleDegrees, float distance, float height, float radius, int pineCount, int index, SeededRandom& random);
	void PlacePathLanterns();
	void PlaceCastle();

	// 何個かの部品を組み合わせた物を置く
	void AddIsland(int kind, const Vector3& position, float yawRadians, float radius, int pineCount, SeededRandom& random);
	void AddPine(const Vector3& position, float minScale, float maxScale, SeededRandom& random);
	void AddFlowers(const Vector3& position, SeededRandom& random);
	void AddLantern(const Vector3& position, float yawRadians, float scale = 1.0f);
	void AddCrystal(const Vector3& position, float scale);
	void AddBigCrystal(const Vector3& position, float yawRadians, float scale);

	int m_crystalCount = 0;  // 小さな水晶を置いた数。水晶ごとに向きをずらすのに使う
};
