/*
 * iphlpapi.dll  |  Leitura orientada do servidor dedicado de DST
 * Os textos entre colchetes em literais representam nomes omitidos.
 * Pseudocódigo em estilo C, reconstruído manualmente a partir do Assembly.
 * Parcial e não compilável. Nomes, tipos e funções auxiliares foram inferidos.
 * Alguns blocos distantes foram reunidos e tratamentos de erro abreviados.
 * @ indica um RVA hexadecimal da DLL. Procure o número sem @ em iphlpapi.asm.
 * Um endereço do Windows não identifica a função correspondente no Linux.
 */

/* 01. Entrada da DLL
 * O Windows carrega a DLL. A otimização depende do nome do processo. A resolução das exportações pode ocorrer separadamente.
 */
// @00A120  Entrada específica após a inicialização do runtime.
void ao_carregar() {
    ignorar_notificacoes_de_thread();
    nome = nome_do_executavel_atual();
    // @00A1BC  Comparação sem distinguir maiúsculas e minúsculas.
    if (!igual_sem_caixa(nome,
        "dontstarve_dedicated_server_nullrenderer_x64.exe"))
        return;

    // @00A200  Verifica o arquivo PE e o início do código.
    // @002F40  Há um caminho adiado e uma chamada direta na entrada.
    // @00A4F0  Chamada direta de configurar_servidor.
    iniciar_configuracao_no_momento_disponivel();
}

// @025381  Exemplo da primeira das 297 exportações.
// @001000  Resolução no primeiro uso, aqui simplificada.
funcao resolver_exportacao(int indice) {
    if (indice >= 297) return erro;
    if (cache[indice]) return cache[indice];
    sistema = carregar_do_diretorio_do_sistema("iphlpapi.dll");
    return guardar_endereco(indice, GetProcAddress(sistema, nomes[indice]));
}

/* 02. Interpretação do INI
 * Estas normalizações aparecem no código de leitura. Os valores efetivos podem mudar com o perfil e a seleção da VM.
 */
// @0031BC  Nome do INI montado a partir da pasta da biblioteca.
// @003904  Início das comparações das 30 chaves conhecidas.
void ler_configuracao() {
    cfg = ler_opcoes("[arquivo de configuração]");
    // @003C7E  Nível solicitado, antes de aplicar o perfil.
    cfg.libdeflate_level = limitar(cfg.libdeflate_level, 1, 12);
    // @003CF2  Margem de memória para o GC.
    cfg.gc_emergency_add_mb = limitar(cfg.gc_emergency_add_mb, 64, 2048);
    // @003D27  Zero desativa o resumo periódico.
    cfg.log_interval_ticks = max(0, cfg.log_interval_ticks);
    // @003D3A  O único valor especial é 60.
    cfg.sim_tick_rate = cfg.sim_tick_rate == 60 ? 60 : 30;
    // @003ECE  Em simulação a 30 Hz, zero mantém o controle do jogo.
    int n = cfg.net_tick_rate_30hz;
    cfg.net_tick_rate_30hz = n <= 0 ? 0 : (n >= 16 ? 30 : 15);
    // @003E74  Zero escolhe o limite automático.
    int ms = cfg.blackbox_threshold_ms;
    cfg.blackbox_threshold_ms = ms <= 0 ? 0 : limitar(ms, 5, 500);
    // @003E13  O texto "auto" corresponde ao sentinela -1.
    if (orcamento_automatico) cfg.replica_construct_budget = -1;
    // @003F4B  Lê os parâmetros do perfil escolhido.
    aplicar_perfil(cfg.hardware_tier);
}

/* 03. Escolha da máquina virtual
 * A DLL compara os dados da imagem do processo com perfis internos. A build do servidor é a identificada no registro embutido. O teste da VM é independente de vários outros módulos.
 */
