# Vigília DST · Plano de port por recurso

[Início](../../README.md) · [Análise da DLL](WINDOWS.md) · [Integração com StarveJIT](STARVEJIT.md) · [Guia de Linux](../linux/LEIA-ME.md) · [Como retomar](CONTINUIDADE.md)

A meta é manter os nomes e valores das **30 chaves** do [INI de referência](../windows/referencia/servidor.ini). Existem 28 valores numéricos e dois textos. A versão 0.1 do Vigília usa três chaves na biblioteca e uma no lançador. As outras 26 ficam preservadas no arquivo, sem efeito no Linux. Manter a sintaxe é viável. A equivalência funcional de módulos internos depende de interfaces que ainda não foram confirmadas no servidor.

## Usar o INI completo sem duplicá-lo

A partir da raiz do checkout, depois de compilar o port e definir `DST_BIN64` como no [guia de Linux](../linux/LEIA-ME.md), execute em um cluster de teste:

```bash
export VIGILIA_INI="$PWD/.chatgpt/windows/referencia/servidor.ini"
./.chatgpt/linux/iniciar-dst --rede-do-ini -cluster MeuClusterDeTeste -shard Master
```

A leitura não regrava o arquivo. Para editar valores, use uma cópia local fora de `windows/referencia`. Para voltar ao INI reduzido do port, execute `unset VIGILIA_INI`. As chaves adicionais `linux_cache_ttl_ms` e `linux_report_seconds` assumem 100 ms e 30 s quando ausentes. Elas não entram na contagem das 30.

**Como ler as tabelas.** “Parcial” designa uma implementação Linux de parte do comportamento. “Via lançador” requer a opção explícita acima. “Pendente” indica que a chave ainda não tem efeito. Os números entre parênteses são os módulos citados no INI original, quando aplicável. Os [endereços de cada chave](../windows/analise/configuracao.tsv) permitem voltar ao Assembly.

## Fase 1 — configuração, medição e recursos do sistema

| Chave e valor enviados | Comportamento de referência | Linux 0.1 | Próxima mudança e critério de aceite |
| --- | --- | --- | --- |
| `hardware_tier = balanced` | Perfis low, balanced e unleashed com escolhas de memória, GC, cache, réplicas e política de CPU. | Pendente | Representar os três perfis e os valores 0, 1 e 2. Exibir os valores efetivos. Testar a precedência de ajustes explícitos e limites de contêiner. |
| `enable_profiler = 1` | Mede duração de ticks e subsistemas, com contagens, máximos e percentis (0). | Parcial | Hoje mede consultas e esperas. Identificar um limite de tick verificável e comparar a sequência com o contador do jogo antes de calcular p95 e p99. |
| `log_interval_ticks = 300` | Resumo periódico por número de ticks. Zero suspende o resumo. | Pendente | Usar um contador de ticks reais. Confirmar publicações nos ticks 300 e 600 e ausência com zero. Não converter mecanicamente em segundos. |
| `enable_timer_boost = 1` | Pede resolução de temporizador de 1 ms e aplica políticas de perfil. | Parcial | O Linux pede timer slack de 1 µs quando o valor atual é maior. Comparar atraso p95, consumo de CPU e valor efetivo por thread com a opção ligada e desligada. |
| `enable_fs_neg_cache = 1` | Reutiliza respostas de recurso ausente em consultas de arquivos de mods e dados (7). | Parcial | O port intercepta duas variantes de stat. Medir acertos em bases com mods. Testar expiração, troca de diretório, criação de arquivo e isolamento de saves. |
| `enable_blackbox = 1` | Guarda eventos de ticks demorados com contribuição por subsistema. | Pendente | Criar buffer circular limitado por shard. Validar descarte dos mais antigos, memória limitada e JSON válido sem dados dos jogadores. |
| `blackbox_threshold_ms = 0` | Zero escolhe o orçamento do tick. Valores positivos ficam entre 5 e 500 ms. | Pendente | Conferir 33.333 µs a 30 Hz e 16.667 µs a 60 Hz. Registrar somente acima do limite, incluindo teste de igualdade. |
| `enable_http_metrics = 0` | Interface HTTP local opcional com métricas JSON. | Pendente | Exportar a mesma amostra usada pelo profiler. Sem socket ou thread extra quando desligado. Quando ligado, validar loopback, resposta JSON e encerramento. |
| `http_port = 7869` | Porta da interface HTTP. | Pendente | Validar 1 a 65535, tratar porta em uso sem derrubar o jogo e testar portas diferentes para Master e Caves. |

## Fase 2 — frequência de rede, simulação e transporte

