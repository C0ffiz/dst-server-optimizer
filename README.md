# Vigília DST

An experimental optimizer for the **Don't Starve Together dedicated server on GNU/Linux x86-64**. Vigília adjusts the tolerance of the timers, avoids repeated lookups of missing resources and records local metrics. The launcher can also ask for a network rate of 15 or 30 Hz.

**Status of version 0.1**: the library was loaded on server 770015. The startup tests with and without the port stopped at the same resource, missing from a partial installation. A complete world still has to be validated and performance measured with players.

For the mod the author uses on the server today, see [dst-server-turbo](https://github.com/C0ffiz/dst-server-turbo).

## Vigília and StarveJIT

[StarveJIT](https://github.com/f1sherb0y/StarveJIT) already supports Linux x86-64 servers and optimizes the Lua VM and the game's engine. Vigília works independently. The proposed integration leaves the engine to StarveJIT and focuses Vigília on timing, files, configuration, network and diagnostics.

**The integration is not active yet.** The StarveJIT 1.2.13 matrix that was consulted does not include server 770015, which we use in the tests. Read the [comparison by feature and the integration plan](.chatgpt/docs/STARVEJIT.md) before testing another version.

## First test

Use a folder without spaces or colons. With GNU Make, GCC, the glibc headers and `readelf` available, compile the library and run the probe. The probe works without the game.

```bash
cd .chatgpt/linux
make test
```

To use a complete installation of the server, adjust the path and choose a test cluster. Do not run two processes for the same shard of the same world.

```bash
export DST_BIN64=/srv/dst/bin64
./verificar-servidor
./iniciar-dst -cluster MyTestCluster -shard Master
```

The generated library is `libvigilia.so`. The default configuration is in [vigilia.ini](.chatgpt/linux/vigilia.ini). Use `VIGILIA_INI` to choose another file. To ask for the configured network rate, pass `--rede-do-ini` as the first argument. An explicit `-tick` takes precedence. This does not change the simulation frequency.

The optional check `./verificar-servidor --starvejit` verifies whether the ELF matches a published profile. It neither installs nor activates StarveJIT. To go back from Vigília, stop the instance and use the server's usual command.

## Documentation

The documents below are in Portuguese.

| Goal | Path |
| --- | --- |
| Install, configure, measure and undo | [Linux guide](.chatgpt/linux/LEIA-ME.md) |
| Compare the projects and choose who is responsible for each feature | [Vigília and StarveJIT](.chatgpt/docs/STARVEJIT.md) |
| See the state of the 30 options and the validation criteria | [Port plan](.chatgpt/docs/PLANO-DO-PORT.md) |
| Read the implementation | [C code](.chatgpt/linux/src/vigilia.c) · [Launcher](.chatgpt/linux/iniciar-dst) · [Tests](.chatgpt/linux/testes) |
| Understand the Windows reference | [Technical analysis](.chatgpt/docs/WINDOWS.md) · [Pseudocode](.chatgpt/windows/analise/fluxos.c) · [Offline reader's guide](.chatgpt/windows/analise/LEIA-ME.md) |
| Pick the work up in another session | [Project status and next tests](.chatgpt/docs/CONTINUIDADE.md) |

## Configuration and results

The [reference INI](.chatgpt/windows/referencia/servidor.ini) preserves the sample's 30 keys and values. Library 0.1 uses `enable_timer_boost`, `enable_fs_neg_cache` and `enable_profiler`. The launcher uses `net_tick_rate_30hz` when asked to. The other 26 keys have no effect on Linux yet.

In the synthetic test with a single missing file, the cache avoided 199,999 of 200,000 lookups. In the server's partial startup, it avoided 2 of 3,036. The scenarios have different access patterns. There is no evidence yet of a gain in a match.

The project does not distribute Steam's server, worlds, execution logs, the sample's DLL or StarveJIT's external package. The analysis materials preserve the rights of their respective authors.
