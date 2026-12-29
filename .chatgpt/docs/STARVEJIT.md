# Vigília DST e StarveJIT no Linux

[Início](../../README.md) · [Plano das 30 opções](PLANO-DO-PORT.md) · [Análise de Windows](WINDOWS.md) · [Testes e continuidade](CONTINUIDADE.md)

**O StarveJIT já oferece uma VM Lua e otimizações do motor para o servidor Linux x86-64.** A proposta do Vigília DST é complementar esse trabalho com configuração, diagnóstico e otimizações do servidor que ainda façam diferença depois de medir o StarveJIT isoladamente.

A comparação distingue três coisas. A amostra de Windows 1.6.0 incorpora o StarveJIT 1.1.2. O projeto independente [StarveJIT](https://github.com/f1sherb0y/StarveJIT) foi consultado na versão **1.2.13**. O **Vigília DST 0.1** é o protótipo Linux deste repositório. A integração entre os dois projetos Linux continua em planejamento.

## Compatibilidade antes de combinar

| Item | Verificação |
| --- | --- |
| Plataforma | A distribuição nativa de servidor Linux usa `libstarvejit_dst.so`. A versão de cliente com Proton usa o pacote de Windows. |
| Builds declaradas na revisão 1.2.13 | 768999 como ativa, mais 768736, 768513 e 765779. |
| Executável usado nos testes do Vigília | DST 770015, GNU Build ID `6896e82d8d9d4a1875adc8c4c6038ffd4363c002`. |
| Resultado | Nenhum dos quatro perfis Linux coincide. A integração nessa build não foi validada. Usar o Vigília sozinho até confirmar uma versão compatível do StarveJIT. |

Para verificar outra instalação, a partir da raiz do projeto:

```bash
cd .chatgpt/linux
export DST_BIN64=/srv/dst/bin64
./verificar-servidor --starvejit
```

O verificador consulta a [matriz local](../linux/starvejit-linux.tsv) pelo GNU Build ID e pelo SHA-256 do ELF, sem rede e sem carregar as bibliotecas. O retorno 0 indica correspondência de perfil e sucesso das demais verificações locais. O retorno 1 indica falha em um pré-requisito geral. O retorno 2 indica que faltou a matriz, o Build ID ou um perfil correspondente. Uma correspondência não valida a execução conjunta.

A matriz é um retrato da revisão indicada no fim deste documento. Quando a Steam ou o StarveJIT atualizar, rever o arquivo de builds ativas e os campos `roles.linux_server` de cada perfil. Conferir o binário real. Não deduzir compatibilidade só pelo tamanho ou pelo nome.

## Comparação por recurso

A primeira coluna técnica descreve a camada da amostra de Windows **além da VM embutida**. A segunda indica o que foi encontrado na documentação e no código público da versão Linux 1.2.13. “Não confirmado” significa que não foi estabelecida equivalência nas fontes consultadas. A última coluna separa o que existe hoje do que é proposta.

| Recurso | Camada de Windows | StarveJIT para Linux | Vigília DST e decisão para o port |
| --- | --- | --- | --- |
| VM Lua 5.1, compilação JIT e bytecode | Delega à VM embutida se houver compatibilidade | Runtime baseado em LuaJIT 2.1 adaptado à semântica Lua 5.1 do DST, com JIT e MJIT | Hoje mantém a VM do jogo. Usar o StarveJIT como fornecedor opcional, sem desenvolver outra VM. |
| Integração Lua e C++ | Tabela da integração de Windows com 114 entradas | O guia documenta 116 entradas no Linux e uma ponte nativa para funções do motor | Atribuir ao StarveJIT. Os endereços e as contagens das duas plataformas não são intercambiáveis. |
| Memória e alocação | Caminho opcional com mimalloc | Alocador próprio, ajustes de glibc e opções de páginas de memória | Não combinar alocadores no mesmo estado Lua. Alocador próprio não comprova uso de mimalloc. |
| Coleta de lixo | Orçamento adaptativo e tratamento de certas coletas completas | GC dirigido pelo jogo, orçamento e adiamento de trabalho em frames pesados | Medir pausas e heap. Não iniciar outro controlador para a mesma VM. |
| Física, transformações e atualizações de componentes | A amostra inclui rotinas da VM para Bullet e matrizes | Bullet, transformações, tarefas paralelas, componentes e ciclo de vida de entidades | Priorizar o motor existente, verificando física e chamadas observáveis pelos mods. |
| Animação e busca por GUID | Caminhos integrados à VM | Estado de animação em servidor sem renderização e busca de entidades por GUID | Medir o comportamento no servidor. Não presumir que o cache gráfico do cliente exista no Linux. |
| FindEntities e consultas espaciais | Alternativa de consulta com menos cópias | Índice espacial, filtros e consultas de entidades | Deixar com o StarveJIT no modo combinado. Verificar ordem, tags e remoção durante consultas. |
| Réplicas, visibilidade e serialização de rede | Caminho alternativo RM3 e orçamento de criação | Visibilidade RM3, alterações de NetVars, eventos e atualização de réplicas | Evitar controlar a mesma lista duas vezes. O limite por tick da amostra ainda requer teste específico. |
| Serialização de dados Lua | Conversão acelerada com retorno ao caminho comum | Compatibilidade com bytecode e `string.dump`. Isso não comprova equivalência ao serializador de saves. | Comparar dados lógicos após salvar e recarregar antes de propor implementação. |
| Carregamento e arquivos | Cache de ausências, carregamento rápido e compressão | Leitura de ZIP e DiskFS por mapeamento de memória | Cache negativo parcial no Vigília. Medir acertos junto ao acesso mapeado. Avaliar compressão separadamente. |
| A* e libdeflate | Rotinas próprias de busca de caminho e compressão | Não confirmado um substituto equivalente | Pendentes. Priorizar por tempo de CPU medido, com testes de caminhos e leitura cruzada. |
| Persistência de saves | Temporário, flush e troca de destino. Assincronia total incerta. | Não confirmado o mesmo protocolo de gravação | Pendente. Manter a gravação original até testar falhas e recuperação. |
| Entrada, prioridade de RPC e despertar de rede | Classificação, agrupamento de sinais e despertar condicional | Otimizações de rede e réplicas não demonstram o mesmo classificador | Pendente. Testar ordem, latência e uso de CPU sem interferir no RM3. |
| Frequência de rede e simulação | Opções distintas de rede e simulação a 30 ou 60 Hz | Não confirmado controle equivalente da simulação por essas opções | O lançador do Vigília pode pedir 15 ou 30 de rede. A simulação permanece sob controle do jogo. |
| Temporização e política de CPU | Resolução de timer, prioridade e seleção por perfil | Há otimizações de execução e memória. Não foi comprovada equivalência à política do Windows. | Implementado ajuste de tolerância do timer no Linux. Medir custo e atraso, sem prometer maior FPS. |
| Perfil de desempenho e falhas | Resumos, métricas HTTP opcionais e caixa-preta local | Profiler nativo, zonas C++ e relatório externo de falhas | O Vigília mede consultas e esperas localmente. HTTP, caixa-preta e percentis de tick estão pendentes. |

**Qual cobre mais?** Na versão Linux consultada, o StarveJIT cobre mais áreas do motor do que o protótipo Vigília. A camada de Windows cobre outras políticas de servidor, especialmente transporte, persistência e diagnóstico. A quantidade de módulos não determina o ganho de desempenho. Compare tempos de tick, CPU, memória e estabilidade na mesma carga.

## Como unir os dois sem disputar o mesmo trabalho

1. **Fixar versões.** Registrar versão do jogo, Build ID, SHA-256, revisão do Vigília e pacote do StarveJIT. Verificar o perfil acima e estabelecer um controle com o jogo original. Sem perfil compatível, não prosseguir com o modo combinado.
2. **Validar separadamente.** Rodar o Vigília sozinho e o StarveJIT sozinho no mesmo mundo de teste, em momentos diferentes. Confirmar nos registros qual VM foi ativada. Desabilitar envio externo nos ensaios com `STARVEJIT_REPORTS=0`. Na versão consultada, os relatórios do StarveJIT são habilitados por padrão e podem incluir dados de jogadores.
3. **Dar ao lançador uma única decisão.** Planejar modos explícitos para jogo original, Vigília, StarveJIT e combinação. O lançador oficial do StarveJIT e o lançador deste projeto usam `LD_PRELOAD`. Na implementação futura, uma única rotina deve preparar a lista final, preservar entradas permitidas já existentes, eliminar duplicatas e definir a ordem testada. O lançador atual não gerencia o StarveJIT. Não empilhar lançadores como se a combinação já fosse suportada.
4. **Começar pela medição.** No primeiro teste conjunto, deixar a VM e o motor a cargo do StarveJIT. Habilitar no Vigília somente o profiler. Depois acrescentar, uma de cada vez, tolerância do timer, cache de ausências e política de rede. Comparar os modos com a mesma taxa de rede.
5. **Resolver conflitos por recurso.** A amostra Windows desliga seis caminhos quando sua VM entra em uso. Isso é uma pista para a integração, não uma regra automática para outra versão. Reservar alocador e GC ao dono da VM. Não duplicar consultas espaciais ou operações de réplicas. Validar o serializador separadamente. Preservar o INI em disco e registrar o valor pedido e o valor efetivo por módulo.
6. **Falhar de forma previsível.** Se a combinação for solicitada sem compatibilidade, informar o motivo e permitir nova execução só com o Vigília. Para reverter, desligar o shard normalmente e voltar ao comando original, sem variáveis de pré-carregamento adicionadas pelos testes. Manter as bibliotecas separadas e opcionais.

### Quando considerar a integração validada

| Cenário | Verificação mínima |
| --- | --- |
| Jogo original, cada projeto isolado e os dois juntos | Partida pronta, salvamento, recarga e encerramento sem falha nova. Mesma versão, carga e mundo inicial. |
| Mods Lua e muitas entidades | Conferir eventos, sequência de consultas, consumo de memória, pausas de GC e p95/p99 de tick por uma fonte confiável. |
| Base grande e muitos jogadores | Comparar visibilidade, posição, ordem de eventos, desconexões, latência e CPU. |
| Master e Caves | Entrar, migrar e retornar sem perder personagem, inventário ou estado do mundo. |
| Remoção e atualização | Reverter ao jogo original e carregar o mesmo save. Atualizar o servidor não pode ativar silenciosamente um perfil desconhecido. |

Contadores de `nanosleep` não medem tempo de tick. Um bom resultado no cache sintético não comprova ganho no jogo.

## Fontes verificáveis

Referência externa fixada em [StarveJIT v1.2.13](https://github.com/f1sherb0y/StarveJIT/commit/1055460122b970482f93113c3027bffe750e1f2e). As fontes descrevem a implementação externa. Nenhum pacote StarveJIT foi incorporado ao Vigília.

- [Suporte, lançamento e aviso de privacidade](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/README.en.md)
- [Seleção das builds](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/dst/builds/active_build.json) e perfis Linux de [768999](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/dst/builds/768999/build.json), [768736](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/dst/builds/768736/build.json), [768513](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/dst/builds/768513/build.json), [765779](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/dst/builds/765779/build.json)
- [Organização da VM e integração por plataforma](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/AGENTS.md) e [módulos do motor Linux](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/dst/opt/README.md)
- [Variáveis de ambiente](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/docs/env-vars.md) e [lançador oficial](https://github.com/f1sherb0y/StarveJIT/blob/1055460122b970482f93113c3027bffe750e1f2e/dst/scripts/starvejit-dst-launch)
