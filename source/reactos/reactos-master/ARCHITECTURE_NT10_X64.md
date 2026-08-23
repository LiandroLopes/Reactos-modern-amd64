<!-- Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. -->

# Arquitetura ReactOS NT 10.0 / AMD64

**Status do documento:** release candidate técnico. **Compatibilidade exposta:** NT 10.0, com build configurável para Windows 10 19045 ou Windows 11 22621. **Arquitetura de compilação desta entrega:** AMD64 (`x86_64-w64-mingw32`).

> Este documento descreve contratos implementados, boundaries defensivos e scaffolds opt-in. A presença de uma API, estrutura ou driver compilável não significa que um backend de hardware incompleto esteja habilitado no caminho de boot.

## 1. Política de compatibilidade NT 10.0

A compatibilidade de versão está centralizada em `sdk/include/reactos/nt10compat.h`. O contrato separa a versão apresentada a consumidores NT da versão do produto ReactOS e aceita os builds `19045` e `22621` por meio de `REACTOS_NT_COMPAT_BUILD`. A ISO desta entrega usa `19045`, correspondente ao Windows 10 22H2.

| Símbolo | Valor no release | Finalidade |
|---|---:|---|
| `ROS_NT10_COMPAT_MAJOR_VERSION` | `10` | Major version exposta a consumidores NT |
| `ROS_NT10_COMPAT_MINOR_VERSION` | `0` | Minor version exposta a consumidores NT |
| `ROS_NT10_COMPAT_WIN10_BUILD` | `19045` | Perfil Windows 10 selecionável |
| `ROS_NT10_COMPAT_WIN11_BUILD` | `22621` | Perfil Windows 11 selecionável |
| `REACTOS_NT_COMPAT_BUILD` | `19045` nesta ISO | Build efetivamente usado pelo pacote |

`RtlGetVersion`, PEB, `SharedUserData` e as informações de versão do registro devem consumir essa política. O contrato não promete compatibilidade binária integral com Windows 10/11; ele fornece uma superfície de identificação coerente para instaladores e aplicativos que façam verificações de versão.

## 2. Modelo AMD64 e PFN de 64 bits

O caminho AMD64 deve preservar endereços físicos, ponteiros e tamanhos de objetos sem conversões implícitas para `ULONG`. O gerenciamento de páginas usa tipos derivados de ponteiro e estruturas de PFN compatíveis com endereços físicos de 64 bits. O código de boot e MM deve manter a seguinte separação:

| Camada | Representação recomendada | Regra de segurança |
|---|---|---|
| Endereço virtual | `PVOID`, `ULONG_PTR`, `SIZE_T` | Nunca serializar ou armazenar em `ULONG` |
| Endereço físico | `PHYSICAL_ADDRESS`, `PFN_NUMBER`/tipo equivalente | Preservar todos os bits até a interface de hardware |
| Tamanho de buffer | `SIZE_T` | Validar soma e arredondamento antes de calcular fim |
| Contadores de I/O e memória | `ULONGLONG` ou tipo nativo do contrato | Não truncar valores acima de 4 GiB |
| Índices de página | Tipo inteiro dimensionado ao modelo do MM | Converter para `ULONG` somente quando o contrato exigir e após validação |

O cálculo de fim de uma região deve detectar wraparound antes de comparar com limites. As rotinas que recebem endereços de usuário devem validar alinhamento, comprimento e limite superior antes de acessar memória. A disciplina de cópia entre processos em `ntoskrnl/mm/ARM3/virtual.c` agora possui janelas locais STAC/CLAC quando o bit SMAP está efetivamente ativo.

A inicialização ainda precisa preservar a ordem de boot: descoberta de memória, criação das tabelas de página, estabelecimento do espaço de endereço do kernel e somente depois ativação de proteções de CPU que dependam de todos os caminhos de acesso estarem cobertos.

## 3. PCIe, ACPI e ECAM

Host bridges PCI Express são enumerados como `PNP0A08` quando descritos por ACPI. A tabela MCFG fornece as bases do espaço de configuração ECAM para segmentos disponíveis no boot; a base indicada corresponde ao bus 0, e a fórmula de acesso deve incluir segmento, bus, device, function e registrador dentro de limites validados. O sistema também deve considerar `_CBA` para host bridges hot-plug quando essa informação estiver disponível.

A documentação pública do kernel Linux registra que a especificação PCIe exige ECAM na ausência de uma interface de firmware específica e que MCFG comunica as bases do espaço ECAM [1]. A especificação ACPI define `_ADR`, `_HID`, `_CRS` e os demais objetos que relacionam dispositivos e recursos [2]. As especificações normativas de PCI Express e PCI Firmware devem ser consultadas na fonte PCI-SIG [3].