// @003F5C  Seleção inicial pelo ambiente.
// @065D70  Validação interna. Apenas o ramo do servidor está resumido aqui.
bool tentar_vm_servidor() {
    opcao = ambiente("STARVEJIT_DST_DISABLE");
    if (opcao != ausente && opcao != "" && opcao != "0")
        return false;

    // @065E11  Lê campos PE e verifica o perfil do servidor.
    if (!imagem_PE_x64_valida()) return false;
    if (!corresponde_ao_perfil_servidor_765779()) return false;
    // @065E71  Confere rotinas auxiliares antes do laço.
    if (!rotinas_auxiliares_compativeis()) return false;
    // @065F3D  0x72 = 114 entradas da tabela interna.
    for (int i = 0; i < 114; ++i) {
        if (!inicio_confere(tabela[i])) return false;
    }
    // @066270  Um erro de instalação pode levar à reversão.
    if (!ativar_integracao_da_VM()) return false;
    // @066103  Marca sucesso. Certas otimizações posteriores são opcionais.
    vm_ativa = true;
    // @066329  Otimizações específicas para o servidor.
    avaliar_modulos_do_motor();
    return true;
}

/* 04. Seis opções desativadas
 * A camada inicial desliga estes seis caminhos quando a integração funciona e o início prossegue. O StarveJIT possui rotinas próprias. O resultado não implica que a função inteira desapareça do jogo.
 */
// @003F83  Resultado da tentativa de integrar o StarveJIT.
// @003F8A  O resultado fica em uma variável global.
void selecionar_modulos() {
    vm_ativa = tentar_vm_servidor();
    if (vm_ativa) {
        // @003F93  Primeiro par desativado.
        cfg.enable_spatial_zerocopy = false;
        // @003F9A
        cfg.enable_replica_fastpath = false;
    }

    // @003FA3  A inicialização pode terminar aqui em caso de erro.
    if (!preparar_codigo_do_servidor()) return;
    // @004191  Segunda verificação do resultado.
    if (vm_ativa) {
        // @0041A5
        cfg.enable_mimalloc = false;
        // @0041AC
        cfg.enable_adaptive_gc = false;
        // @0041B3
        cfg.enable_anti_stw_gc = false;
        // @0041BA
        cfg.enable_fast_dumper = false;
        usar_referencias_da_VM_embutida();
    } else {
        // @0043EF  Também há verificações de compatibilidade neste ramo.
        avaliar_modulos_da_camada_inicial();
    }
}

/* 05. Rotinas do motor do servidor
 * Os nomes vêm das mensagens internas do módulo. Os endereços abaixo apontam para trechos que mencionam as funções. A compatibilidade de cada otimização é avaliada separadamente.
 */
// @0518F0  Visão conceitual do conjunto de módulos do servidor.
void avaliar_modulos_do_motor() {
    // @051941  Um valor igual a "0" desliga este conjunto.
    if (ambiente("STARVEJIT_DST_ENGINE_OPT") == "0") return;

    // @052418  Física
    avaliar_se_compativel("PhysicsComponent::Deserialize");
    // @0526BF  Atualização da coleta de lixo
    avaliar_se_compativel("cSimulation::UpdateGC");
    // @0527E9  Cálculo de hashes de texto
    avaliar_se_compativel("Klei::StringHash");
    // @052A94  Localização de entidade por identificador
    avaliar_se_compativel("cEntityManager::GetEntityByGUID");
    // @052DF9  Consulta ao índice espacial
    avaliar_se_compativel("SpatialHash::QueryCached");
    // @053663  Busca de entidades
    avaliar_se_compativel("SimProxy::FindEntities");
    // @053F90  Carregamento de Lua
    avaliar_se_compativel("kleiloadlua");
    // @05627F  Visibilidade de réplicas
    avaliar_se_compativel("RM3::SetVisibilityMask");
    // @056A2F  Serialização das entidades
    avaliar_se_compativel("cEntity::Serialize");
}

/* 06. Perfil e temporizadores
 * Valores observados na seleção de perfil. São parâmetros iniciais. Limites explícitos e verificações posteriores podem modificar o resultado.
 */
// @00F990  Seleção do perfil. Trechos de três ramos.
void aplicar_perfil(int perfil) {
    switch (perfil) {
        // @00FAA8
        case LOW:       replicas = 64;  break;
        // @00FA06
        case UNLEASHED: replicas = 128; break;
        // @00FB43
        case BALANCED:
            replicas = 96;
            prioridade = ABOVE_NORMAL_PRIORITY_CLASS;
            gc_alvo_ms = 28.0;
            gc_maximo_ms = 4.0;
            // @00FB95  O valor do perfil é 0,35 ms. O INI enviado pede 0,4.
            gc_minimo_ms = 0.35;
            nivel_compressao = 5;
            break;
    }
    // @00FD11  Há outras fontes de configuração antes desta verificação.
    considerar_orcamento_explicito();
    // @00FDE7  Ajusta prioridade segundo o perfil.
    SetPriorityClass(processo_atual, prioridade);
    // @00FE26  O pedido é condicional. O caminho inverso libera o timer.
    if (cfg.enable_timer_boost && perfil_pede_timer && !timer_ativo)
        timeBeginPeriod(1);
}

