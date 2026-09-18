#pragma once
#include <cstdint>
#include <vector>
#include <memory>
#include <array>
#include <cassert>
#include <typeinfo>
#include <utility>

// 前方宣言
class gameobject;

// シーンインタフェース
class IScene // シーンを名乗るなら init update draw dispose の4つは絶対に用意しろ」という契約書です。中身ゼロの約束事だけのクラス。
{
public:
	IScene() = default;
	virtual ~IScene() = default;
	virtual void init() = 0;
	virtual void update(uint64_t delta) = 0;  // この関数は中身を書かない。継承した子が必ず書け。書かなかったらコンパイルエラーにするぞ！
	virtual void draw(uint64_t delta) = 0;
	virtual void dispose() = 0;
};

class SceneBase : public IScene 
{
public:
	static constexpr uint32_t LAYERMAX = 4;  // ただの定数。「レイヤーは4枚」。背景・敵・プレイヤー・UI みたいに描画順で分ける想定

protected:
	using ObjectList = std::vector<std::unique_ptr<gameobject>>;  // gameobject 1個を「持ち主は自分だけ」として抱えるポインタ。持ち主が消えたら中身も自動で delete される
	using LayerArray = std::array<ObjectList, LAYERMAX>;

	LayerArray m_gameobjects;			// 描画・更新対象
	LayerArray m_pendingAddObjects;		// 次フレームで追加するオブジェクト

public:
	template <typename T>  // T のところに好きなクラス名を入れて使える型
	T* addGameObject(int layer)
	{
		assert(layer >= 0 && layer < static_cast<int>(LAYERMAX));

		auto obj = std::make_unique<T>(this);
		obj->init();

		T* rawPtr = obj.get();
		m_pendingAddObjects[layer].push_back(std::move(obj));

		return rawPtr;
	}

	template <typename T>
	T* GetGameObject()
	{
		for (auto& objectList : m_gameobjects)
		{
			for (auto& object : objectList)		// object は unique_ptr<gameobject>&
			{
				if (typeid(*object) == typeid(T))	// RTTI で厳密に型一致を判定
				{
					return static_cast<T*>(object.get());
				}
			}
		}
		return nullptr;
	}

	template <typename T>
	std::vector<T*> GetGameObjects()
	{
		std::vector<T*> objects;

		for (auto& objectList : m_gameobjects)
		{
			for (auto& object : objectList)
			{
				if (typeid(*object) == typeid(T))
				{
					objects.push_back(static_cast<T*>(object.get()));
				}
			}
		}
		return objects;
	}
};