| Chave e valor enviados | Comportamento de referência | Linux 0.1 | Próxima mudança e critério de aceite |
| --- | --- | --- | --- |
| `net_tick_rate_30hz = 30` | Política de rede na simulação de 30 Hz. Zero delega ao servidor, 15 e 30 pedem taxas diferentes (11). | Via lançador | `--rede-do-ini` acrescenta `-tick` sem substituir argumento explícito. Confirmar precedência com `cluster.ini`, reconexão e taxa observada no cliente. O comando pode prevalecer sobre o cluster. |
| `sim_tick_rate = 30` | O parser seleciona 60 apenas para o valor 60. O INI descreve um modo experimental com sincronização e negociação. | Pendente | Manter 30 como referência. Antes de habilitar 60, verificar relógio do mundo, temporizadores, física, clientes comuns e troca entre shards. |
| `enable_raknet_instant_wake = 1` | Reduz a espera pelo processamento de pacotes via evento (5). | Pendente | Identificar a interface de espera realmente usada pelo transporte Linux. Exigir redução de latência sem espera ocupada, perda ou aumento significativo de CPU ociosa. |
| `enable_rpc_qos = 1` | Classifica RPCs de jogo, mods, clientes e shards por prioridade e canal (9). | Pendente | Capturar ordenação em cargas de teste e exercitar chat, movimento e combate com perda simulada. Preservar ordem causal, inclusive para RPC desconhecido. |
| `enable_input_micro_flush = 1` | Agrupa sinais urgentes e acorda o envio depois da rotina normal (12). | Pendente | Depende da integração de transporte. Medir intervalo entrada–envio e frequência de despertares. Se o mecanismo estiver ausente, manter o envio comum. |

## Fase 3 — VM, memória e coleta de lixo

O StarveJIT já oferece uma VM nativa para servidores Linux. O plano é reutilizá-la em builds compatíveis e separar o responsável pela memória e pelo GC do responsável por medir as pausas. A matriz da revisão 1.2.13 não contém o ELF 770015 examinado. Os seis desligamentos da referência estão em [WINDOWS.md](WINDOWS.md).

| Chave e valor enviados | Comportamento de referência | Linux 0.1 | Próxima mudança e critério de aceite |
| --- | --- | --- | --- |
| `enable_mimalloc = 1` | Usa um alocador alternativo na criação de estado Lua da camada inicial (1). | Pendente | Avaliar uma interface de alocador por estado. Testar criação, realocação, falha e destruição sem misturar alocadores entre objetos. |
| `enable_adaptive_gc = 1` | Ajusta o orçamento da coleta incremental com carga e memória (3). | Pendente | Depende de tempo real de tick e de uma API de GC. Reproduzir cargas calma e intensa, medindo pausas e crescimento do heap. |
| `enable_anti_stw_gc = 1` | Intervém em determinados pedidos de coleta completa (3). | Pendente | Distinguir pedidos adiáveis de coletas obrigatórias. Verificar finalizadores, baixa memória, desligamento e ausência de adiamento indefinido. |
| `gc_spare_target_ms = 28.0` | Parâmetro de tempo usado para estimar folga do tick. | Pendente | Definir a relação entre perfil, valor do INI e duração do tick. Testar folga positiva, zero e estouro de orçamento. |
| `gc_calm_max_ms = 4.0` | Limite de trabalho de GC em baixa carga. | Pendente | Aplicar limite ao orçamento e registrar tempo solicitado e observado. Verificar se a VM permite interromper o passo. |
| `gc_busy_min_ms = 0.4` | Mínimo pretendido sob carga. O perfil balanced também contém 0,35 ms. | Pendente | Resolver a precedência por medição e mostrar a escolha. Garantir progresso do GC em carga sustentada. |
| `gc_emergency_add_mb = 256` | Margem de emergência. O parser limita a faixa a 64–2048 MB. | Pendente | Simular pressão de memória e limites do processo. Confirmar saída do modo de emergência e recuperação de memória. |

## Fase 4 — consultas espaciais, caminho e replicação

| Chave e valor enviados | Comportamento de referência | Linux 0.1 | Próxima mudança e critério de aceite |
| --- | --- | --- | --- |
| `enable_spatial_zerocopy = 1` | Consultas de entidades e luz com menos cópias de dados (2). | Pendente | Comparar resultados, ordem e filtros de tags com a consulta de referência. Testar entidade removida durante uma consulta e células vazias. |
| `enable_fast_astar = 1` | Busca A* com índice por hash e heap binário, com saída para o algoritmo normal (6). | Pendente | Começar por mapas determinísticos em teste isolado. Verificar custo, obstáculos, desempate, ausência de caminho, consumo de memória e limite de trabalho por etapa. |
| `enable_replica_fastpath = 1` | Otimiza consultas de réplicas, remoções e preparação de serialização (10). | Pendente | Comparar conjuntos visíveis e sequência de criação/destruição ao entrar, atravessar buracos de minhoca, mudar de shard e reconectar. |
| `replica_construct_budget = auto` | Limite de construções não urgentes. Auto usa 64, 96 ou 128. Zero não limita. Valores explícitos de 16 a 1024 (10B). | Pendente | Confirmar precedência e preservar ordem pai–filho e entidades urgentes. Testar grandes bases sem fome da fila nem entidades invisíveis. |

