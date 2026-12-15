//----------------------------------------------------------------------------
//! @file  PlayScene.h
//! @brief 遊ぶ画面 PlayScene の宣言
//----------------------------------------------------------------------------
#pragma once
#include "system/IScene.h"    // 基底クラス SceneBase
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"
#include "game/camera/FollowCamera.h"             // std::unique_ptr で持つ型 FollowCamera
#include "game/actor/EnemySpawner.h"              // std::unique_ptr で持つ型 EnemySpawner
#include "game/effect/WorldFloatingLights.h"      // 値メンバーの型 WorldFloatingLights
#include "game/effect/TwinklingStars.h"           // 値メンバーの型 TwinklingStars
#include "game/effect/FallingPetals.h"            // 値メンバーの型 FallingPetals
#include "game/effect/FlutteringButterflies.h"    // 値メンバーの型 FlutteringButterflies

/*　　--前方宣言（ポインタで持つだけ！だけだからね！）--　　*/

//! 操作する2体。ポインタで持つだけなので、完全な定義は game/actor/Player.h にある
class Player;

//! 2体の間を往復するリング。ポインタで持つだけなので、完全な定義は game/actor/RingWeapon.h にある
class RingWeapon;

//! 敵。ポインタで扱うだけなので、完全な定義は game/actor/Enemy.h にある
class Enemy;

//! 共有 HP のバー。ポインタで持つだけなので、完全な定義は game/ui/HpBar.h にある
class HpBar;

//============================================================================
//! 遊ぶ画面
//! @detail 2体のプレイヤー・リング・敵・ステージを作り、当たり判定とカメラを呼ぶ順番を決めます。
//============================================================================
class PlayScene : public SceneBase
/*　class：クラスを定義する
* 　PlayScene：今回作るクラス名
* 　: 　：継承するクラスを指定
* 　public：publicを継承
* 　SceneBase：継承元となる基底クラス
* 
* 　SceneBaseクラスを継承して、PlaySceneクラスを作っている。
*/
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//! コピーで作れなくする
	PlayScene(const PlayScene&)              = delete;    //!< コピーして作るのを禁止
	PlayScene& operator = (const PlayScene&) = delete;    //!< コピーして代入するのを禁止
	/*　PlayScene：コピーコンストラクタ（コピーして作るときに呼ばれるコンストラクタ）
	* 　const：参照を通してコピー元を変更できない
	* 　PlayScene：コピー元のオブジェクト型
	* 　&　：参照
	* 　= delete：この関数の使用を禁止する
	* 
	* 　PlayScene&：戻り値の型（PlaySceneの参照）
	* 　operator =：代入演算子
	* 　const PlayScene&：コピー元のオブジェクトを参照で受け取る
	* 　= delete：この関数の使用を禁止する
	* 
	* 　コピーで作るというのは
	*  　PlayScene a;
	*	PlayScene b = a;   // ← a のコピーで b を作る（これを禁止）
	*	b = a;             // ← a の中身を b に代入する（これも禁止）
	*
	*	なんでコピーしたらあかんのか
	*	Player* m_leftPlayer = nullptr;
	*	これをコピーすると住所の紙だけがコピーされる
	*	a.m_leftPlayer ─┐
	*			├→ 同じ Player（1体しかいない）
	*	b.m_leftPlayer ─┘
	*
	*	a が消えて Player が消える → b の紙は、消えた Player を指したまま（ぶら下がり）
	*
	*	ゲーム画面は同じものが2つある状態にしたくないので、コピー自体を出来なくする
	*	書かなくてもコピーはエラーになるけど、それでも書くのは
	*	わざとコピーを禁止しているという意図が読む人に伝わる
	*	この先 親の SceneBase の作りが変わっても、PlayScene のコピー禁止が残るから
	*/

	//  PlayScene() コンストラクタの中身が空で、カメラや敵などは Init() の中で作る
	//! @detail explicit は、引数を足したときに暗黙の型変換を防ぐために付けています。
	explicit PlayScene();
	/*　explicit：暗黙の型変換などを禁止する
	* 　PlayScene：コンストラクタ名
	* 　()　：引数なし
	* 
	* 　暗黙の型変換とは
	* 　書いた覚えのない変換を、コンパイラが勝手にやること
	* 　もし PlayScene(int stageNumber); のように、引数を1つ足したとすると
	*
    * 　explicit なし：PlayScene scene = 3;   ← 通ってしまう（3 が勝手に PlayScene に変換される）
    * 　explicit あり：PlayScene scene = 3;   ← エラーになる
    *        　　　　  PlayScene scene(3);    ← 明示的に書いたときだけ通る
	* 　explicitは、特に引数が1つのコンストラクタで、意図しない暗黙の型変換を防ぐために使われる。
    * 　引数がない場合や、複数ある場合にも使用できる。
	* 
	* 　コンストラクタとは
	* 　オブジェクトが生成されるときに自動的に呼び出される特別な関数。
	*/

	//!@}
	//--------------------------------------------------------------
	//! @name SceneBase の継承関数
	//--------------------------------------------------------------
	//!@{

	//  モデルとシェーダーを読み込み、ステージ・プレイヤー・リング・カメラ・UI・広場の粒を作る
	void Init() override;

	//  物を動かし、当たり判定を調べ、クリアとゲームオーバーを判定し、カメラを動かす
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  3D の物、広場の粒、UI の順に描く
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  広場の粒が GPU に作ったものを手放す
	void Dispose() override;

	/*　void：戻り値がない
	* 　Init：初期化する
	* 　Update：更新する
	* 　Draw：描画する
	* 　Dispose：使用したリソースなどを解放する
	* 　uint64_t：符号なし64ビット整数型
	* 　delta：差分・変化量
	* 　Time：時間
	* 　Microseconds：マイクロ秒
	* 　override：基底クラスの仮想関数を正しくオーバーライドしているか確認する
	* 
	* 　overrideとは
	* 　正しくオーバーライドできているかコンパイラに確認させるためのキーワード。
	* 
	* 　Dispose で手放すもの
    * 　m_ambientLights / m_twinklingStars / m_fallingPetals / m_flutteringButterflies
    *　（広場の粒4種類が GPU に作ったもの）
    *
    *　 Dispose で手放さないもの
    * 　モデルとシェーダー（MeshManager・ShaderManager の中身）
    * 　→ 次のプレイでも使うので残しておく。だから LoadResources は2回目から読まない
	*/

	//!@}

