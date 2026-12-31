# FUGU.

[水槽を開く](https://furukawa1020.github.io/fugu-model/)　·　[3Dを見る](https://furukawa1020.github.io/fugu-model/3d.svg)　·　[GLBを保存](https://furukawa1020.github.io/fugu-model/v1/fugu.glb)

![ゆっくり往復するフグ](public/v1/swim.svg)

尾を振って泳ぎ、折り返すときにはこちらを向きます。水槽のフグをタップすると、目をきゅっと閉じて膨らみます。

## APIから呼び出す

公開APIはキー不要のHTTP GETです。[動きの一覧](https://furukawa1020.github.io/fugu-model/api/v1/index.json) ・ [OpenAPI 仕様](https://furukawa1020.github.io/fugu-model/api/v1/openapi.json) ・ [使い方とレスポンス例](API.md)

```sh
base=https://furukawa1020.github.io/fugu-model/api/v1
curl -fsSL "$base/swim/fast/right.svg" -o fugu.svg
curl -fsSL "$base/puff.json"
```

画像のURLは `/{動き}/{速さ}/{最初の向き}.svg` です。`swim/fast/right.svg` は右向きから2倍速で泳ぎ始めます。`puff.svg` のように動きだけでも指定できます。

- 動きは `pet`、`swim`、`puff`、`blink`、`dash`、`sleep`、`balloon`、`still` の8種類です。
- 速さは `slow`、`normal`、`fast`、向きは `left`、`right` です。静止画は `normal` のみ対応します。
- 3Dモデルとプレビューは [3d.json](https://furukawa1020.github.io/fugu-model/api/v1/3d.json) から取得できます。

GitHub Pagesではパス指定で用意済みの画像を取得します。自由なセリフや小数の速度を指定する場合は、リポジトリで `make serve` を実行して [C++の動的API](API.md#セリフと小数の速度を指定する) を起動してください。

## 画像を1つ置く

サイトの画像URL欄に次のアドレスを貼ると、透明な横長の枠をフグが往復します。

```text
https://furukawa1020.github.io/fugu-model/v1/swim.svg
```

Markdownで水槽にも移動できるようにする場合は、この1行を使います。

```md
[![泳ぐフグ](https://furukawa1020.github.io/fugu-model/v1/swim.svg)](https://furukawa1020.github.io/fugu-model/)
```

| 欲しい動き | 画像 | 使いどころ |
| --- | --- | --- |
| ふわふわ浮く、まばたき、膨らむ | [fugu.svg](https://furukawa1020.github.io/fugu-model/v1/fugu.svg) | 正方形のアイコン |
| 左右に泳いで折り返す | [swim.svg](https://furukawa1020.github.io/fugu-model/v1/swim.svg) | ヘッダーや待ち時間 |
| ぷくっと膨らんでしぼむ | [puff.svg](https://furukawa1020.github.io/fugu-model/v1/puff.svg) | お知らせ |
| 目を閉じて漂う | [sleep.svg](https://furukawa1020.github.io/fugu-model/v1/sleep.svg) | おやすみ画面 |
| 空の吹き出しとフグ | [balloon.svg](https://furukawa1020.github.io/fugu-model/v1/balloon.svg) | セリフを重ねる余白 |
| 静止画 | [still.svg](https://furukawa1020.github.io/fugu-model/v1/still.svg) | 動きを抑えたいとき |
| 立体で泳ぐ・回る・膨らむ | [3d.webp](https://furukawa1020.github.io/fugu-model/v1/3d.webp) · [turn.webp](https://furukawa1020.github.io/fugu-model/v1/turn.webp) · [puff.webp](https://furukawa1020.github.io/fugu-model/v1/puff.webp) | アニメーションWebP対応のサイト |

画像として埋め込むと、フグは画像の枠の中で自動再生します。タップ操作は[2Dデモ](https://furukawa1020.github.io/fugu-model/demo.svg)を直接開いて試せます。埋め込み先がSVGを静止画に変換する場合は、アニメーションWebPも試せます。各画像は単独で保存して自分のサーバーから配信できます。

## C++17で生成する

[include/fugu.hpp](include/fugu.hpp) の1ファイルで使えます。外部ライブラリも通信も不要です。

```cpp
#include "fugu.hpp"
#include <fstream>

int main() {
    std::ofstream("pet.svg") << fugu::svg();
    std::ofstream("lane.svg") << fugu::svg({fugu::Mode::swim, 1.25, true});
    std::ofstream("hello.svg") << fugu::balloon("おかえり");
}
```

`fugu::svg({mode, speed, mirror})` はSVG文字列を返します。モードは上のAPIと同じ8種類です。速度は0.1〜5倍で、左右反転は初期値が `false` です。`fugu::balloon()` は空の吹き出しを返します。文字を入れる場合はUTF-8で1行12文字までです。

Web用の静的な配布先一覧は [v1/index.json](https://furukawa1020.github.io/fugu-model/v1/index.json) から取得できます。`base` に各ファイル名をつなげてください。クエリで任意の値を実行する機能はありません。

## ターミナルに泳がせる

C++17コンパイラとMakeがあれば起動できます。

```sh
git clone https://github.com/furukawa1020/fugu-model.git
cd fugu-model
make run
```

WindowsのDeveloper PowerShellでVisual C++を使う場合は次のコマンドでビルドできます。

```powershell
cl /std:c++17 /EHsc /utf-8 /O2 src\terminal.cpp /Fe:fugu.exe
.\fugu.exe
```

| キー | 動き |
| --- | --- |
| Space | 膨らむ |
| Z | 眠る・起きる |
| A / D または ← / → | 左右に向きを変える |
| R | 一回転 |
| Q | 終了 |

24ビットカラーと半ブロック文字を使い、端末のサイズに合わせて立体を描きます。`./.build/fugu --plain` は色なし、`--once` は1枚だけです。リダイレクト時は既定で1枚だけ出力します。

## 3Dモデル

[3D水槽](https://furukawa1020.github.io/fugu-model/3d.svg)の8本の目盛りを押すと、45度ずつ角度を選べます。「まわる」と「およぐ」でアニメーションに戻ります。ブラウザではC++で事前に描画した透過WebPを切り替えます。

自由にカメラを動かすには [fugu.glb](https://furukawa1020.github.io/fugu-model/v1/fugu.glb) をGodotやBlenderに読み込んでください。胴体、尾、左右の胸びれ、両目、口の7パーツで構成しています。色は頂点カラーと `KHR_materials_unlit` で指定しています。

| クリップ | 長さ | 内容 |
| --- | ---: | --- |
| Swim | 8秒 | 尾振り、胸びれ、呼吸、まばたき、膨張 |
| Puff | 4秒 | ため、膨張、しぼみ、揺り戻し |
| Blink | 2秒 | まばたき2回 |
| Sleep | 4秒 | 閉眼、ゆっくりした呼吸 |
| Turn | 8秒 | 一周しながら泳ぐ |

## 制作と公開

| コマンド | 内容 |
| --- | --- |
| `make site` | 2D画像と両デモのSVGを生成 |
| `make api` | 公開APIのSVGとJSONを再生成 |
| `make serve` | C++のHTTPサーバーを127.0.0.1で起動 |
| `make check-api` | 公開プリセットと動的APIの応答をローカルで検証 |
| `make mesh` | GLBを生成 |
| `make previews` | libwebpで立体のアニメーションと8方向のプレビューを生成 |
| `make assets` | 全素材を再生成 |
| `make check` | SVGの時刻や操作先、3Dの姿勢、描画範囲、コンソール出力をテスト |
| `make check-xml` | Expatで全SVGを構文検査 |
| `make check-glb` | Godot 4のヘッドレスモードでGLBを読み込み、モデルとクリップを検証 |

[public](public) が配布用ディレクトリです。GitHub Pagesは `gh-pages` ブランチのルートを公開します。変更後は再生成した `public/` の内容を同ブランチに反映してください。共有URLにはGitHub PagesのJekyllが [index.md](public/index.md) と [OGP画像](public/og-fugu.png) からメタデータを付けます。SNSに貼るURLは [https://furukawa1020.github.io/fugu-model/](https://furukawa1020.github.io/fugu-model/) です。

元絵は [院試Agent](https://github.com/furukawa1020/KITdekiruhub/tree/gh-pages) のドット絵。ヒレ、目、口、背びれなどを分け、正面の絵とボクセルモデルを追加しました。

### 技術資料

- [MDN · SVGとSMILによるアニメーション](https://developer.mozilla.org/ja/docs/Web/SVG/Guides/SVG_animation_with_SMIL)
- [MDN · 画像として読み込むSVGの制約](https://developer.mozilla.org/en-US/docs/Web/SVG/Guides/SVG_as_an_image)
- [Khronos · glTF 2.0](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html)
- [Khronos · KHR_materials_unlit](https://github.com/KhronosGroup/glTF/tree/main/extensions/2.0/Khronos/KHR_materials_unlit)
- [Jekyll SEO Tag · OGPの設定](https://github.com/jekyll/jekyll-seo-tag/blob/master/docs/advanced-usage.md)
