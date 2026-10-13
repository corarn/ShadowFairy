#include "AudioEngine.h"

#include <cstdio>
#include <exception>

#pragma comment(lib, "xaudio2.lib")
#pragma comment(lib, "ole32.lib")	// CoInitializeEx / CoUninitialize

// static メンバの実体
std::unique_ptr<DirectX::AudioEngine> AudioEngine::m_engine;
std::unordered_map<std::wstring, std::unique_ptr<DirectX::SoundEffect>> AudioEngine::m_effects;
std::unique_ptr<DirectX::SoundEffectInstance> AudioEngine::m_bgm;
bool AudioEngine::m_comInitialized = false;

namespace
{
	// ファイル名だけ渡されたときに探す既定フォルダ
	constexpr const wchar_t* kSeDir = L"assets\\se\\";
	constexpr const wchar_t* kBgmDir = L"assets\\bgm\\";

	// ファイル名 → 実際に開くパス。
	// パス区切りを含む場合は呼び出し側の指定をそのまま使い、
	// ファイル名だけなら既定フォルダから探す。
	std::wstring ResolvePath(const wchar_t* defaultDir, const std::wstring& fileName)
	{
		if (fileName.find(L'\\') != std::wstring::npos ||
			fileName.find(L'/') != std::wstring::npos)
		{
			return fileName;
		}
		return defaultDir + fileName;
	}
}

/**
 * @brief エンジンを初期化する（COM 初期化込み）
 */
HRESULT AudioEngine::Init()
{
	if (m_engine) { return S_OK; }	// 二重初期化は無視

	// XAudio2 は COM を使うので先に初期化する（このアプリでは他の誰も COM を初期化していない）。
	// S_FALSE（既に初期化済み）も成功扱い。RPC_E_CHANGED_MODE（別モードで初期化済み）は
	// 自分では何もせず、そのままエンジン生成を試みる。
	HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (SUCCEEDED(hr))
	{
		m_comInitialized = true;	// 自分が初期化した場合だけ Dispose で CoUninitialize する
	}
	else if (hr != RPC_E_CHANGED_MODE)
	{
		return hr;
	}

	DirectX::AUDIO_ENGINE_FLAGS eflags = DirectX::AudioEngine_Default;
#ifdef _DEBUG
	eflags |= DirectX::AudioEngine_Debug;	// デバッグ時は XAudio2 のデバッグ出力を有効化
#endif

	try
	{
		// オーディオデバイスが無い環境では例外にならず「サイレントモード」で動く
		m_engine = std::make_unique<DirectX::AudioEngine>(eflags);
	}
	catch (const std::exception& e)
	{
		// XAudio2 の生成自体に失敗（ランタイム欠落等）。サウンド無しでゲームは続行できる
		std::fprintf(stderr, "AudioEngine: init failed: %s\n", e.what());
		m_engine.reset();
		return E_FAIL;
	}

	return S_OK;
}

/**
 * @brief エンジンの内部更新（毎フレーム呼ぶ）
 */
void AudioEngine::Update()
{
	if (!m_engine) { return; }

	if (!m_engine->Update() && m_engine->IsCriticalError())
	{
		// デバイスロスト（再生デバイスが抜かれた等）。復帰を試みる
		m_engine->Reset();
	}
}

/**
 * @brief 全解放
 */
void AudioEngine::Dispose()
{
	// 破棄順序が重要: BGM インスタンス → SoundEffect キャッシュ → エンジン → COM
	StopBgm();
	m_effects.clear();
	m_engine.reset();

	if (m_comInitialized)
	{
		CoUninitialize();
		m_comInitialized = false;
	}
}

/**
 * @brief 効果音をワンショット再生する
 */
void AudioEngine::PlaySe(const std::wstring& fileName, float volume)
{
	if (!m_engine) { return; }

	if (DirectX::SoundEffect* effect = GetOrLoad(ResolvePath(kSeDir, fileName)))
	{
		effect->Play(volume, 0.0f, 0.0f);	// (volume, pitch, pan)
	}
}

/**
 * @brief BGM を再生する（既存の BGM は止めて差し替える）
 */
void AudioEngine::PlayBgm(const std::wstring& fileName, float volume, bool loop)
{
	if (!m_engine) { return; }

	DirectX::SoundEffect* effect = GetOrLoad(ResolvePath(kBgmDir, fileName));
	if (effect == nullptr) { return; }

	StopBgm();

	m_bgm = effect->CreateInstance();
	if (!m_bgm) { return; }

	m_bgm->SetVolume(volume);
	m_bgm->Play(loop);
}

/**
 * @brief BGM を停止する
 */
void AudioEngine::StopBgm()
{
	if (m_bgm)
	{
		m_bgm->Stop();
		m_bgm.reset();
	}
}

/**
 * @brief BGM の音量を変える
 */
void AudioEngine::SetBgmVolume(float volume)
{
	if (m_bgm)
	{
		m_bgm->SetVolume(volume);
	}
}

/**
 * @brief WAV を読み込んでキャッシュから返す
 */
DirectX::SoundEffect* AudioEngine::GetOrLoad(const std::wstring& path)
{
	if (!m_engine) { return nullptr; }

	// 読み込み失敗（nullptr）もキャッシュされているので、そのまま返す
	auto it = m_effects.find(path);
	if (it != m_effects.end()) { return it->second.get(); }

	try
	{
		auto effect = std::make_unique<DirectX::SoundEffect>(m_engine.get(), path.c_str());
		DirectX::SoundEffect* raw = effect.get();
		m_effects.emplace(path, std::move(effect));
		return raw;
	}
	catch (const std::exception&)
	{
		// ファイルが無い・形式非対応など。失敗を記録して以後は静かに無視する
		std::fwprintf(stderr, L"AudioEngine: failed to load %s\n", path.c_str());
		m_effects.emplace(path, nullptr);
		return nullptr;
	}
}