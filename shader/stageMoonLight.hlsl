// 月の広場を照らす月の光（AI 版の ArenaScene と同じ向きと色）。stageVS と stageFloorVS の両方が使うので1か所に置く
static const float3 MOON_DIRECTION = float3(-0.42, 0.55, 0.72);  // 地面から月へ向かう向き
static const float3 MOON_COLOR     = float3(3.9, 3.85, 4.6);     // 少し青い白
static const float3 NIGHT_AMBIENT  = float3(0.25, 0.28, 0.45);   // 月の当たらない面の明るさ（夜空の青）
