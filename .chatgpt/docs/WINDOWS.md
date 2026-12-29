# Referência de Windows

[Início](../../README.md) · [Plano por chave](PLANO-DO-PORT.md) · [Leitura da desmontagem](../windows/analise/LEIA-ME.md)

A origem desta análise são os dois arquivos fornecidos pelo responsável pelo projeto. Os comentários do INI descrevem a intenção de cada opção. O Assembly permite verificar comparações, dados e chamadas. Os testes em Linux medem outra implementação. A DLL não foi executada.

## Origem e integridade

A amostra estudada era uma DLL Windows PE32+ x86-64 de 1.959.936 bytes, com sete seções. O texto interno indicava versão 1.6.0 e StarveJIT 1.1.2. O INI recebido tinha 4.912 bytes em UTF-8 com finais de linha CRLF. Os [hashes da amostra](../windows/analise/LEIA-ME.md) identificam o material usado no estudo.

A árvore atual preserva as 30 opções em [servidor.ini](../windows/referencia/servidor.ini), com comentários reescritos. O arquivo tem um [SHA-256 próprio](../windows/referencia/SHA256SUMS). Para verificá-lo, a partir da raiz use `(cd .chatgpt/windows/referencia && sha256sum -c SHA256SUMS)`.

A DLL não está incluída na árvore atual. Nomes específicos do produto e de arquivos da amostra foram substituídos por descrições entre colchetes nos comentários do Assembly, no leitor e no pseudocódigo. Os endereços e as instruções da listagem permanecem intactos. A referência de Windows não é o código-fonte do Vigília DST. O [plano de integração](STARVEJIT.md) descreve separadamente a distribuição Linux do StarveJIT.

### Onde encontrar a evidência

| Arquivo | O que consultar |
| --- | --- |
| [fluxos.c](../windows/analise/fluxos.c) | 12 fluxos reescritos em pseudocódigo C. Os nomes descritivos e os tipos são inferidos. Não compila. |
| [iphlpapi.asm](../windows/analise/iphlpapi.asm) | 357.492 linhas de instruções e diretivas em sintaxe Intel, com endereços relativos e comentários. A leitura linear inclui alinhamento e pode interpretar dados como instruções. |
| [leitor.html](../windows/analise/leitor.html) | Busca local, navegação entre endereços, pseudocódigo e tabelas. Baixe o arquivo e abra-o no navegador. |
| [configuracao.tsv](../windows/analise/configuracao.tsv) | Cada chave, valor, comparação, atribuição, endereço de armazenamento e eventual desativação com a VM. |
| [api_lua.tsv](../windows/analise/api_lua.tsv) | 114 entradas de integração. O endereço aponta para uma implementação dentro da DLL. |
| [importacoes.tsv](../windows/analise/importacoes.tsv) e [exportacoes.tsv](../windows/analise/exportacoes.tsv) | 202 importações nomeadas e 297 exportações da interface de Windows. |
| [variaveis.tsv](../windows/analise/variaveis.tsv) | 51 identificadores STARVEJIT encontrados como textos referenciados. A lista inclui rotinas de cliente e servidor. A presença do nome por si só não prova que uma opção esteja ativa. |

RVA é o deslocamento em relação à base da imagem. A primeira coluna do Assembly usa seis dígitos hexadecimais. A base preferencial desta DLL é `0x180000000`. Por exemplo, `003F83` corresponde a `0x180003F83` nessa base. Nenhum desses endereços localiza a mesma rotina no ELF de Linux.

## Do carregamento ao primeiro tick

1. **Interface de rede do Windows.** As 297 exportações encaminham chamadas para a biblioteca de sistema. A rotina em `001000` combina o diretório do sistema com o nome da DLL e resolve a exportação pedida. O primeiro exemplo de encaminhamento começa em `025381`.
2. **Identificação do processo.** A entrada PE está em `077E50`. Em `00A120` começa o tratamento específico da DLL. A comparação em `00A1BC` restringe a inicialização do otimizador a `dontstarve_dedicated_server_nullrenderer_x64.exe`. Existem verificações do formato PE, do início do código e caminhos de inicialização direta e adiada.
3. **Opções.** O código em `002FF0` prepara a medição de tempo e localiza a pasta da biblioteca. Em `0031BC` usa o nome do INI. As comparações das 30 chaves começam em `003904`. A chamada em `003F4B` aplica o perfil antes da seleção da VM.
4. **VM.** Em `003F83` há uma tentativa de integração. A rotina em `065D70` valida o executável. O registro de servidor em `187A60` identifica a build Windows **765779**. O registro de cliente existente no binário não muda o filtro de nome da entrada principal.
5. **Motor.** Quando a integração funciona, o caminho de servidor passa por `066329` e avalia otimizações em `0518F0`. Cada rotina pode ter verificações adicionais. Se a integração não funcionar, o ramo em `0043EF` avalia compatibilidade com outras bibliotecas. Uma resposta negativa nessa etapa também pode desativar módulos.
6. **Medição.** Em `010620` estão a atualização da frequência de rede, a contagem dos ticks e a decisão de registrar picos. Há contadores para Lua, GC, rede, réplicas, consultas espaciais, A*, compressão e saves. O total efetivamente medido depende dos caminhos ativados.

