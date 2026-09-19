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
	UpdateGameObjects(deltatime);
}

void PlayScene::draw(uint64_t deltatime)
{
	// ビュー行列と射影行列をGPUへ送る。これより前に描くと位置が確定しない
	camera->Draw();

	DrawGameObjects(deltatime);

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

void PlayScene::UpdateGameObjects(uint64_t deltatime)
{
	// レイヤーごとに、生きているオブジェクトだけを更新する
	for (auto& objectList : m_gameobjects)  // objectList = ObjectList (vector 1本)
	{
		for (auto& object : objectList)     // object = unique_ptr<gameobject>
		{
			if (object && !object->isDestroyed())
			{
				object->update(deltatime);
			}
		}
	}
	
	// 破棄：レイヤーごとに、破棄フラグがたったものと抜け殻を取り除く
	for (auto& objectList : m_gameobjects)
	{
		std::erase_if(objectList,
			[](const std::unique_ptr<gameobject>& object)
			{
				return object == nullptr || object->isDestroyed();
			});
	}
	
	// 待合室のオブジェクトを本棚へ移す。レイヤー番号を保つため添字で回す
	for (uint32_t layer = 0; layer < LAYERMAX; layer++)
	{
		for (auto& object : m_pendingAddObjects[layer])
		{
			m_gameobjects[layer].push_back(std::move(object));
		}

		// move で中身を抜かれた抜け殻が残るので、まとめて捨てる
		m_pendingAddObjects[layer].clear();
	}
}

void PlayScene::DrawGameObjects(uint64_t deltatime)
{
	// レイヤー０から順に書く。奥のものを先に書き、手前で上書きする
	for (auto& objectList : m_gameobjects)
	{
		for (auto& object : objectList)
		{
			if (!object || object->isDestroyed())
			{
				continue;
			}

			object->draw(deltatime);
		}
	}
}