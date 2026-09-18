#include "PlayScene.h"

PlayScene::PlayScene()
{
}

void PlayScene::init()
{
	// 原点を斜め上から見下ろす位置に置く
	camera = std::make_unique<FreeCamera>
		(
			Vector3(0, 30, -100),  // カメラの位置
			Vector3(0, 0, 0),      // 注視点（どこを見るか）
			Vector3(0, 1, 0)       // 上方向（Y軸プラスが上）
		);

	// 箱の頂点データとシェーダーをGPUに作る。使いまわすのは１回だけでいい
	BoxDrawerInit();
}

void PlayScene::update(uint64_t deltatime)
{

}

void PlayScene::draw(uint64_t deltatime)
{
	// ビュー行列と射影行列をGPUへ送る。これより前に描くと位置が確定しない
	camera->Draw();

	BoxDrawerDraw
	(
		20.0f, 20.0f, 20.0f,            // 幅・高さ・奥行
		Color(1.0f, 0.5f, 0.0f, 1.0f),  // 色（R,G,B,A）オレンジ
		0.0f, 0.0f, 0.0f                // 位置（原点）
	);
}

void PlayScene::dispose()
{
}
