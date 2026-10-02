#pragma once

class Player;

// めり込んだぶんを半分ずつ離す。妖精が動いた後・カメラの前に呼ぶ
void SeparatePlayers(Player* left, Player* right);