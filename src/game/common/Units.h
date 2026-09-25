#pragma once

// 単位を直すための数。game/ のいろいろなファイルが使うので、1か所にまとめた

// delta はマイクロ秒で渡ってくるので、秒に直すときにこれで割る
constexpr float MICROSECONDS_PER_SEC = 1000000.0f;
