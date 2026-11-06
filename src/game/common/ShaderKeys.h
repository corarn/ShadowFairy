#pragma once

// 2つ以上のクラスが使うシェーダーの登録名（1つのクラスしか使わないものは、そのクラスに置く）
constexpr const char* SHADER_3D_KEY = "Shader3D";  // 地面・プレイヤー・リング・敵を描く、ふつうのシェーダー