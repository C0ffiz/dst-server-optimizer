#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export DST_BIN64="$PWD/testes/build"
probe="$DST_BIN64/dontstarve_dedicated_server_nullrenderer_x64"
base=$(mktemp -d "$DST_BIN64/caso-XXXXXX")
mkdir "$base/on" "$base/off"
printf 'enable_fs_neg_cache=1\nenable_timer_boost=1\nenable_profiler=1\nlinux_cache_ttl_ms=100\nlinux_report_seconds=0\nnet_tick_rate_30hz=30\n' > "$base/on.ini"
printf 'enable_fs_neg_cache=0\nenable_timer_boost=0\nenable_profiler=0\n' > "$base/off.ini"
export VIGILIA_INI="$base/on.ini"
./iniciar-dst on "$base/on" 2>"$base/test.log" || { cat "$base/test.log"; exit 1; }
grep -Eq 'evitadas=[1-9][0-9]+ .*esperas=1 ' "$base/test.log"
cat "$base/test.log"
args() { ./iniciar-dst "$@" 2>/dev/null; }
[[ $(args args -shard 'Caves 1') == '<-shard><Caves 1>' ]]
[[ $(args --rede-do-ini args -shard Master) == '<-shard><Master><-tick><30>' ]]
[[ $(args --rede-do-ini args -tick 15) == '<-tick><15>' ]]
export VIGILIA_INI="$base/off.ini"
./iniciar-dst off "$base/off"
[[ $(args --rede-do-ini args) == '' ]]
echo 'Testes funcionais concluídos.'
cd "$base/on"
printf 'Sem port   '
"$probe" bench
printf 'Com port   '
VIGILIA_INI="$base/on.ini" LD_PRELOAD="$DST_BIN64/../../libvigilia.so" "$probe" bench 2>"$base/bench.log"
grep 'evitadas=' "$base/bench.log"

# O ELF da própria sonda simula um perfil. Não há carga de bibliotecas externas.
check="$base/verificacao"
mkdir "$check"
cp "$DST_BIN64/../../verificar-servidor" "$check/"
"$check/verificar-servidor" >/dev/null
id=$(readelf -nW "$probe" | awk '/Build ID:/{print $NF;exit}')
sha=$(sha256sum < "$probe")
[[ -n "$id" ]]
printf 'starvejit\tdst\tgnu_build_id\tsha256\nteste\tsonda\t%s\t%s\n' "$id" "${sha%% *}" > "$check/starvejit-linux.tsv"
"$check/verificar-servidor" --starvejit > "$check/saida.log"
grep -q 'Perfil publicado encontrado' "$check/saida.log"
printf 'starvejit\tdst\tgnu_build_id\tsha256\nteste\tsonda\t%s\t%s\n' "$id" 'divergente' > "$check/starvejit-linux.tsv"
status=0
"$check/verificar-servidor" --starvejit >/dev/null 2>&1 || status=$?
[[ $status == 2 ]]
echo 'Matriz local verificada com perfil sintético e SHA-256 divergente.'
