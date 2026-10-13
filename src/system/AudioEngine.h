#pragma once

#include <Audio.h>		// DirectXTK for Audio（DirectX::AudioEngine / SoundEffect / SoundEffectInstance）
#include <memory>
#include <string>
#include <unordered_map>

// リンクライブラリ（xaudio2.lib / ole32.lib）は AudioEngine.cpp 側の #pragma comment で解決する。
// DirectXTK.lib 本体は renderer.h で既にリンク済み。

// サウンド全体を管理する static クラス（Renderer と同じ流儀）。中身は DirectXTK for Audio（XAudio2）。
// クラス名が DirectXTK の DirectX::AudioEngine と同名だが、プロジェクト内に
// using namespace DirectX が無いので衝突しない（本クラス内では必ず DirectX:: を付けて区別する）。
//
// 再生はファイル名を渡すだけ。ファイル名だけなら既定フォルダ
// （SE: assets\se\ ／ BGM: assets\bgm\）から探し、
// パス区切り（\ または /）を含む場合はそのままのパスで探す。
//
// 使い方（組み込み時）:
//   gameinit()    → AudioEngine::Init();
//   gameupdate()  → AudioEngine::Update();		// 毎フレーム必須
//   gamedispose() → AudioEngine::Dispose();
//   任意の場所    → AudioEngine::PlaySe(L"shot0.wav");
//                   AudioEngine::PlayBgm(L"sample000.wav");
//                   AudioEngine::PlaySe(L"assets\\model\\starwars\\sound\\TL-SHT-1.WAV");	// パス指定も可
class AudioEngine
{
public:
	// エンジンを初期化する（XAudio2 が必要とする COM の初期化もここで行う）。
	// 失敗しても Play 系が何もしなくなるだけで、ゲーム進行には影響しない（フォントと同じ方針）。
	static HRESULT Init();

	// エンジンの内部更新。毎フレーム呼ぶこと（ワンショット再生の後始末やデバイスロスト検知を行う）
	static void Update();

	// 全解放（BGM → SE キャッシュ → エンジン → COM の順。順序を崩さないこと）
	static void Dispose();

	// 効果音をワンショット再生する（同じ SE の多重再生も可）。
	// fileName: 例 L"shot0.wav"（assets\se\ から探す）、またはパス指定
	static void PlaySe(const std::wstring& fileName, float volume = 1.0f);

	// BGM を再生する（既に鳴っている BGM は止めて差し替える）。
	// fileName: 例 L"sample000.wav"（assets\bgm\ から探す）、またはパス指定
	static void PlayBgm(const std::wstring& fileName, float volume = 1.0f, bool loop = true);

	// BGM を停止する
	static void StopBgm();

	// BGM の音量を変える（0.0〜1.0）
	static void SetBgmVolume(float volume);

	static bool IsInitialized() { return m_engine != nullptr; }

private:
	// WAV を読み込んでキャッシュから返す（初回のみファイル読み込み。失敗時は nullptr）
	static DirectX::SoundEffect* GetOrLoad(const std::wstring& path);

	static std::unique_ptr<DirectX::AudioEngine> m_engine;

	// パス → 読み込み済み SE。読み込み失敗も nullptr で記録し、毎回ディスクを叩かないようにする
	static std::unordered_map<std::wstring, std::unique_ptr<DirectX::SoundEffect>> m_effects;

	// 再生中の BGM（参照元の SoundEffect より先に破棄すること）
	static std::unique_ptr<DirectX::SoundEffectInstance> m_bgm;

	static bool m_comInitialized;
};