O boundary ReactOS deve aplicar estas regras:

1. Validar assinatura, comprimento, checksum quando aplicável, segmento e intervalo de buses da MCFG antes de registrar uma janela ECAM.
2. Calcular o endereço com aritmética de 64 bits e detectar overflow antes de fazer o mapeamento MMIO.
3. Reservar a janela ECAM como recurso consumido pelo host bridge; não tratá-la como memória RAM disponível.
4. Recusar ou manter em modo legado uma entrada que tenha base desalinhada, bus range invertido ou intervalo fora do espaço físico suportado.
5. Não transformar a simples presença de MCFG em autorização para programar MSI/MSI-X, BARs ou registradores de dispositivos.

A enumeração PCIx deste release já percorre capacidades MSI e MSI-X e captura offsets, tabela, BAR e tamanho da tabela. A programação e a entrega de mensagens continuam adiadas até que exista uma implementação validada de LAPIC/IOAPIC e do árbitro de vetores.

## 4. Hardening de CPU e memória

O caminho AMD64 detecta NX, SMEP e SMAP por CPUID. NX/DEP é tratado como proteção de não execução e deve permanecer coerente com as permissões das tabelas de página. SMEP é habilitado condicionalmente quando o recurso é anunciado e a política de inicialização permite. SMAP permanece uma política incremental: a CPU pode anunciar o recurso sem que o kernel habilite globalmente `CR4.SMAP`.

A razão é operacional. Com SMAP global ativo, cada acesso supervisor a memória de usuário precisa ocorrer dentro de uma janela STAC/CLAC, inclusive cópias, probes, MDLs e rotinas de exceção. `ProbeForWrite` já utiliza uma janela exception-safe. Os caminhos `MiDoMappedCopy` e `MiDoPoolCopy` também foram cercados localmente. A cobertura não é declarada completa, portanto a ativação global continua bloqueada.

O pool de debug preenche blocos liberados com `0xDD` para tornar padrões de use-after-free observáveis. Isso é uma técnica de diagnóstico e não substitui validação de tamanho, ownership, lifetime ou locking.

## 5. Boundaries de segurança do kernel

As interfaces `PsSetCreateProcessNotifyRoutineEx`, `ObRegisterCallbacks`, `ObUnRegisterCallbacks` e `ObGetFilterVersion` possuem contratos estruturais e retornos explícitos. `fltmgr.sys` valida registros de filtros antes de aceitar operações; `ci.sys` valida a estrutura básica de imagens PE32+ AMD64 sem fingir verificar uma cadeia de assinatura completa.

Os callbacks são boundaries de compatibilidade para componentes que precisam localizar a interface. Eles não devem ser descritos como um sistema completo de antivírus, integridade criptográfica de drivers ou anti-cheat. A regra desta árvore é não retornar `STATUS_SUCCESS` como fallback universal quando o backend real está ausente.

## 6. Armazenamento e NVMe

`drivers/storage/port/nvme/nvme.c` é um miniport StorPort discovery-only. Ele identifica controladores pela classe PCI, preserva BARs de 64 bits e valida que o recurso seja MMIO. O caminho experimental permanece desativado por padrão.

A máquina de estados planejada para implementação futura é:

| Estado | Ação permitida | Estado do release |
|---|---|---|
| `Discovered` | Ler identificação PCI e BAR | Implementado |
| `RegistersMapped` | Mapear janela MMIO sem escrever comandos | Boundary futuro |
| `AdminQueueReady` | Alocar ASQ/ACQ DMA e validar alinhamento | Não implementado |
| `ControllerEnabled` | Programar AQA/ASQ/ACQ e CC, aguardar CSTS.RDY | Não habilitado |
| `IoQueuesReady` | Criar filas I/O e controlar doorbells | Não implementado |
| `Operational` | Traduzir SRB para comandos NVMe e concluir requests | Não implementado |
| `Failed` | Desabilitar o caminho e devolver erro explícito | Requisito de segurança |

Não se deve habilitar o driver real apenas porque o controlador foi descoberto. DMA contíguo, coerência de cache, timeouts, reset, interrupções, namespaces, flush, barriers e tradução SRB→NVMe precisam de testes em QEMU e hardware real.

## 7. USB 3.x/xHCI

`xhci.sys` é um scaffold opt-in. O caminho padrão continua usando o stack USB existente enquanto não houver implementação validada de rings, TRBs, event rings, interrupções e recuperação de erro. O mesmo princípio vale para Bluetooth sobre USB: BTHUSB/BTHPORT/BTHENUM e o perfil HID são boundaries estruturais, não uma garantia de funcionamento com qualquer controlador.

