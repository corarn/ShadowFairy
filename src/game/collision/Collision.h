#pragma once

class Player;
class RingWeapon;
class Enemy;

// めり込んだぶんを半分ずつ離す。プレイヤーが動いた後・カメラの前に呼ぶ
void SeparatePlayers(Player* left, Player* right);

// 当たってたらtrue
bool IsRingHittingEnemy(RingWeapon* ringWeapon, Enemy* enemy);