# FUGU API v1

フグを表示するには画像URLを指定します。アプリ側で動きを切り替えるには、イベントに合わせて別の画像URLを選びます。各リクエストは独立していて、サーバーはフグの状態を保存しません。

## まず1回呼ぶ

```sh
base=https://furukawa1020.github.io/fugu-model/api/v1
curl -fsSL "$base/swim/fast/right.svg" -o swim.svg
```

このURLを画像欄に直接貼ることもできます。画像の枠内で右向きから泳ぎ始め、端でこちらを向いて折り返します。速さは通常の2倍です。

```md
![泳ぐフグ](https://furukawa1020.github.io/fugu-model/api/v1/swim/fast/right.svg)
```

## 公開エンドポイント

認証不要のGETです。公開先はGitHub Pagesで、パスに対応するSVGかJSONを返します。クエリ文字列による変更は反映されません。存在しないパスはHTTP 404となり、エラー本文はGitHub Pagesの形式です。

| パス | 応答 |
| --- | --- |
| [index.json](https://furukawa1020.github.io/fugu-model/api/v1/index.json) | 動きの一覧、標準画像、メタデータのURL |
| [swim.json](https://furukawa1020.github.io/fugu-model/api/v1/swim.json) | 指定した動きの速度別・方向別のURL |
| [swim.svg](https://furukawa1020.github.io/fugu-model/api/v1/swim.svg) | 標準速度、左向きのSVG |
| [swim/fast/right.svg](https://furukawa1020.github.io/fugu-model/api/v1/swim/fast/right.svg) | 動き・速度・初期方向を指定したSVG |
| [3d.json](https://furukawa1020.github.io/fugu-model/api/v1/3d.json) | GLBのURL、5種類のクリップ名、アニメーションWebPのURL |
| [openapi.json](https://furukawa1020.github.io/fugu-model/api/v1/openapi.json) | OpenAPI 3.0.3 仕様書。動的生成の2操作にはローカルサーバーを指定 |

`swim` を次の値に置き換えられます。

| モード | 動き |
| --- | --- |
| [pet](https://furukawa1020.github.io/fugu-model/api/v1/pet.svg) | その場で浮遊、まばたき、時々ふくらむ |
| [swim](https://furukawa1020.github.io/fugu-model/api/v1/swim.svg) | 横長の枠を往復する |
| [puff](https://furukawa1020.github.io/fugu-model/api/v1/puff.svg) | ふくらんで、しぼんで、弾む |
| [blink](https://furukawa1020.github.io/fugu-model/api/v1/blink.svg) | その場でまばたき。膨張なし |
| [dash](https://furukawa1020.github.io/fugu-model/api/v1/dash.svg) | 尾を速く振り、短く加速して折り返す |
| [sleep](https://furukawa1020.github.io/fugu-model/api/v1/sleep.svg) | 目を閉じてゆっくり漂う |
| [balloon](https://furukawa1020.github.io/fugu-model/api/v1/balloon.svg) | 空の吹き出しとフグ |
| [still](https://furukawa1020.github.io/fugu-model/api/v1/still.svg) | 完全な静止画 |

速度は `slow` が0.5倍、`normal` が1倍、`fast` が2倍。静止画は `normal` のみです。方向は `left` または `right` です。往復する動きでは最初の進行方向を表します。

### JSONから画像を選ぶ

```sh
base=https://furukawa1020.github.io/fugu-model/api/v1
url=$(curl -fsSL "$base/swim.json" | jq -er '.variants.fast.right')
curl -fsSL "$url" -o swim.svg
```

`swim.json` の一部を抜き出すと次の形です。

```json
{
  "mode": "swim",
  "url": "https://furukawa1020.github.io/fugu-model/api/v1/swim.svg",
  "variants": {
    "fast": {
      "speed": 2,
      "left": "https://furukawa1020.github.io/fugu-model/api/v1/swim/fast/left.svg",
      "right": "https://furukawa1020.github.io/fugu-model/api/v1/swim/fast/right.svg"
    }
  }
}
```

## セリフと小数の速度を指定する

以下は手元で動かすC++17のHTTPサーバー用です。GitHub Pagesでは `render.svg` と `render.json` は提供していません。サーバーはIPv4ループバックだけで待ち受けます。起動中は他のサイトからもブラウザ経由で読み取れるため、公開してよい短い言葉だけを使ってください。セリフはリクエストURLに入ります。

```sh
git clone https://github.com/furukawa1020/fugu-model.git
cd fugu-model
make serve
```

C++17コンパイラ、Make、curl、sha256sumまたはshasumが必要です。初回ビルド時に [cpp-httplib v0.73.0](https://github.com/yhirose/cpp-httplib/releases/tag/v0.73.0) のヘッダーをダウンロードし、チェックサムを確認します。ポートを変える場合は `make serve PORT=9000` を使います。停止は Ctrl+C です。

別のターミナルで呼び出します。

```sh
local_api=http://127.0.0.1:8787/api/v1
curl -fsSG "$local_api/render.svg" \
  --data-urlencode 'mode=balloon' \
  --data-urlencode 'text=おかえり' \
  --data-urlencode 'speed=1.25' \
  --data-urlencode 'direction=right' -o hello.svg

curl -fsS "$local_api/render.json?mode=swim&speed=0.8" | jq -rj .svg > slow.svg
```

| クエリ | 値 |
| --- | --- |
| `mode` | 公開版と同じ8種類。省略時は `pet`、`text` があれば `balloon` |
| `speed` | 0.1〜5の数値。初期値1。静止画は変化しません |
| `direction` | `left` または `right`。初期値は `left`。文字は左右反転しません |
| `text` | `balloon` 用のUTF-8文字列。1行12コードポイント以内。省略時は空 |

`GET /api/v1/render.svg` は画像、`GET /api/v1/render.json` は `mode`、`speed`、`direction`、`contentType`、`svg` を含むJSONを返します。入力が不正な場合はHTTP 400と `error` を含むJSONを返します。同じ名前のパラメーターを2回送ることはできません。

### テスト

`make check-api` はローカルサーバーを一時起動し、プリセットと応答の一致、モデル、CORS、動的生成、エラー応答を検査します。Bash、jq、Expat開発用ファイルも必要です。既存のデモと `/v1/` の配布先は変更していません。
