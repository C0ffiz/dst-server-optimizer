# Leitura de iphlpapi.dll para o servidor dedicado de DST

Depois de clonar o projeto, abra [leitor.html](leitor.html) em um navegador local. O arquivo é independente e funciona offline com JavaScript. Escolha um fluxo, clique em um endereço e use Voltar para retornar. A busca aceita um nome, um RVA como 003F83 ou o endereço virtual 0x180003F83.

O GitHub pode omitir a prévia dos arquivos maiores. O leitor inclui os dados e funciona sem rede. Para economizar contexto em uma sessão, comece pelas tabelas e faça buscas por RVA no Assembly.

## Leitura em um editor

- [fluxos.c](fluxos.c) reúne 12 fluxos em pseudocódigo C. Os 96 marcadores @ levam à primeira coluna do Assembly.
- [iphlpapi.asm](iphlpapi.asm) contém toda a seção .text em sintaxe Intel, com comentários em português. Pesquise, por exemplo, ^003F83 com expressão regular.
- [configuracao.tsv](configuracao.tsv) mapeia as chaves do INI aos pontos de leitura e armazenamento. Em replica_construct_budget consta o ramo auto do arquivo fornecido.
- [api_lua.tsv](api_lua.tsv) lista as 114 entradas da tabela de integração da VM, com endereços de destino dentro da DLL.
- [servidor.ini](../referencia/servidor.ini) preserva as 30 chaves e os valores de referência com novos comentários.

- [importacoes.tsv](importacoes.tsv) e [exportacoes.tsv](exportacoes.tsv) listam as interfaces da DLL.
- [variaveis.tsv](variaveis.tsv) agrupa as referências aos nomes STARVEJIT por endereço.

## Como interpretar

O RVA é o endereço relativo à base da DLL. Some 0x180000000 para obter o endereço virtual preferencial mostrado nos operandos do objdump. Endereços da DLL do Windows não se aplicam diretamente ao executável ELF do Linux.

O objdump fez uma leitura linear da seção .text. Alinhamento e dados podem aparecer como instruções. As referências diretas vêm de operandos reconhecidos. Chamadas por ponteiros podem escapar à busca. A análise é estática. Os rótulos em português e o pseudocódigo são interpretações manuais, sem garantia de reproduzir o código original. As demais instruções da DLL permanecem disponíveis em Assembly. A presença de uma rotina ou de uma chave habilitada não garante que ela tenha sido executada.

A comparação pode ser reproduzida por quem já tiver uma cópia da DLL com o hash identificado abaixo. O GNU objdump aceita `objdump -d -z -M intel --no-show-raw-insn iphlpapi.dll` e `objdump -p iphlpapi.dll`. A análise foi estática. A amostra binária não faz parte da árvore atual. Seis comentários na listagem e os trechos correspondentes do leitor usam descrições entre colchetes para substituir nomes específicos da amostra.

## Identificação dos anexos por SHA-256

- iphlpapi.dll — 5989f2abb6ffe6ab5fcb477ce6add9ee9ea958ac03f57b1e6eb6bd383de9d0fa
- INI da amostra antes da revisão dos comentários — 4607da5523b9efe7b69a86c232319b6a396ef1450253b7cc029ea08ec6b92655