## Por que o INI não basta para saber o que rodou

O arquivo enviado contém **28 valores numéricos e dois valores textuais**, `hardware_tier = balanced` e `replica_construct_budget = auto`. Dezoito chaves têm prefixo `enable_`. O código lê opções, aplica perfis e escolhe caminhos compatíveis. Um valor configurado pode divergir do valor efetivo.

| Opção da camada inicial | RVA que a zera após sucesso da VM | Interpretação |
| --- | --- | --- |
| `enable_spatial_zerocopy` | `003F93` | O motor integrado tem rotinas próprias de consulta espacial. |
| `enable_replica_fastpath` | `003F9A` | A integração tem caminhos próprios de visibilidade e serialização de réplicas. |
| `enable_mimalloc` | `0041A5` | A criação de estado da VM também trata a escolha de alocador. |
| `enable_adaptive_gc` | `0041AC` | A VM trata orçamento de GC por outra interface. |
| `enable_anti_stw_gc` | `0041B3` | O ramo da VM avalia uma coleta completa em um ponto de chamada conhecido. |
| `enable_fast_dumper` | `0041BA` | Não foi demonstrada equivalência entre a rotina desligada e o serializador efetivo. |

São alterações em memória. O código observado não precisa editar o INI para fazê-las. As duas primeiras ocorrem logo após o teste do retorno. As outras quatro dependem de a inicialização chegar à segunda verificação, em `004191`.

### O que a integração Lua cobre

A tabela contém 77 nomes `lua_`, 33 nomes `luaL_` e quatro funções `dst_`. Entre as extensões do jogo estão `lua_set_gc_time_budget`, `lua_is_io_sandboxed`, `dst_set_io_sandboxed`, `dst_register_debug_getsize` e os marcadores `dst_profiler_push` e `dst_profiler_pop`. Substituir uma VM requer avaliar pilha, tipos, erros, corrotinas, callbacks, proteção de I/O e ciclo de vida dos objetos.

- Em `065F3D` a contagem é 114. Há validações de compatibilidade antes de marcar sucesso em `066103`. A tabela não representa 114 símbolos exportados pelo servidor Linux.
- `STARVEJIT_DST_DISABLE` controla a tentativa de integração. `STARVEJIT_DST_JIT=0` atua sobre a compilação JIT. `STARVEJIT_DST_ENGINE_OPT=0` desliga o conjunto de otimizações do motor. São decisões distintas.
- Em `066A80` a interface guarda um orçamento. Em `0669C0` o caminho de GC trata o próximo passo compatível, a configuração de modo e uma chamada específica de coleta completa. O controlador alternativo fica em `010E30` e `01DEF0`.

### Perfis e temporização

| Perfil | Orçamento automático de réplicas | Alvo do GC | Máximo em período calmo | Mínimo em período ocupado |
| --- | ---: | ---: | ---: | ---: |
| low | 64 | 26 ms | 3 ms | 0,50 ms |
| balanced | 96 | 28 ms | 4 ms | 0,35 ms |
| unleashed | 128 | 29 ms | 6,5 ms | 0,15 ms |

A tabela descreve constantes observadas nos ramos de `00F990`. O INI pede 0,4 ms para `gc_busy_min_ms`, mas o ramo balanced carrega 0,35 ms em `00FB95`. O orçamento automático de 96 não prova que o caminho de réplicas ficou ativo. O perfil balanced seleciona a classe de prioridade acima do normal e pode pedir resolução de timer de 1 ms. Esse pedido de Windows é diferente da tolerância de espera configurada pelo port Linux.

### Diagnóstico, rede e gravação

- **Rede.** Simulação e envio são parâmetros independentes. O INI pede 30 Hz para ambos. O código usa 33.333 µs e 16.667 µs como orçamentos aproximados para 30 e 60 Hz. Em `012BA0` há classificação de RPCs e sinalização condicional do evento de envio. A promessa de preservar todos os valores de `cluster.ini` vem dos comentários do INI e requer validação.
- **Métricas.** A opção HTTP está desligada. Quando habilitada, o código em `013F84` seleciona o loopback IPv4, com porta 7869 no INI. O INI menciona `/metrics`. Não foi testado o tratamento de rotas ou métodos. A caixa-preta tem exportação para um arquivo JSON local. O teste de duração em `010ADF` é estritamente maior que o limite.
- **Relatórios externos.** Na criação do estado Lua existe um caminho opcional para `StarveJITReporter.exe`. A variável `STARVEJIT_REPORTS=1` ou, na sua ausência, o marcador local `StarveJIT/reporting.enabled` controlam esse caminho. O auxiliar não veio nos anexos. Não se conhece o comportamento dele. O port não inicia esse programa.
- **Saves.** Os trechos `012AC0`, `015E60`, `0217A0` e `021A70` mostram associação de buffer, seleção por caminho, coordenação de escrita, temporário, tratamento de escritas parciais, flush e substituição. A chave `enable_async_save` sozinha não comprova execução de toda a operação em segundo plano.

Consulte o [plano de port](PLANO-DO-PORT.md) para as demais otimizações, os critérios de aceitação e os limites do que já se sabe.
