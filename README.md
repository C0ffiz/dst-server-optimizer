# Vigília DST

Otimizador experimental para o servidor dedicado de **Don't Starve Together em GNU/Linux x86-64**. O Vigília ajusta a tolerância dos temporizadores, evita consultas repetidas a recursos ausentes e registra métricas locais. O lançador também pode solicitar uma taxa de rede de 15 ou 30 Hz.

**Estado da versão 0.1** — a biblioteca foi carregada no servidor 770015. Os testes de inicialização com e sem o port pararam no mesmo recurso ausente de uma instalação parcial. Falta validar um mundo completo e medir desempenho com jogadores.

## Vigília e StarveJIT

O [StarveJIT](https://github.com/f1sherb0y/StarveJIT) já suporta servidores Linux x86-64 e otimiza a VM Lua e o motor do jogo. O Vigília funciona de forma independente. A proposta de integração deixa o StarveJIT responsável pelo motor e concentra o Vigília em temporização, arquivos, configuração, rede e diagnóstico.

**A integração ainda não está ativa.** A matriz consultada do StarveJIT 1.2.13 não inclui o servidor 770015 que usamos nos testes. Leia a [comparação por recurso e o plano de integração](.chatgpt/docs/STARVEJIT.md) antes de testar outra versão.

## Primeiro teste

Use uma pasta sem espaços ou dois-pontos. Com GNU Make, GCC, cabeçalhos da glibc e `readelf` disponíveis, compile a biblioteca e execute a sonda. A sonda funciona sem o jogo.

```bash
cd .chatgpt/linux
make test
```

Para usar uma instalação completa do servidor, ajuste o caminho e escolha um cluster de teste. Não execute dois processos para o mesmo shard do mesmo mundo.

```bash
export DST_BIN64=/srv/dst/bin64
./verificar-servidor
./iniciar-dst -cluster MeuClusterDeTeste -shard Master
```

A biblioteca gerada é `libvigilia.so`. A configuração padrão fica em [vigilia.ini](.chatgpt/linux/vigilia.ini). Use `VIGILIA_INI` para escolher outro arquivo. Para solicitar a taxa de rede configurada, passe `--rede-do-ini` como primeiro argumento. Um `-tick` explícito tem precedência. Isso não altera a frequência de simulação.

A consulta opcional `./verificar-servidor --starvejit` verifica se o ELF corresponde a um perfil publicado. Ela não instala nem ativa o StarveJIT. Para reverter o Vigília, encerre a instância e use o comando habitual do servidor.

## Documentação

| Objetivo | Caminho |
| --- | --- |
| Instalar, configurar, medir e reverter | [Guia Linux](.chatgpt/linux/LEIA-ME.md) |
| Comparar os projetos e escolher o responsável por cada recurso | [Vigília e StarveJIT](.chatgpt/docs/STARVEJIT.md) |
| Ver o estado das 30 opções e os critérios de validação | [Plano do port](.chatgpt/docs/PLANO-DO-PORT.md) |
| Ler a implementação | [Código C](.chatgpt/linux/src/vigilia.c) · [Lançador](.chatgpt/linux/iniciar-dst) · [Testes](.chatgpt/linux/testes) |
| Entender a referência de Windows | [Análise técnica](.chatgpt/docs/WINDOWS.md) · [Pseudocódigo](.chatgpt/windows/analise/fluxos.c) · [Guia do leitor offline](.chatgpt/windows/analise/LEIA-ME.md) |
| Retomar o trabalho em outra sessão | [Estado do projeto e próximos testes](.chatgpt/docs/CONTINUIDADE.md) |

## Configuração e resultados

O [INI de referência](.chatgpt/windows/referencia/servidor.ini) preserva as 30 chaves e os valores da amostra. A biblioteca 0.1 usa `enable_timer_boost`, `enable_fs_neg_cache` e `enable_profiler`. O lançador usa `net_tick_rate_30hz` quando solicitado. As outras 26 chaves ainda não têm efeito no Linux.

No teste sintético de um único arquivo ausente, o cache evitou 199.999 de 200.000 consultas. Na inicialização parcial do servidor, evitou 2 de 3.036. Os cenários têm padrões de acesso diferentes. Ainda não há evidência de ganho em partida.

O projeto não distribui o servidor da Steam, mundos, logs de execução, a DLL da amostra ou o pacote externo do StarveJIT. Os materiais de análise preservam os direitos de seus respectivos autores.
