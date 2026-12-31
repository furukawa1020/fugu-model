#!/usr/bin/env bash
set -euo pipefail
port=${FUGU_TEST_PORT:-$((20000+RANDOM))}
base="http://127.0.0.1:$port"
api="$base/api/v1"
tmp=$(mktemp -d .build/http.XXXXXX)
.build/server "$port" > "$tmp/log" 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true; rm -rf "$tmp"' EXIT
request(){ curl --noproxy '*' -fsS --max-time 6 "$@"; }
request --retry 3 --retry-delay 1 --retry-connrefused "$api/index.json" > "$tmp/index"
kill -0 "$pid"
jq -e '.version==1 and (.actions|length)==8' "$tmp/index" >/dev/null
request "$api/openapi.json" | cmp - public/api/v1/openapi.json
jq -e '. as $root | [.. | objects | .["$ref"]? // empty | ltrimstr("#/") | split("/") | . as $path | $root | getpath($path) != null] | all' public/api/v1/openapi.json >/dev/null

# Each JSON response must point to a real asset, including all mirrored variants.
count=0
while read -r name; do
    request "$api/$name.json" > "$tmp/meta"
    jq -e --arg name "$name" '.mode==$name and .contentType=="image/svg+xml"' "$tmp/meta" >/dev/null
    while read -r url; do
        [[ $url == "$api/"* ]]
        request -H 'Origin: https://example.com' -D "$tmp/head" "$url" > "$tmp/asset"
        grep -qi '^access-control-allow-origin: \*' "$tmp/head"
        grep -qi '^content-type: image/svg+xml' "$tmp/head"
        cmp "$tmp/asset" "public${url#"$base"}"
        count=$((count+1))
    done < <(jq -r '.url, (.variants[] | .left,.right)' "$tmp/meta")
done < <(jq -r '.actions | keys[]' "$tmp/index")
[[ $count == 52 ]]
request "$api/3d.json" > "$tmp/model"
while read -r url; do
    request "$url" | cmp - "public${url#"$base"}"
done < <(jq -r '.url, .previews[]' "$tmp/model")
request "$api/render.svg?mode=swim&speed=2&direction=right" | cmp - public/api/v1/swim/fast/right.svg
request -G "$api/render.json?direction=right&speed=1.25" --data-urlencode 'text=おかえり<&>' > "$tmp/data"
jq -e '.mode=="balloon" and .speed==1.25 and .direction=="right" and (.svg|contains("おかえり&lt;&amp;&gt;")) and (.svg|contains("x=\"25\""))' "$tmp/data" >/dev/null
jq -rj .svg "$tmp/data" > "$tmp/caption.svg"
.build/xml "$tmp/caption.svg"
for input in 'speed=0' 'speed=5.1' 'speed=nan' 'mode=missing' 'mode=puff&text=a' 'text=1234567890123' 'text=%0D' 'text=%FF' 'direction=wrong' 'speed=1&speed=1' 'extra=3'; do
    code=$(curl --noproxy '*' -sS -o "$tmp/error" -w '%{http_code}' "$api/render.svg?$input")
    [[ "$code" == 400 ]] || { echo "unexpected $code for $input"; exit 1; }
    jq -e '.error|length>0' "$tmp/error" >/dev/null
done
[[ $(curl --noproxy '*' -sS -o /dev/null -w '%{http_code}' "$api/swim/turbo/left.svg") == 404 ]]
echo "OK: $count SVG URLs, model, previews, CORS, OpenAPI references, custom renders and invalid requests"
