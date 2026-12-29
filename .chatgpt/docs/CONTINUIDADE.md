# Vigília DST · Retomar o port Linux

[Início](../../README.md) · [Plano de port](PLANO-DO-PORT.md) · [Integração planejada](STARVEJIT.md) · [Resultados e ambiente](../linux/LEIA-ME.md)

## Ponto de partida para uma nova sessão

> Estou trabalhando no Vigília DST 0.1, um otimizador de servidor dedicado de Don't Starve Together para GNU/Linux x86-64. Leia o README, este documento e a linha do plano da funcionalidade escolhida. Use o material de análise preservado, o executável oficial da Steam e as fontes do StarveJIT citadas no plano. A análise do binário Windows é estática e o pseudocódigo é parcial. A prioridade é obter uma linha de base em um mundo completo e comparar uma mudança por vez. Registre a versão, evidência, limitações e o próximo passo sem incluir dados privados.

O arquivo de uso diário é `linux/vigilia.ini`. A configuração completa de referência é `windows/referencia/servidor.ini`. A DLL da amostra não é necessária para continuar.

## O que já está pronto

- **Referência.** Identificação da amostra por hash, 30 chaves preservadas, 12 fluxos em pseudocódigo, seção de código desmontada, leitor offline e tabelas. A VM identificada é StarveJIT 1.1.2. A build 765779 é a referência Windows embutida.
- **Protótipo.** [vigilia.c](../linux/src/vigilia.c) implementa `load_ini`, `start`, `resource`, `query`, `nanosleep` e `report`. [iniciar-dst](../linux/iniciar-dst) cuida do ambiente e da opção de rede. [verificar-servidor](../linux/verificar-servidor) lê o ELF sem executar o jogo.
- **INI.** Três chaves chegam à biblioteca. A quarta é usada pelo lançador com `--rede-do-ini`. Há ainda dois parâmetros exclusivos do Linux. O INI completo foi testado sem conversão com a sonda. O teste observou cache ativo, saída de métricas, tolerância de 50.000 para 1.000 ns e adição de `-tick 30` somente com a opção do lançador. Não foram verificados os efeitos das demais chaves, que ainda não têm implementação.
- **Servidor real.** AppID 343050, depot Linux 343052, manifesto 2984873818975679105, versão 770015. A biblioteca carregou e a taxa indicada pelo log passou de `U=15(2)` para `U=30(1)`. O registro de prefabs falhou por ausência de `anim/ghost_wathgrithr_build.zip` nas duas execuções finais, com e sem a biblioteca. Ambas encerraram com código 6. Uma execução anterior com XMLs ausentes também teve SIGSEGV de causa indeterminada.
- **Lacunas.** Sem mundo ativo, sem teste com jogadores ou campanha de desempenho. O profiler atual mede esperas e consultas. A implementação de VM, GC, física, replicação, saves e A* está pendente.

## Integração com o StarveJIT

O projeto externo suporta Linux. O verificador do Vigília compara o ELF com a matriz de quatro perfis do StarveJIT 1.2.13 quando chamado com `--starvejit`. A versão 770015 verificada não corresponde a nenhum deles. Se o servidor ou o StarveJIT mudar, atualize os dados com base nos perfis públicos. Até a combinação passar pela [matriz de testes](STARVEJIT.md), o Vigília funciona sozinho. No ensaio do componente externo, use `STARVEJIT_REPORTS=0` para evitar envio de dados.

## Experiência prioritária

1. Usar uma instalação **completa** do servidor dedicado oficial da Steam, sem mods na primeira rodada. Registrar `version.txt`, Build ID e SHA-256 do ELF com `./verificar-servidor`. Comparar com o [registro da versão 770015](../linux/LEIA-ME.md). Em nova versão, rever as importações antes de interpretar ausência de contadores.
2. Gerar um cluster privado de teste sem jogadores e guardar uma cópia inicial. Validar primeiro o executável original até carregar o mundo, salvar, encerrar normalmente e recarregar. Se faltar um arquivo, verificar a integridade da instalação antes de atribuir o erro à biblioteca.
3. Repetir com o port, mantendo a mesma taxa de rede, carga, mundo inicial e opções do servidor. Isolar os efeitos na ordem da tabela. Evitar que dois processos escrevam no mesmo mundo.
4. Comparar CPU, RSS, tempo até o mundo estar pronto, frequência de consultas evitadas e atraso das esperas em janelas equivalentes. Repetir com os mesmos mods e depois com Master e Caves. Verificar se novos arquivos ficam temporariamente invisíveis em atualizações de mods.
5. Registrar o que foi medido e as diferenças sem anexar logs brutos. Se faltar um ponto confiável de medição de ticks, deixar p95 e p99 de tick como indisponíveis. Não inferir FPS, simulação ou latência de rede a partir de `nanosleep`.
6. Em seguida escolher a primeira linha pendente do [plano](PLANO-DO-PORT.md) que tenha um teste independente. Priorizar o registro dos valores efetivos e a distinção entre opção lida, ignorada e ativa.

| Ensaio | Execução | Controle |
| --- | --- | --- |
| A | Executável original | Referência sem biblioteca |
| B | Lançador, somente profiler | Custo da medição |
| C | B com timer ativado | Efeito da tolerância do temporizador |
| D | B com cache ativado | Custo, acertos e validade do cache |
| E | Timer e cache juntos | Interação dos dois recursos |
| F | Taxa de rede explícita | Comparar com o original na mesma taxa e com clientes de teste |

## Busca rápida na análise

A partir da raiz, use buscas pontuais. A leitura integral do HTML e do Assembly consome muito contexto.

```bash
cd .chatgpt/windows/analise
grep -w 'enable_adaptive_gc' configuracao.tsv
grep -w 'lua_gc' api_lua.tsv
grep -n -A 8 '^003F83  ' iphlpapi.asm
grep -n 'STARVEJIT_DST_ENGINE_OPT' variaveis.tsv
```

A função em `065D70` decide a integração da VM no Windows. O caminho alternativo de GC está em `010E30`. Esses RVAs não podem ser reutilizados no ELF. O executável Linux examinado não expôs a API Lua por símbolos dinâmicos, mesmo contendo o texto Lua 5.1.

## Registro para a próxima sessão

| Campo | Preencher ao encerrar uma etapa |
| --- | --- |
| Versão | Ref Git, build do jogo, arquitetura e glibc |
| Mudança | Módulo, chave, valor solicitado e comportamento efetivo |
| Validação | Comando sem segredos, cenário A–F, duração e resultado do controle |
| Limites | O que não foi testado, falhas ou risco de regressão |
| Continuidade | Documento atualizado, próximo teste e critério de aceite |

Mantenha fora do histórico o servidor da Steam, os dados de jogo, saves, tokens, logs identificáveis e artefatos produzidos por `make`. Preserve a relação entre os endereços da análise, as tabelas e o hash da amostra. Não atribua ao Vigília as rotinas de Windows.