private:
	/*　このクラスの外からは直接アクセスできない。
	*/
	//--------------------------------------------------------------
	//! @name 所有する部品
	//--------------------------------------------------------------
	//!@{

	//! カメラ。描画の前提を決める側なので、GameObject にせず、シーンで持つ
	std::unique_ptr<FollowCamera> m_camera;
	/*　std::　：C++の標準ライブラリの名前空間
	* 　unique：唯一の・単独の
	* 　ptr：ポインタの略
	* 　unique_ptr：オブジェクトを単独で所有するスマートポインタ
	* 　< >　：テンプレート引数を指定する
	* 　FollowCamera：所有するオブジェクトの型
	* 　m_camera：メンバ変数名
	* 
	* 　unique_ptrとは
	* 　オブジェクトの所有権と寿命を管理するスマートポインタ。
	* 　・ 1つのオブジェクトを単独で所有する。
    * 　・ 所有権をコピーできない。
    * 　・ 所有権を移動することはできる。
    * 　・ 所有しているオブジェクトを、持ち主（PlayScene）が消えるときに自動的に破棄する。
    * 　・ 自分で delete を書く必要がない。
	* 
	* 　この段階では、カメラを所有するためのスマートポインタを用意しているだけ。
	* 　実際にカメラを生成するのは、PlayScene.cpp の Init() の中。
	*/

	//!@}
	//--------------------------------------------------------------
	//! @name 借りている部品
	//--------------------------------------------------------------
	//!@{

	//! 持ち主は m_gameobjects。Update でカメラの向きを渡すために持つ
	Player* m_leftPlayer  = nullptr;    //!< 左のプレイヤー
	Player* m_rightPlayer = nullptr;    //!< 右のプレイヤー
	/*
	 * Player       : プレイヤークラス
	 * *            : ポインタ
	 * m_leftPlayer : Playerのアドレスを保持するメンバ変数
	 * nullptr      : まだ何のオブジェクトも指していない状態
	 *
	 * 新しくプレイヤーを生成するんじゃなく、
	 * 既に存在するプレイヤーを外部から操作するために使う。
 	 * プレイヤーの実体の所有者は m_gameobjects。
	 * 
	 * 自分で持つんじゃなくて、必要な時に使えるようにアドレスを持ってる。
     */

	RingWeapon* m_ring = nullptr;    //!< 当たり判定で使う。持ち主は m_gameobjects

	HpBar* m_hpBar = nullptr;    //!< 共有 HP の割合を毎フレーム渡す。持ち主は m_gameobjects

	//!@}
	//--------------------------------------------------------------
	//! @name 所有する部品
	//--------------------------------------------------------------
	//!@{

	//! 敵を出現させるクラス
	std::unique_ptr<EnemySpawner> m_enemySpawner;
	/*　std::　　　　　：C++の標準ライブラリの名前空間
	* 　unique_ptr　　：オブジェクトを単独で所有し、自動で破棄するスマートポインタ
	* 　EnemySpawner　：所有するオブジェクトの型（敵を出すクラス）
	* 　m_enemySpawner：所有するためのメンバ変数
	* 
	* 　newはdeleteを書き忘れるとちゃんと破棄されないためこっちのほうがいい
	*/

	//! 広場全体を漂う光の点。広場に浮かぶ粒は全部、3D の物の後、UI の前に描く
	WorldFloatingLights   m_ambientLights;            //!< 広場を漂う光の粒
	TwinklingStars        m_twinklingStars;           //!< 空中でまたたく星
	FallingPetals         m_fallingPetals;            //!< 上から落ちてくる花びら
	FlutteringButterflies m_flutteringButterflies;    //!< ふらふら飛ぶ光る蝶
	/*　あるクラスが別のクラスのオブジェクトを直接持つ設計
	* 
	* 　オブジェクト指向では「コンポジション（合成）」という
	* 　継承（is-a）　～の一種である
	* 　合成（has-a） ～を持っている
	* 
	* 　PlaySceneは光の粒の一種じゃなくて、光の粒を持っているので合成。
	* 
	*　 WorldFloatingLights（クラス名）
    * 　m_ambientLights（メンバ変数名）
    *
    *　 WorldFloatingLightsクラスの機能をPlaySceneで使うために、
    * 　オブジェクトをメンバ変数として持っている。
	* 
	* 　特徴
	* 　プレイシーンの生成に伴ってオブジェクトも生成される。
	* 　プレイシーンの破棄に伴ってオブジェクトも破棄される。
	* 　メンバ関数を呼び出すときは「.」を使う。
	* 　この宣言だけでは光の粒はまだ生成されない。Initで生成される。
	*/

	//!@}
	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	//! モデルとシェーダーを読み込んだか
	//! MeshManager の中身はシーンが変わっても残るため、2回目のプレイで読み直さないように使う
	static bool m_isResourceLoaded;
	/*　static　　：クラスの全オブジェクトで共有する
	* 　bool　　　：trueまたはfalseを扱うデータ型
	* 　m_　　　　：メンバ変数を表す命名規則
	* 　is　　　　：～であるか
	* 　Resource：リソース（モデルやシェーダーなど）
	* 　Loaded   : 読み込み済み
    *　 true     : リソース読み込み済み
    * 　false    : リソース未読み込み
	* 
	* 　モデルやシェーダーがすでに読み込まれているかを管理するための変数。
	* 　staticを使うことで、PlaySceneのオブジェクトが変わっても読み込み状態を保持し、重複読み込みを防いでいる。
	*/

	//!@}
	//--------------------------------------------------------------
	//! @name 内部処理
	//--------------------------------------------------------------
	//!@{

	//  モデルとシェーダーを読み込み、登録する。Init から1回だけ呼ぶ
	void LoadResources();
	/*　void　　　：戻り値がない
	* 　Load　　　：読み込む
	* 　Resources：リソース（モデルやシェーダーなど）
	* 　()　　　　：引数なし
	* 
	* 　m_isResourceLoadedで読み込みの状態を管理することで、
	* 　リソースの重複読み込みを防ぐ。
	* 
	* 　リソースの読み込み処理を別の関数にまとめることで、
	* 　Initの処理を分かりやすくしてる。
	* 　1回目のプレイ：Init → LoadResources を呼ぶ → false なので全部読む → 最後に true にする
    * 　2回目のプレイ：Init → LoadResources を呼ぶ → true なので、すぐ return
	*/

	//  消える印がない物を動かし、印がある物を取り除き、追加待ちの物を加える
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void UpdateGameObjects(uint64_t deltaTimeMicroseconds);
	/*　PlaySceneが管理しているゲームオブジェクトを更新し、削除予定のオブジェクトを取り除き、
    * 　追加待ちのオブジェクトを管理対象に加えるための関数。
	* 
	* 　void：戻り値がない
	* 　Update：更新する
	* 　GameObjects：ゲームオブジェクト
	* 　uint64_t：符号なし64ビット整数型
	* 　delta：差分・変化量
	* 　Time：時間
	* 　Microseconds：マイクロ秒
	* 　deltaTimeMicroseconds：前のフレームからの経過時間
	* 　
	* 　ゲームオブジェクトを順番に更新している途中で、管理している配列などの
	* 　要素を追加・削除すると、イテレータの無効化によって不具合が発生する可能性がある。
	* 　イテレータ ＝ 一覧の中の「今ここを見ている」という目印
	*
    * 　vector の中身（3個ぶんの席しかない）
    * 　[Player][Ring][Enemy]
    * 　 　↑ 目印（今ここを Update 中）
	*
    * 　回している途中で push_back すると、席が足りないので
    * 　vector は全部を広い別の場所へ引っ越す
    * 　[Player][Ring][Enemy][新しい敵][ ][ ]   ← 新しい場所
    * 
    * 　目印は、前の場所を指したまま → 引っ越し済みの空き家を見に行って壊れる（＝無効化）
	* 　そのために追加・削除の処理を適切なタイミングまで遅らせることで、安全に管理できる。
	* 
	* 　オブジェクトの更新開始
	* 　更新処理を行う
	* 　更新処理が終了
	* 　削除予定のモノを取り除く
	* 　追加待ちの物を加える
	*/

	//  firstLayer〜lastLayer のレイヤーの物だけを描く。firstLayer と lastLayer も含む
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	//! @param [in] firstLayer            描く最初のレイヤー
	//! @param [in] lastLayer             描く最後のレイヤー
	void DrawGameObjects
	(
		uint64_t deltaTimeMicroseconds, 
		int firstLayer,
		int lastLayer
	);
	/*　void：戻り値がない
	* 　Draw：描画する
	* 　GameObjects：ゲームオブジェクト
	* 　int：整数型
	* 　firstLayer：描画する最初のレイヤー
	* 　lastLayer：描画する最後のレイヤー
	* 
	* 　レイヤーとは
	* 　ゲームオブジェクトをグループ分けして、描画順序などを管理するための仕組み。
	* 
	* 　ゲームオブジェクトを描画するための関数。
	* 　PlayScene::Draw の中の順番（数字はレイヤーの番号）
	*
    * 　DrawGameObjects(0 〜 2)   ← 3Dオブジェクト（0:ステージ、1:敵、2:プレイヤーとリング）
    * 　m_ambientLights.Draw など ← エフェクト（この関数ではない）
    * 　DrawGameObjects(3 〜 3)   ← UI（HPバー）
	* 
	* 　firstLayerとlastLayerを引数として受け取ることで、指定した範囲のゲームオブジェクトを描画できる。
	* 
	* 　これで、3Dオブジェクトの後、UIの前にエフェクトを描けるように、描画の順序を管理するために使う。
	*/

	//  .gmdl のモデルを1つ読み込み、MeshManager に登録する
	//! @param [in] meshKey   登録名
	//! @param [in] modelPath .gmdl のファイルのパス
	void RegisterGmdlModel
	(
		const char* meshKey,
		const char* modelPath
	);
	/*　Register：登録する
	* 　Gmdl：.gmdlというモデルファイルの形式
	* 　Model：3Dモデル
	* 　const：今回はポインタを通して文字の内容を変更できない
	* 　char：文字を扱うデータ型
	* 　*　：ポインタ
	* 　meshKey：モデルの登録名
	* 　modelPath：モデルファイルの保存場所
	* 
	* 　同じ meshKey で2つ登録している
    * 　mesh          … モデルの形のデータ（頂点など）
    * 　meshRenderer  … そのモデルを GPU で描くための道具
	* 
	* 　モデルの登録名とファイルパスを引数として受け取り、指定した3Dモデルを読み込んでMeshManagerに登録するための関数。
	* 　引数を変えることで、異なるモデルの読み込み処理を再利用できる。
	*/

	//!@}
};

REGISTER_CLASS(PlayScene)