## Fase 5 — carregamento, serialização e persistência

| Chave e valor enviados | Comportamento de referência | Linux 0.1 | Próxima mudança e critério de aceite |
| --- | --- | --- | --- |
| `enable_libdeflate = 1` | Caminho alternativo de compressão compatível com o formato zlib (4). | Pendente | O ELF define `compress2` internamente. Buscar integração suportada e testar leitura cruzada de dados, buffers curtos, entradas vazias e corrompidas. |
| `libdeflate_level = 5` | Nível solicitado entre 1 e 12. O perfil também fornece um nível. | Pendente | Definir qual nível prevalece e medir tempo e tamanho por nível. Exigir descompressão idêntica para o conteúdo lógico. |
| `enable_fast_load = 1` | Aceleração de leitura e descompressão de recursos (4). | Pendente | Medir carregamento frio e quente de scripts e mods. Identificar o gargalo antes de selecionar cache ou leitura antecipada. Preservar ordem de carregamento. |
| `enable_fast_dumper = 1` | Serialização acelerada com limites e retorno ao caminho comum (4). | Pendente | Comparar ciclo de serialização e leitura de tabelas Lua, Unicode, números e estruturas profundas. Tratar ciclos e tipos não suportados sem perda de dados. |
| `enable_async_save = 1` | Coordenação por caminho, arquivo temporário, flush e substituição (8). O grau de assincronia é incerto. | Pendente | Primeiro validar escrita parcial, sincronização, troca atômica e sincronização do diretório. Testar disco cheio, falha e reinício em cada etapa. Só depois avaliar fila limitada e drenagem no encerramento. |

## Componentes sem uma chave exclusiva no INI

| Área da referência | Situação e decisão para Linux | Prova necessária |
| --- | --- | --- |
| Proxy de 297 exportações, entrada PE e seleção do processo | Substituídos no protótipo por um lançador local, `LD_PRELOAD` e filtro pelo nome do processo. As exportações Windows não se aplicam ao ELF. | Iniciar e reverter sem editar o executável. Confirmar que processos com outro nome não ativam o port. |
| VM Lua e StarveJIT | A referência Windows 1.1.2 da VM tem 114 entradas. O StarveJIT 1.2.13 documenta 116 no Linux. O Vigília permanece independente. | Conferir o perfil do ELF, testar os quatro modos e comparar pilha, erros, callbacks, corrotinas, limites de I/O, mods e saves. |
| Ponte C++/Lua, chamadas de métodos e proxies | Pendente da interface da VM. Medir custo da passagem de argumentos e chamadas repetidas. | Mesmo resultado, erro e ciclo de vida para cada método testado. |
| Física Bullet, formas, máscaras de colisão, subpassos e sincronização de movimento | Avaliar primeiro os módulos de física do StarveJIT para Linux. Medir CPU e comparar com a simulação original. | Comparar colisões, movimento, carregamento e transições em cenários repetíveis. |
| Matrizes, hashes de texto, tags, GUID, atualização de entidades e animações | Selecionar um gargalo por vez a partir de medições. Os nomes vêm de mensagens do módulo de motor. | Testar invalidação após mutação ou remoção. Comparar estado e ordem de atualização. |
| Máscaras de visibilidade, limpeza de listas RM3, variáveis de rede e serialização | Incluir nos ensaios de replicação da fase 4. | Comparar estado final dos clientes e ausência de divergência depois de reconectar. |
| Afinidade por shard, prioridade, EcoQoS, memória e pré-aquecimento | Apenas a tolerância de timer está implementada. Avaliar afinidade e leitura antecipada separadamente, respeitando CPU e memória disponíveis. | Ensaiar Master e Caves simultâneos em host dedicado e com limites de CPU. |
| JSON, caixa-preta e relatório externo opcional | Analisar compatibilidade dos campos públicos. Manter diagnósticos locais. O executável auxiliar não foi fornecido e está fora do port atual. | Nenhum envio externo pelo otimizador e nenhuma coleta de credenciais. Validar JSON com dados de teste. |

## Critério para mudar o estado de um item

Registre a versão do servidor, o código alterado, a opção avaliada e o resultado reproduzível. Separe três perguntas. A opção foi lida? O caminho foi de fato executado? A medição mostrou benefício sem alterar o estado do jogo? Somente a terceira permite publicar uma alegação de ganho. Se uma interface necessária não existir, registre o bloqueio e preserve o comportamento original do jogo.
