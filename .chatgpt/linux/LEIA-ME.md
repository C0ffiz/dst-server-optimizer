# Vigília DST 0.1 no Linux

Otimizador experimental para o servidor dedicado de Don't Starve Together. A biblioteca intercepta chamadas da glibc apenas quando o nome do executável em /proc/self/exe é `dontstarve_dedicated_server_nullrenderer_x64`. Não há alterações no ELF. Cada shard inicia seu próprio processo.

## Configuração do Vigília

O arquivo padrão se chama `vigilia.ini`. Se um serviço externo definia o caminho de configuração, atualize-o para `VIGILIA_INI`. A compilação produz `libvigilia.so`. Atualize qualquer apontamento manual ou use o lançador. Os nomes anteriores deixaram de ser aceitos.

## Primeiro teste

Mantenha o projeto em uma pasta sem espaços ou dois-pontos. Compile a partir da raiz do repositório conforme o exemplo. Mantenha o INI, a biblioteca e o lançador juntos. No exemplo, o servidor já está instalado e a pasta bin64 fica em /srv/dst/bin64. Troque esse caminho e o nome do cluster pelos reais. Use primeiro uma instância de teste, sem outra cópia do mesmo mundo rodando.

```bash
cd .chatgpt/linux
make
export DST_BIN64=/srv/dst/bin64
./verificar-servidor
./iniciar-dst -cluster MeuCluster -shard Master
```

Para usar as cavernas, inicie outro processo com `-shard Caves`. Também é possível colocar a biblioteca compilada, o lançador e o INI diretamente em bin64 e dispensar DST_BIN64. Os caminhos relativos dos argumentos serão resolvidos a partir de bin64.

Para pedir a taxa de rede do INI, use `./iniciar-dst --rede-do-ini -cluster MeuCluster -shard Master`. A opção precisa vir primeiro. O lançador acrescenta `-tick 30` ou `-tick 15` se não houver um `-tick` explícito. O valor 0 mantém a seleção do jogo. A opção pode prevalecer sobre a configuração do cluster. Ela não muda a frequência da simulação.

Para reverter, encerre a instância normalmente e inicie o servidor pelo comando que você usava antes. O lançador aplica LD_PRELOAD apenas à execução iniciada por ele. Não configure LD_PRELOAD no ambiente global.

## Compatibilidade

O comando `./verificar-servidor` lê os cabeçalhos do executável com readelf, mostra as importações e compara a glibc local com a exigida pela biblioteca. A ausência de fchdir é normal na versão 770015.

O projeto inclui o código-fonte para GNU/Linux x86-64. Compile a biblioteca localmente com GNU Make, GCC e os cabeçalhos da glibc. O binário usado nos testes exigia glibc 2.34. Ao trocar de distribuição, use `make -B` na pasta do port para recompilar. O código usa as interfaces reais do servidor Linux e não usa endereços da DLL. A glibc pode mudar a implementação de stat entre versões. Uma atualização do jogo pode trocar os símbolos importados e tornar o cache inativo.

A biblioteca verifica o nome do executável, sem exigir um hash específico. O arquivo `vigilia.ini` deste diretório contém somente as opções desta versão. O original do Windows também pode ser usado com `VIGILIA_INI=/caminho/arquivo.ini`. Chaves sem implementação são ignoradas.

### Compatibilidade opcional com o StarveJIT

Com `DST_BIN64` definido, execute `./verificar-servidor --starvejit` para consultar [starvejit-linux.tsv](starvejit-linux.tsv). O teste lê Build ID e SHA-256. Retorno 2 significa que não foi possível confirmar um perfil. Essa opção não carrega a VM externa. Consulte a [comparação e o plano de consolidação](../docs/STARVEJIT.md) para as versões, fontes e critérios de teste.

## O que está implementado

| Recurso | Comportamento |
| --- | --- |
| `enable_timer_boost` | Pede ao Linux uma tolerância de 1 µs para o agrupamento de temporizadores da thread inicial se a tolerância anterior for maior. Novas threads podem herdá-la. Não força prioridade de tempo real. Pode elevar a frequência de despertares e o consumo de CPU. |
| `enable_fs_neg_cache` | Mantém até 128 resultados ENOENT por thread para consultas glibc `__xstat` e `__lxstat`. A chave distingue caminho, operação e versão da ABI. Mudanças de diretório por chdir ou fchdir invalidam os resultados. |
| `linux_cache_ttl_ms` | Prazo de 100 ms por padrão. Um arquivo criado após uma consulta negativa pode permanecer invisível a essas consultas durante esse prazo. Defina 0 ao editar mods em tempo real. O máximo aceito é 1000 ms. |
| `enable_profiler` | Informa contadores agregados de consultas e esperas concluídas por nanosleep. Não coleta nomes de arquivos, conteúdos ou credenciais. |
| `linux_report_seconds` | Intervalo mínimo entre relatórios acumulados, emitidos em consultas elegíveis ou após esperas. Zero mantém apenas início e saída normal. |
| `net_tick_rate_30hz` | A opção do lançador solicita a taxa pelo argumento nativo do servidor. |

