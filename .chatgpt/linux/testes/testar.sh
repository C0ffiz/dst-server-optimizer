#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export DST_BIN64="$PWD/testes/build"
probe="$DST_BIN64/dontstarve_dedicated_server_nullrenderer_x64"
base=$(mktemp -d "$DST_BIN64/caso-XXXXXX")
mkdir "$base/on" "$base/off"
printf 'enable_fs_neg_cache=1\nenable_timer_boost=1\nenable_profiler=1\nlinux_cache_ttl_ms=100\nlinux_report_seconds=0\nnet_tick_rate_30hz=30\n' > "$base/on.ini"
printf 'enable_fs_neg_cache=0\nenable_timer_boost=0\nenable_profiler=0\n' > "$base/off.ini"
export DSTHC_INI="$base/on.ini"
./iniciar-dst on "$base/on" 2>"$base/test.log" || { cat "$base/test.log"; exit 1; }
grep -Eq 'evitadas=[1-9][0-9]+ .*esperas=1 ' "$base/test.log"
cat "$base/test.log"
args() { ./iniciar-dst "$@" 2>/dev/null; }
[[ $(args args -shard 'Caves 1') == '<-shard><Caves 1>' ]]
[[ $(args --rede-do-ini args -shard Master) == '<-shard><Master><-tick><30>' ]]
[[ $(args --rede-do-ini args -tick 15) == '<-tick><15>' ]]
export DSTHC_INI="$base/off.ini"
./iniciar-dst off "$base/off"
[[ $(args --rede-do-ini args) == '' ]]
echo 'Testes funcionais concluídos.'
cd "$base/on"
printf 'Sem port   '
"$probe" bench
printf 'Com port   '
DSTHC_INI="$base/on.ini" LD_PRELOAD="$DST_BIN64/../../libdst_hypercore.so" "$probe" bench 2>"$base/bench.log"
grep 'evitadas=' "$base/bench.log"
