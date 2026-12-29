# DST Server Optimizer

Port experimental para o servidor dedicado de **Don't Starve Together em Linux x86-64**. Este repositório reúne o protótipo 0.1, a análise da biblioteca de Windows fornecida como referência e o plano de implementação por módulo.

**O que já funciona** — o lançador carrega uma biblioteca local, permite pedir 15 ou 30 Hz de rede e mantém os argumentos explícitos do servidor. A biblioteca ajusta a tolerância dos temporizadores, guarda por pouco tempo consultas a recursos ausentes e mede esperas e consultas.

**O que falta validar** — o servidor Linux 770015 carregou a biblioteca e o Lua. A instalação parcial parou no registro de prefabs por falta de uma animação, tanto com o port quanto sem ele. Não há medição de desempenho com um mundo ativo. A VM Lua original do servidor permanece em uso.

## Compatibilidade do INI

O [INI original](.chatgpt/windows/originais/dst_hypercore.ini) contém **30 propriedades**. Há 28 valores numéricos e dois textos, `hardware_tier = balanced` e `replica_construct_budget = auto`. É possível [usar o arquivo inteiro sem convertê-lo](.chatgpt/docs/PLANO-DO-PORT.md). A biblioteca 0.1 usa `enable_timer_boost`, `enable_fs_neg_cache` e `enable_profiler`. O lançador usa `net_tick_rate_30hz` quando solicitado. As outras 26 chaves ainda não têm efeito no Linux.

## Por onde começar

| Objetivo | Arquivo |
| --- | --- |
| Compilar, configurar e reverter | [Guia do port Linux](.chatgpt/linux/LEIA-ME.md) |
| Ver o que cada opção faz e como testar o port | [Plano para as 30 chaves e os módulos internos](.chatgpt/docs/PLANO-DO-PORT.md) |
| Entender a DLL, a escolha da VM e os limites da análise | [Referência de Windows](.chatgpt/docs/WINDOWS.md) |
| Retomar o trabalho no ChatGPT, Claude ou em outra sessão | [Estado do projeto e próxima experiência](.chatgpt/docs/CONTINUIDADE.md) |
| Ler a implementação atual | [Código C](.chatgpt/linux/src/hypercore.c) · [Lançador](.chatgpt/linux/iniciar-dst) · [Testes](.chatgpt/linux/testes) |
| Consultar a análise estática | [Pseudocódigo C](.chatgpt/windows/analise/fluxos.c) · [Guia do Assembly e leitor offline](.chatgpt/windows/analise/LEIA-ME.md) |
| Conferir a versão de referência | [Arquivos originais e SHA-256](.chatgpt/windows/originais) |

## Primeiro teste no Linux

Em um checkout local, use uma pasta sem espaços ou dois-pontos. O build usa GNU Make, um compilador C e os cabeçalhos da glibc. A sonda de teste funciona sem uma instalação do jogo.

```bash
cd .chatgpt/linux
make test
```

Para iniciar uma instância isolada, ajuste o caminho e o nome de um **cluster de teste** já instalado. Não execute dois processos para o mesmo shard do mesmo mundo.

```bash
export DST_BIN64=/srv/dst/bin64
./verificar-servidor
./iniciar-dst -cluster MeuClusterDeTeste -shard Master
```

Para pedir a taxa de rede do [INI de Linux](.chatgpt/linux/dst_hypercore.ini), passe `--rede-do-ini` como primeiro argumento. O lançador respeita um `-tick` explícito. A taxa de simulação não muda. Para reverter, encerre a instância e use o comando habitual do servidor.

## Referência e resultados

O diretório [windows/originais](.chatgpt/windows/originais) contém a DLL e o INI fornecidos para análise. **Não é necessário carregar a DLL para estudar o projeto ou compilar o port.** A DLL altera o processo de Windows em memória. O pseudocódigo é uma reconstrução parcial para leitura. O Assembly cobre a seção de código.

No teste artificial de um único recurso ausente, o cache evitou 199.999 das 200.000 consultas. Na inicialização parcial do jogo, evitou 2 de 3.036. Os cenários têm padrões de acesso diferentes. A [próxima etapa](.chatgpt/docs/CONTINUIDADE.md) é comparar o mesmo mundo em uma instalação completa, com e sem cada opção.

Os arquivos do servidor da Steam, dados de usuários, mundos e logs de execução não fazem parte do projeto. Os artefatos de referência preservam seus direitos originais. Não há declaração de licença nova para esses materiais.