O cache restringe-se a caminhos relativos de recursos como mods/, scripts/, images/ e ../data/. Filtra extensões e guarda apenas erros de arquivo ausente. Chamadas de abertura e escrita, arquivos .ini e caminhos absolutos ficam fora do cache. O cache não observa mudanças externas em tempo real. A função `resource` contém a lista completa.

## Como medir

Execute os comandos de compilação e teste na pasta `.chatgpt/linux`. O comando `make` gera `libvigilia.so`. A verificação do ELF e o teste de perfil sintético exigem `readelf`. A matriz local é testada com uma cópia do verificador e um perfil temporário, sem executar o StarveJIT. O lançamento usa Bash. O teste escreve somente sob `testes/build/`.

Use `make test` para compilar uma sonda isolada em testes/build. A sonda usa o nome do servidor para exercitar as mesmas verificações. Ela não lê mundos. O teste artificial repete a consulta a um único recurso que falta. Ele mede o melhor caso de reutilização, sem demonstrar ganho em uma partida.

O stderr mostra linhas com o prefixo `[vigilia]`. Compare períodos equivalentes com o mesmo mundo e os mesmos mods, primeiro sem o port e depois com ele. `consultas` conta verificações elegíveis. `evitadas` conta hits do cache. `ausencias` conta respostas ENOENT obtidas pela libc e guardadas. `esperas` conta chamadas nanosleep concluídas. `pedido_us` e `real_us` são somas de todas as threads. `atraso_max_us` é o maior excesso de uma espera. Esses tempos não medem o custo de um tick. Se houver poucas consultas evitadas, teste com o cache desligado.

## Limites

A versão 0.1 não substitui a VM Lua nem implementa os módulos de GC, compressão, A*, replicação, salvamento, HTTP ou classificação de RPCs. O ELF examinado referencia Lua 5.1, mas não importa nem exporta lua_* ou luaL_* na tabela dinâmica. Também define compress2 no próprio executável. Uma troca simples de liblua ou libz não reproduz a integração da DLL.

O repositório não contém binários, dados nem scripts da Klei ou da Steam.

## Origem e validação

O teste usou a distribuição pública do servidor dedicado da Steam, AppID 343050, depot Linux 343052 e manifesto 2984873818975679105. O version.txt da distribuição e o log de inicialização indicam 770015. O download seletivo foi feito com a versão portátil do DepotDownloader, sem instalar pacotes no sistema.

| Item | Resultado |
| --- | --- |
| Arquitetura | ELF x86-64 PIE, glibc |
| Build ID do ELF | `6896e82d8d9d4a1875adc8c4c6038ffd4363c002` |
| SHA-256 do ELF | `4031199a5a29d2e8cfaa6ccae6a259f0606617c3c49444c34053d7d2c5d97c92` |
| Importações usadas | `__xstat`, `__lxstat`, `chdir` e `nanosleep` |
| Teste de rede | O log do executável registrou `U=15(2)` e depois `U=30(1)` com `--rede-do-ini` |
| Tolerância dos temporizadores | A leitura por prctl passou de 50 000 ns para 1 000 ns nesta máquina |
| Sonda sintética | 199.999 consultas evitadas em 200.000 tentativas consecutivas de consultar o mesmo arquivo ausente |

O teste de rede confirma o valor solicitado reportado pelo servidor, sem medir pacotes entregues ou a cadência da simulação. A sonda também verifica expiração, criação de arquivos, links simbólicos, exclusão de caminhos de save, mudança do diretório de trabalho, quatro threads e preservação de argumentos explícitos.

### Teste no servidor oficial

Foram usados o executável oficial e parte dos arquivos de dados, com um diretório local de teste isolado. A biblioteca carregou, o jogo carregou Lua e o cache evitou 2 de 3.036 consultas elegíveis na última inicialização parcial. Não foi possível medir o efeito durante uma partida.

Com e sem a biblioteca, a execução terminou com o mesmo erro de recurso ausente, `anim/ghost_wathgrithr_build.zip`, no registro de prefabs. O teste não incluiu o conjunto completo de animações do servidor. Numa tentativa anterior, também com dados incompletos, houve um encerramento por SIGSEGV após um erro de XML ausente. Esse sinal não reapareceu depois de incluir os XMLs. Não foi determinada a causa do sinal.

Use uma instalação completa da mesma versão para o teste de mundo. Compare o tempo de tick e o uso de CPU com as mesmas condições de carga antes de decidir manter as opções ativas. O teste realizado não permite afirmar que o port melhore o desempenho do servidor.
