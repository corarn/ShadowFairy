#pragma once

class Player;

// めり込んだぶんの半分ずつ、互いに遠ざかる向きへ離す。
// 妖精が動いた後、カメラが追う前に PlayScene が毎フレーム呼ぶ
void SeparatePlayers(Player* left, Player* right);