/* 07. Coleta de lixo
 * Dois caminhos distintos. Um controlador usa a carga do tick. A interface do StarveJIT recebe o orçamento do jogo e o consome num passo compatível.
 */
// @010E30  Caminho da camada inicial, resumido.
void atualizar_gc_original() {
    if (!cfg.enable_adaptive_gc || !estado_compativel())
        return chamar_rotina_original();
    // @010F76  Chamada do cálculo. A fórmula inclui memória e carga.
    // @01DEF0  Rotina de cálculo do orçamento.
    plano = calcular_orcamento(estado_gc, perfil, tempo_tick, memoria);
    executar_etapa_de_gc(plano);
}

// @066A80  Implementação associada a lua_set_gc_time_budget.
void guardar_orcamento(float tempo) {
    ultimo_orcamento = tempo;
    pendente = true;
}

// @0669C0  Parte da implementação associada a lua_gc.
int gc_da_vm(estado, int comando, int dado) {
    if (comando == 8) {
        configurar_modo_de_gc(estado, dado != 0);
        return 0;
    }
    // @0669EE  Comando 5 corresponde a LUA_GCSTEP.
    if (comando == 5 && dado == 0 && pendente) {
        pendente = false;
        return passo_com_tempo(estado, ultimo_orcamento);
    }
    // @066A1D  Tratamento especial limitado a um ponto de chamada.
    if (comando == 2 && chamada_conhecida() &&
        tratar_coleta_completa(estado, ultimo_orcamento)) return 0;
    return gc_normal_da_vm(estado, comando, dado);
}

/* 08. Tick, rede e métricas
 * O servidor mede o tempo em contagens de alta resolução e converte para microssegundos. O alvo de rede depende dos objetos disponíveis e do estado da partida.
 */
// @010620  Resumo de decisões tomadas dentro da atualização.
void atualizar_tick() {
    // @01066C  Uma vez, se a opção estiver ativa.
    if (primeira_vez && cfg.enable_http_metrics)
        iniciar_thread_de_metricas();
    // @010744  Tentativas de ajustar a rede em tempo de execução.
    if (sim_hz == 60 && precisa_ajustar())
        tentar_rede(60);
    else if (sim_hz == 30 && cfg.net_tick_rate_30hz == 30 &&
             rede_disponivel() && precisa_ajustar())
        tentar_rede(30);

    tempo_us = medir_atualizacao_do_jogo();
    // @0108D3  Constantes em microssegundos.
    int previsto = sim_hz == 60 ? 16667 : 33333;
    // @010A9B  Usa o limite configurado ou o orçamento do tick.
    int limite = cfg.blackbox_threshold_ms > 0
        ? 1000 * cfg.blackbox_threshold_ms : previsto;
    // @010ADF  A comparação é estrita.
    if (cfg.enable_blackbox && tempo_us > limite)
        registrar_pico(tempo_us, previsto);
    // @010D9A  No INI fornecido o intervalo é 300 ticks.
    int n = cfg.log_interval_ticks;
    if (cfg.enable_profiler && n > 0 && sequencia % n == 0)
        preparar_resumo();
}

// @013F84  Endereço local da interface de métricas.
void abrir_metricas() {
    bind(socket_tcp, ipv4("127.0.0.1", cfg.http_port));
    // @013FB9  A abertura depende do resultado de bind.
}

/* 09. Chamadas de rede
 * O classificador distingue RPC, ModRPC, ClientRPC, ClientModRPC, ShardRPC e ShardModRPC. A prioridade e o sinal de envio imediato são decisões separadas.
 */
