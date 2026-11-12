#pragma once

class Player;
class RingWeapon;
class Enemy;

// めり込んだぶんを半分ずつ離す。プレイヤーが動いた後・カメラの前に呼ぶ
void SeparatePlayers(Player* left, Player* right);

// リングが敵に触れていたら true（高さは見ない）。HP は減らさない
bool IsRingHittingEnemy(RingWeapon* ringWeapon, Enemy* enemy);

// 敵がplayerにすり抜けたまま重なっていたら true（高さは見ない）。HP は減らさない
bool IsEnemyOverlappingPlayer(Enemy* enemy, Player* player);

// 敵の攻撃の円に player の体が触れていたら true（高さは見ない）。HP は減らさない
bool IsPlayerInEnemyAttackRange(Enemy* enemy, Player* player);