## 8. Rede dual-stack e WLAN

A camada Winsock inclui parsing IPv6 e resolução AF_INET6; o glue LwIP é compilado com IPv6; `tcpip.sys` possui o boundary dual-stack; `wlanapi.dll` e `wlansvc.exe` expõem contratos mínimos com retornos de não implementação explícitos quando a operação requer backend WLAN. A presença das interfaces não implica WPA3, offload NDIS 6.x ou firmware Wi-Fi completo.

## 9. Gráficos e runtimes

`dxgkrnl.sys`, `d2d1.dll`, `dwrite.dll`, `d3d11.dll`, `d3d12.dll` e `vulkan-1.dll` fornecem boundaries ABI e retornos explícitos como `E_NOTIMPL`, `DXGI_ERROR_UNSUPPORTED` ou `VK_ERROR_INCOMPATIBLE_DRIVER` quando não há backend de aceleração. Isso mantém aplicativos capazes de detectar ausência de capacidade sem receber sucesso falso.

A evolução para WDDM exigirá, no mínimo, gerenciamento de alocações de vídeo, contextos, sincronização, preempção, reset de GPU, adaptação ao driver de display e integração com o compositor. Direct2D/DirectWrite exigem um backend de renderização e shaping de texto; os stubs atuais não devem ser anunciados como aceleração de hardware.

## 10. Interrupções MSI/MSI-X e SMP

A enumeração PCI captura metadados de MSI/MSI-X, mas `IoConnectInterruptEx(CONNECT_MESSAGE_BASED)` continua retornando `STATUS_NOT_SUPPORTED`. Essa é uma decisão deliberada: alocar um vetor sem entregar mensagens pelo APIC seria um falso sucesso e poderia deixar dispositivos sem conclusão de I/O.

SMP AMD64 também não foi promovido nesta entrega. O trabalho necessário inclui INIT-SIPI-SIPI, identidade de APICs, KPCR/KPRCB por CPU, inicialização de stacks e tabelas, locks do PRCB, scheduler, DPCs, IPI e desligamento. Sem smoke tests multi-CPU, o caminho conservador é manter o estado atual e documentar o bloqueio.

## 11. Guia de compilação rápida

A compilação deve ser feita fora da árvore-fonte, com a arquitetura AMD64 e o perfil NT10 selecionado. Um exemplo mínimo é:

```sh
cd /caminho/para/reactos
mkdir -p build-reactos-nt10-amd64
cd build-reactos-nt10-amd64
cmake -G Ninja \
  -DARCH=amd64 \
  -DREACTOS_NT_COMPAT_BUILD=19045 \
  -DDLL_EXPORT_VERSION=0xA00 \
  -DSTACK_PROTECTOR=OFF \
  -DSYSCALL_STACK_PROTECTOR=ON \
  ../reactos
ninja bootcd
sha256sum output-i386/bootcd.iso
```

Os nomes exatos do diretório de saída podem variar conforme o gerador e a configuração local. Para uma compilação incremental, use `ninja ntoskrnl ntkrnlmp taskmgr dxdiag msinfo32` antes de `ninja bootcd`. O script `run_qemu_test.sh` deste release verifica se `qemu-system-x86_64` existe, recebe a ISO explicitamente e não mascara a ausência do emulador.

## 12. Critérios de aceitação do release

| Verificação | Critério |
|---|---|
| Build AMD64 | `ntoskrnl.exe` e `ntkrnlmp.exe` compilam e linkam |
| Utilitários | `taskmgr.exe`, `dxdiag.exe` e `msinfo32.exe` compilam |
| Segurança | NX/SMEP são reportados de forma observável; SMAP global não é afirmado sem cobertura |
| NVMe | Descoberta permanece opt-in/discovery-only |
| MSI/MSI-X | Metadados podem ser enumerados; entrega não é simulada |
| ISO | `bootcd.iso` existe, tem tamanho/hash registrados e passa validações de arquivo |
| Reprodutibilidade | Patch, logs, manifesto e script são entregues junto com a documentação |

## Referências

[1]: https://docs.kernel.org/PCI/acpi-info.html "Linux Kernel Documentation — ACPI considerations for PCI host bridges"

[2]: https://uefi.org/specs/ACPI/6.6/06_Device_Configuration.html "UEFI Forum — ACPI Specification 6.6, Device Configuration"

[3]: https://pcisig.com/specifications "PCI-SIG — Specifications"
