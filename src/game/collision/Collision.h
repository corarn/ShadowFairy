//----------------------------------------------------------------------------
//! @file  Collision.h
//! @brief プレイヤー・リング・敵の当たり判定をする関数の宣言
//----------------------------------------------------------------------------
#pragma once

//! 調べるプレイヤー。ポインタで受け取るだけなので、完全な定義は Player.h にある
class Player;

//! 調べるリング。ポインタで受け取るだけなので、完全な定義は RingWeapon.h にある
class RingWeapon;

//! 調べる敵。ポインタで受け取るだけなので、完全な定義は Enemy.h にある
class Enemy;

//  めり込んだぶんを半分ずつ離す。プレイヤーが動いた後・カメラの前に呼ぶ
//! @param [in,out] left  片方のプレイヤー。nullptr のときは何もしない
//! @param [in,out] right もう片方のプレイヤー。nullptr のときは何もしない
void SeparatePlayers(Player* left, Player* right);

//  リングが敵に触れていたら true（高さは見ない）。HP は減らさない
//! @param [in] ringWeapon 調べるリング。nullptr のときは false を返す
//! @param [in] enemy      調べる敵。nullptr のときは false を返す
bool IsRingHittingEnemy(RingWeapon* ringWeapon, Enemy* enemy);

//  敵が player にすり抜けたまま重なっていたら true（高さは見ない）。HP は減らさない
//! @param [in] enemy  調べる敵。nullptr のときは false を返す
//! @param [in] player 調べるプレイヤー。nullptr のときは false を返す
bool IsEnemyOverlappingPlayer(Enemy* enemy, Player* player);

//  敵の攻撃の円に player の体が触れていたら true（高さは見ない）。HP は減らさない
//! @param [in] enemy  攻撃する敵。nullptr のときは false を返す
//! @param [in] player 調べるプレイヤー。nullptr のときは false を返す
bool IsPlayerInEnemyAttackRange(Enemy* enemy, Player* player);