// @012BA0  Resumo do fluxo. As regras individuais não estão transcritas.
void tratar_rpc(pacote, envio) {
    // @022EF0  Testes do identificador e dos dados de entrada.
    if (cfg.enable_input_micro_flush && entrada_urgente(pacote))
        solicitar_sinal_se_nao_houver_um_pendente();
    // @022FE0  Seleciona parâmetros de envio de acordo com o pacote.
    if (cfg.enable_rpc_qos)
        envio = aplicar_politica_rpc(pacote, envio);
    // @012D7F  Primeiro ocorre a chamada à rotina de envio.
    enviar_pela_rotina_original(pacote, envio);
    // @012D9E  O evento pode acordar o processamento da rede.
    if (deve_sinalizar && cfg.enable_input_micro_flush && evento_valido)
        SetEvent(evento);
}

/* 10. Busca de caminho
 * Reconstrução conceitual do padrão de busca. Os cálculos de índices do heap e a mistura de bits estão no Assembly. Os tipos de nó, os custos e os critérios de desempate são inferidos.
 */
// @0116B0  Preparação da busca e verificação de compatibilidade.
// @011870  Medição da etapa e caminho alternativo.
resultado passo_de_busca(contexto) {
    if (!cfg.enable_fast_astar || !contexto_suportado(contexto))
        return passo_original(contexto);
    // @01F950  Expansão de candidatos.
    atual = extrair_menor(heap);
    para_cada_vizinho(atual, vizinho) {
        // @01FB44  Mistura de bits para localizar um registro.
        anterior = buscar_por_chave(vizinho);
        if (candidato_melhor(vizinho, anterior)) {
            // @01F3F0  Inserção ou atualização da prioridade.
            incluir_ou_atualizar(heap, vizinho);
        }
    }
    return estado_da_busca();
}

// @01FDD0  Índices de filhos compatíveis com um heap binário.
int filho_esquerdo(int i) { return 2 * i + 1; }

/* 11. Gravação de saves
 * O caminho observado escreve um temporário antes de substituir o destino. A opção enable_async_save, por si só, não demonstra que toda a escrita rode em uma thread separada.
 */
// @012AC0  Associa um buffer à thread durante a chamada do jogo.
// @015E60  Interceptação de abertura. Outras condições foram omitidas.
void avaliar_gravacao(caminho, modo) {
    if (!buffer_marcado || modo != L"wb") return caminho_comum();
    // @015F12  Desvia arquivos .zip deste caminho específico.
    if (termina_em_zip(caminho)) return caminho_comum();
    if (!destino_e_buffer_validos()) return caminho_comum();
    // @0217A0  Coordena gravações para o destino.
    coordenar_gravacao(caminho, buffer);
}

// @021A70  Fluxo principal, omitindo retornos e tentativas adicionais.
bool salvar(caminho, dados) {
    temp = criar_nome_temporario(caminho, "[sufixo temporário]", processo, thread);
    // @021C7D
    arquivo = abrir_temporario(temp);
    if (!arquivo_valido(arquivo)) return false;
    // @021CA3  O laço trata escritas parciais.
    if (!escrever_todos_os_blocos(arquivo, dados) ||
        !FlushFileBuffers(arquivo)) {
        fechar_e_descartar_temporario();
        return false;
    }
    // @021D20
    CloseHandle(arquivo);
    // @021D8E  Algumas falhas transitórias dão origem a novas tentativas.
    return tentar_MoveFileExW(temp, caminho,
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}

/* 12. Relatórios opcionais
 * Há um caminho para iniciar um programa auxiliar. Ele exige ativação e a presença do executável. Os anexos não incluem esse programa e não permitem determinar seu comportamento.
 */
// @066AA0  Primeira criação de estado da VM, caminho parcial.
// @066C6A  A variável de ambiente tem precedência sobre o marcador.
void avaliar_relatorios() {
    opcao = ambiente("STARVEJIT_REPORTS");
    if (opcao == ausente) {
        // @066CDA
        ativo = existe_em_LOCALAPPDATA("StarveJIT/reporting.enabled");
    } else {
        ativo = (opcao == "1");
    }
    if (!ativo) return;
    // @066D5E  O caminho é construído a partir da pasta do executável.
    programa = localizar("StarveJIT/StarveJITReporter.exe");
    if (!existe(programa)) return;
    // @06712F  A execução é condicional e pode falhar.
    tentar_iniciar_auxiliar(programa, pid, caminho_do_log);
}
