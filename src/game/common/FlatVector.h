#pragma once
#include "system/commontypes.h"

// from → to の矢印を、高さ（y）を 0 にして返す。長さはそのまま（向きだけ欲しいときは呼んだ側で Normalize する）
// 世界は地面が y=0 で、当たり判定・追いかけ・向きはどれも高さを見ないため
Vector3 ComputeFlatVector(Vector3 from, Vector3 to);
