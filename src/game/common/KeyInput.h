#pragma once

// Title・Clear・GameOver の「何かキーを押して」で使う
bool IsAnyKeyTriggered();

// Title のメニュー・Clear・GameOver の決定。プレイ中に使わないキーにして、移動キーで飛ばされないようにする
bool IsDecideKeyTriggered();
