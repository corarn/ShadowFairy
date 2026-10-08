#pragma once

class Player;
class RingWeapon;
class Enemy;

// めり込んだぶんを半分ずつ離す。プレイヤーが動いた後・カメラの前に呼ぶ
void SeparatePlayers(Player* left, Player* right);

// リングが敵に触れていたら true（高さは見ない）。答えるだけで、HP は減らさない
bool IsRingHittingEnemy(RingWeapon* ringWeapon, Enemy* enemy);