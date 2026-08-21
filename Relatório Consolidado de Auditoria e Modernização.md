# Relatório Consolidado de Auditoria e Modernização
## ReactOS NT 10.0 / AMD64 — da primeira atualização à Release 3.1

**Autor e mantenedor das contribuições:** Liandro Lopes <anjoleandrolopes@gmail.com>  
**Projeto:** ReactOS com identidade de compatibilidade NT 10.0 / Build 19045  
**Período consolidado:** 19 a 21 de agosto de 2026  
**Árvore principal:** `/home/ubuntu/work/reactos-audit/reactos-zip/reactos-master`  
**Build AMD64 principal:** `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64`

> **Resumo executivo.** O trabalho foi executado de forma incremental, com auditoria, alteração cirúrgica, compilação e validação antes do avanço ao módulo seguinte. O resultado é uma base AMD64/NT10 compilável, com hardening de CPU e memória, compatibilidade de versão, contratos para hardware moderno, telemetria, unwind AMD64, boundaries gráficos, filesystems/energia/HID-I2C e uma última rodada de hardening estrutural de segurança. A evidência final comprova build, linkedição, empacotamento e inspeção estática. Ela **não comprova runtime em QEMU, firmware ou hardware físico**, porque o binário `qemu-system-x86_64` não estava disponível no ambiente.

## 1. Critérios de execução e política técnica

A execução seguiu a ordem solicitada: primeiro o mapeamento e a estabilização do kernel, depois as camadas de hardware e drivers, em seguida rede e conectividade, gráficos e runtimes, e por último os módulos de telemetria, unwind, filesystems, energia e hardening de segurança. Cada arquivo alterado deveria manter os créditos históricos upstream e registrar a contribuição de Liandro Lopes quando pertencente ao escopo de uma release.

A principal regra de segurança foi não converter scaffolds em suporte operacional por mera presença de um binário. Um driver compilável não foi tratado como driver funcional; uma enumeração de capability não foi tratada como programação de hardware; e um parser estrutural de PE não foi tratado como autenticação criptográfica. Do mesmo modo, não foram usados `STATUS_SUCCESS` ou `ERROR_SUCCESS` como fallback universal para recursos ausentes.

| Regra | Aplicação efetiva |
|---|---|
| Execução modular | Cada release foi dividida em módulos e compilada antes do avanço. |
| Retornos honestos | Falhas e backends ausentes permanecem `STATUS_NOT_SUPPORTED`, `STATUS_NOT_IMPLEMENTED`, `ERROR_CALL_NOT_IMPLEMENTED` ou erro específico. |
| Não promoção de hardware incompleto | NVMe, xHCI/UASP, uACPI, WLAN, Bluetooth, WDDM, exFAT e HID-I2C permaneceram opt-in ou boundary quando não havia backend seguro. |
| Autoria | Os arquivos modificados nas auditorias finais foram verificados por script; as rodadas finais registraram `MISSING_AUTHOR_COUNT=0`. |
| Validação | Build e inspeção estática foram executados; runtime QEMU foi reportado como `NOT_RUN`, nunca como PASS. |

## 2. Ponto de partida: diagnóstico AMD64 e mapeamento inicial

A primeira etapa foi uma varredura da árvore `ntoskrnl`, `hal`, `boot` e `drivers`, com foco em inicialização AMD64, tabelas de páginas, gerenciamento de PFN, tratamento de exceções, barramentos PCI/ACPI e drivers modernos. O diagnóstico identificou riscos de truncamento de ponteiros, limites insuficientes em caminhos de boot e memória, implementação incompleta de SMP AMD64, ausência de backends de NVMe/xHCI modernos, ativação não segura do uACPI e suporte parcial a MSI/MSI-X, rede, Bluetooth e gráficos modernos.

O relatório inicial separou os problemas em três classes: falhas que impediam ou ameaçavam a compilação AMD64; caminhos de boot e memória que exigiam correção antes de qualquer driver moderno; e recursos que deveriam ser tratados como contratos ou scaffolds até que houvesse backend e teste de runtime. Essa classificação permaneceu como base das releases seguintes e evitou a promoção artificial de funcionalidades. [1] [2]

## 3. Release 1.0 — base NT10/AMD64, boot, memória e hardware

A primeira grande atualização consolidou o caminho AMD64 cruzado e a identidade NT 10.0. Foram compilados `ntoskrnl.exe`, `ntkrnlmp.exe` e componentes do HAL, com correções de tipos e aritmética de 64 bits em boot, memória e hardware. O contrato central `sdk/include/reactos/nt10compat.h` passou a concentrar a compatibilidade NT 10.0, com referência principal ao Build 19045 e opção preparada para a família Build 22621.

Na camada de segurança, o kernel passou a habilitar DEP/NX de acordo com a capacidade real de `EFER.NXE` e SMEP conforme CPUID. O suporte a SMAP foi tratado de modo condicional, com janelas locais `STAC/CLAC` em caminhos de acesso a memória de usuário, sem habilitação global enquanto todos os probes não possuíssem disciplina exception-safe uniforme. Foram estruturados callbacks de processo e objeto, `fltmgr.sys` e `ci.sys` como boundaries defensivos.

Na camada de hardware, foram criados contratos e scaffolds para NVMe, xHCI USB 3.x, StorPort, PCIe ECAM via ACPI MCFG, rede dual-stack, WLAN, Bluetooth, Schannel, Direct2D, DirectWrite, D3D e Vulkan. A entrega preservou os caminhos legados quando a implementação moderna ainda não podia ser verificada.

| Resultado histórico da Release 1.0 | Registro |
|---|---|
| Kernel | `ntoskrnl.exe`, `ntkrnlmp.exe` e HAL AMD64 compiláveis. |
| Compatibilidade | NT 10.0 centralizado; default Build 19045. |
| Hardening | NX/DEP condicional, SMEP condicional e janelas locais STAC/CLAC. |
| Hardware | Scaffolds NVMe, xHCI, StorPort e ECAM; MSI/MSI-X somente em descoberta posterior. |
| Usuário/rede/gráficos | Boundaries para IPv6, WLAN, Bluetooth, Schannel, D2D/DWrite/D3D/Vulkan. |
| ISO histórica | `bootcd.iso`, 312.475.648 bytes; SHA-256 `cc099357d50ba0be455e6558c983a9f9985a94a839bd7d4ebbc2851ab2c5a93a`. |

## 4. Release 2.0 — utilitários NT10, diagnóstico e pipeline público

A Release 2.0 concentrou-se no acabamento de modo usuário e na preparação de uma entrega pública reproduzível. O Task Manager recebeu contadores de memória em `ULONGLONG` e colunas de I/O de armazenamento. O `msinfo32` passou a reportar NT10/AMD64, DEP e SMEP. O `dxdiag` recebeu relatório compatível com NT 10.0/Build 19045, AMD64, DEP/NX e SMEP baseado em CPUID.

Também foi criado `ARCHITECTURE_NT10_X64.md`, documentando PFN de 64 bits, hardening, ECAM, scaffolds de hardware e instruções de build. O script `run_qemu_test.sh` passou a organizar testes de boot, NVMe e xHCI com estados `PASS`, `FAIL` e `NOT_RUN`, preservando a distinção entre teste não executado e falha observada. O patch consolidado `reactos-nt10-amd64-release.patch` reuniu as alterações da linha NT10/AMD64.

A compatibilidade de versão não substituiu a identidade interna ReactOS: a política foi centralizada para expor a família NT10 em PEB, `KUSER_SHARED_DATA`, registro e `RtlGetVersion`, mantendo os créditos e a identidade histórica do projeto onde necessário. Fallbacks de ETW/WDF e energia foram mantidos explícitos, sem falsos sucessos.

## 5. Release 2.1 — harness e drivers modernos em modo seguro

A Release 2.1 estabeleceu um processo mais rigoroso de validação. O **Módulo 0** criou o harness QEMU e a matriz estática de validação. O script passou a emitir estados objetivos e a declarar `NOT_RUN` quando QEMU não está instalado. Essa regra foi mantida em todas as releases posteriores.

O **Módulo 1, NVMe Admin controlado**, criou máquina de estados, layouts de ASQ/ACQ, validações de alinhamento e overflow e uma sequência Admin Identify controlada sob opção `REACTOS_NVME_ENABLE_EXPERIMENTAL=OFF`. O I/O real, DMA, PRP/SGL, filas de I/O, Read/Write/Flush e recuperação sob reset não foram forçados na ISO padrão.

O **Módulo 2, xHCI**, adicionou parser de capability registers, contratos de TRB e rings e opção `REACTOS_XHCI_ENABLE_EXPERIMENTAL=OFF`. Não houve promessa de host controller completo, Event Ring/ERST, endpoints, UASP ou HID funcional.

O **Módulo 3, UEFI GOP**, corrigiu `BufferSize` e deltas para `ULONGLONG`, validou overflow e removeu truncamento `(ULONG)FrameBufferSize` no caminho Apple GOP. O **Módulo 4, CRT/TLS/rede**, corrigiu o resolver dual-stack do WS2_32 com handle inicializado, buffers validados e cópia bounded. O **Módulo 5, HDAudio**, limitou streams, validou codec address, contagem de verbos e buffers. O incremento gráfico adicional criou `softgfx.c`/`softgfx.h`, um rasterizador CPU bounded para clear e fill-rect no D2D1.

| Módulo 2.1 | Entrega real | Estado |
|---|---|---|
| 0 — Harness | Script QEMU e matriz estática | PASS de preparação; runtime depende de QEMU. |
| 1 — NVMe | Admin Identify opt-in e contratos de filas | Compilável; I/O real não promovido. |
| 2 — xHCI | Capabilities e rings/TRBs | Compilável; host stack não completa. |
| 3 — GOP | Tamanhos e deltas 64-bit | Hardening aplicado. |
| 4 — CRT/TLS/rede | Resolver dual-stack bounded | Hardening aplicado. |
| 5 — HDAudio | Bounds de streams/codecs/verbos | Hardening aplicado. |
| Gráfico | Rasterizador CPU mínimo | Boundary funcional limitado, sem GPU. |

## 6. Consolidação intermediária: rede, Bluetooth, gráficos e WDDM

A execução das fases de drivers modernos preservou uma política de ABI mínima. A camada TCP/IP/WS2_32 recebeu caminhos AF_INET6 e parsing de literais IPv6, mas DNS AAAA, rotas/gateways IPv6 completos, NBL/NET_BUFFER integral e offloads de hardware não foram declarados completos. WLANAPI/WLANSVC mantiveram APIs e boundaries que retornam não implementação quando não há backend WLAN.

No Bluetooth, `fbtusb.sys` permaneceu a base legada de transporte HCI USB, enquanto BTHPORT, BTHENUM, BTHHID e `bluetoothapis.dll` foram tratados como contratos. Não foram criados PDOs falsos, pareamentos inventados, canais L2CAP/SDP incompletos ou eventos HID sintéticos.

No vídeo, `dxgkrnl.sys`, D2D1, DirectWrite, D3D11, D3D12 e `vulkan-1.dll` foram mantidos como surfaces ABI e boundaries. O build não demonstrou WDDM completo, scheduler de GPU, VRAM, composição, DXVK/VKD3D, ICD Vulkan, factories COM ou devices reais. A presença de uma DLL na ISO foi registrada como integração de build, não como compatibilidade completa com Chromium, Firefox ou Office. [3]

## 7. Hardening estrutural anterior à Release 2.2

Antes da Release 2.2, a Fase 9 consolidou o hardening AMD64 de syscalls, NX/DEP e pool. `X86_CR4_SMEP` e `X86_CR4_SMAP` foram definidos; SMEP passou a ser habilitado somente quando CPUID anuncia `KF_SMEP`; NXE passou a depender de `KF_NX_BIT`; e a política publicada em `SharedUserData` deixou de forçar capacidades inexistentes.

O dispatcher AMD64 passou a rejeitar `RSP` fora da faixa de usuário em vez de truncá-lo, validando o intervalo completo de argumentos de stack com aritmética de 64 bits antes da cópia. O pool passou a preencher blocos liberados com `0xDD` em builds `DBG`, incluindo caminhos de lookaside, coalescência e big pages. NUMA multi-node, SMP AMD64 completo e filas lock-free de DPC/IRP não foram implementados por falta de estruturas e testes suficientes. [4] [5]

Também foram preservados ECAM/MCFG opcional, fallback PCI legado e descoberta de capabilities MSI/MSI-X sem confundir detecção com programação de vetores. O uACPI não foi ativado no boot porque OSL, PnP, IRQ, PCI, MMIO, locks e primitivas de runtime ainda continham lacunas.

## 8. Release 2.2 — DbgHelp/PDB, Perflib e SEH/unwind AMD64

A Release 2.2 corrigiu uma inconsistência de execução do plano e foi concluída módulo por módulo. O **Módulo 1, DbgHelp/PDB**, endureceu o parser CodeView/PDB 7.0 no cabeçalho `RSDS`, propagando `SizeOfData` para `msc_dbg.root_size` e validando assinatura, GUID e tamanho antes de ler o bloco. A resolução remota via `symsrv`, a pesquisa em servidor de símbolos e a ligação simbólica plena do KD64 permaneceram boundaries.

O **Módulo 2, Perflib/telemetria**, não inventou um servidor de registro nem contadores. O provider do kernel em `ntoskrnl/ex/perf.c` usa fontes reais de PRCB, I/O manager e pool. O adapter de modo usuário em `kernelbase/wine/perflib.c` consulta `SystemBasicInformation`, `SystemPerformanceInformation`, `SystemProcessorPerformanceInformation` e `SystemHandleInformation`, calcula CPU por delta real entre amostras e serializa pool, páginas, I/O, handles e valores por CPU com bounds. A primeira amostra de CPU retorna zero por não possuir intervalo anterior. Handles são contados por contrato de tamanho mínimo, aceitando apenas o `STATUS_INFO_LENGTH_MISMATCH` conhecido depois de o kernel produzir a contagem.

O **Módulo 3, SEH/unwind AMD64**, endureceu a construção do frame de exceção em modo usuário, validando contexto, canonicalidade, faixa de usuário, underflow e espaço disponível, com retry único controlado para `STATUS_STACK_OVERFLOW`. A RTL valida versão de `UNWIND_INFO`, slots, opcodes reservados, `UWOP_ALLOC_LARGE`, machine frame, leaf return address e overflow. O algoritmo de unwind não foi reescrito. `RtlpGetExceptionAddress` permanece boundary quando não existe `EXCEPTION_RECORD` ativo.

| Item da Release 2.2 | Resultado final |
|---|---|
| Build | `ninja -j2 bootcd`, etapa final `[1526/1526]`. |
| ISO | 312.475.648 bytes; SHA-256 `13a6a7d8cf771b499c89076a7ce575a0572e2ba8aefaad311665c3d7e3e34256`. |
| Autoria | `MISSING_AUTHOR_COUNT=0`. |
| QEMU | `NOT_RUN`, binário ausente. |
| Limite principal | Telemetria live, stack trace em COM1 e boot não foram exercitados em runtime. |

## 9. Release 3.0 — Módulo 8: filesystems, energia e HID-I2C

A Release 3.0 foi iniciada para o Módulo 8, abrangendo `drivers/filesystems`, ACPI power management e HID over I2C. A auditoria mostrou que o checkout não possuía backends suficientes para declarar NTFS full read/write, journaling/recovery, exFAT operacional, S0ix ou Precision Touchpad funcional sem risco de corrupção ou falsos sucessos.

No NTFS, o gate `EnableWriteSupport` recebeu validação de tipo, tamanho e resultado do registro, mantendo escrita global desligada por padrão. Não foram promovidos replay de `$LogFile`, USN journal integral, recuperação transacional, ACL completa, crescimento completo de índices `$I30` ou todas as reparse tags.

Foi criado um `exfat.sys` isolado com header, parser bounded de boot sector, CMake e recurso RC. O driver recusa montagem enquanto não existir leitura completa de FAT, bitmap, cluster heap, diretórios, checksums de boot region, backup region, locks e testes de imagens. Não há INF ou `add_cd_file` que o promova automaticamente à ISO.

No ACPI, o contrato Release 3.0 mapeia S1/S2/S3/S4/S5 para os backends existentes, preserva o estado anterior quando `acpi_suspend` falha e propaga o erro em vez de deixar o driver inferior mascará-lo. S0ix/Modern Standby retorna `STATUS_NOT_SUPPORTED`. A capacidade `WakeFromD1` deixou de ser anunciada incondicionalmente e só é publicada quando o handle ACPI informa capability real. O uACPI não foi ativado no boot.

No HID-I2C, `hidi2c.sys` foi criado como boundary compilável com validação de descritor e reports, sem transações I2C reais, recursos ACPI/SPB/GPIO completos, PDOs falsos ou eventos de input sintéticos. [6]

| Verificação Release 3.0 | Resultado |
|---|---:|
| `ntfs.sys` | PASS de compilação. |
| `exfat.sys` | PASS, 36.504 bytes; não promovido. |
| `acpi.sys` | PASS, 509.328 bytes. |
| `hidi2c.sys` | PASS, 35.008 bytes; não promovido. |
| `bootcd.iso` | PASS, 312.475.648 bytes. |
| ISO SHA-256 | `5e2d6db8fd597898cce6875207285b1134b292c49200d3bd88921588469a241e`. |
| Autoria | `MISSING_AUTHOR_COUNT=0`. |
| QEMU | `NOT_RUN`. |

## 10. Release 3.1 — hardening final e consolidação de segurança

A Release 3.1 restringiu o objetivo à segurança verificável do núcleo. No dispatcher AMD64, foram adicionadas checagens de endereço canônico, `MmUserProbeAddress`, limite da tabela de serviços, contagem máxima de parâmetros e aritmética bounded da faixa de argumentos. As falhas retornam `STATUS_ACCESS_VIOLATION` ou `STATUS_INVALID_SYSTEM_SERVICE` conforme a causa.

Nos caminhos de cópia privilegiada, foram preservadas e explicitadas janelas locais `STAC/CLAC` exception-safe. A release não habilitou SMAP global, pois isso exigiria auditar todos os acessos a buffers de usuário e garantir restauração de AC em todos os caminhos excepcionais.

Na inicialização AMD64, a política de NXE/DEP passou a refletir o estado efetivo de `EFER.NXE`/`KF_NX_ENABLED`, impedindo que uma opção de boot publique `ALWAYSOFF` quando o hardware realmente habilitou NXE. A política não foi descrita como W^X global para todas as páginas, porque a proteção efetiva depende dos atributos e caminhos existentes de gerenciamento de memória.

No pool, a sanitização `0xDD` em checked build passou a calcular o payload em `SIZE_T` e verificar se o total comporta os metadados antes da subtração, evitando underflow quando headers estiverem corrompidos. No CI, a validação PE32+ passou a verificar `MZ`, `e_lfanew`, `PE\0\0`, AMD64, optional header 64-bit, número de seções, `SizeOfHeaders`, `SizeOfImage`, tabela de seções, ranges raw e ranges virtuais antes de aceitar o formato.

| Artefato Release 3.1 | Tamanho | SHA-256 |
|---|---:|---|
| `bootcd.iso` | 312.475.648 bytes | `50e86dd2bb2367f6a08635277f652f5a32267941e0a02c2eaa063a05a0aa3c01` |
| `ntoskrnl.exe` | 2.381.835 bytes | `c79aaab5d6901c8ba244609442c1b31c092642bcae30293ceb639373f1dc6747` |
| `ntkrnlmp.exe` | 2.391.264 bytes | `beda311b8a6f127f01028cbc5cac28d70739733e5e0cf2b5bc2c1c7f28d1f2d2` |
| `ci.sys` | 35.012 bytes | `bc2ec9306e8fd7b18816527a64ced2dc27afe24e3777676c4b13ec7858662a99` |

O build completo `ninja -j2 bootcd` terminou sem erros de compilação, referências indefinidas ou falhas de link. Foram registrados quatro warnings não fatais associados à composição ISO/nomes ISO-9660 longos. A autoria foi verificada nos cinco arquivos de código alterados com `MISSING_AUTHOR_COUNT=0`. O runtime ficou `NOT_RUN_MISSING_BINARY` em razão da ausência do QEMU. [7]

## 11. Linha de artefatos ISO e evolução do pacote

As imagens abaixo são snapshots históricos de etapas diferentes; um hash não deve ser usado para validar outra etapa. O tamanho repetido de 312.475.648 bytes não significa identidade de conteúdo, pois os binários e os manifestos foram sendo alterados.

| Snapshot | Tamanho | SHA-256 | Interpretação |
|---|---:|---|---|
| Release 1.0 | 312.475.648 bytes | `cc099357d50ba0be455e6558c983a9f9985a94a839bd7d4ebbc2851ab2c5a93a` | Primeira base NT10/AMD64 e scaffolds iniciais. |
| Consolidação intermediária das fases amplas | 312.475.648 bytes | `82978e56f62d4961cceb81aaa3d1b96a85ff0053b5163f05e3b57068fa8f7e61` | Kernel, hardware, rede, Bluetooth e gráficos/boundaries. |
| Snapshot intermediário de hardening | 311.427.072 bytes | `9bfcdfb2f3e874fe7a4ee160f3ce5b7145e97e35c6149041f42dccc87e61f5aa` | ISO anterior à sequência final de Release 2.2. |
| Release 2.2 | 312.475.648 bytes | `13a6a7d8cf771b499c89076a7ce575a0572e2ba8aefaad311665c3d7e3e34256` | DbgHelp/PDB, Perflib e SEH/unwind. |
| Release 3.0 / Módulo 8 | 312.475.648 bytes | `5e2d6db8fd597898cce6875207285b1134b292c49200d3bd88921588469a241e` | NTFS gate, exFAT boundary, ACPI power e HID-I2C boundary. |
| Release 3.1 | 312.475.648 bytes | `50e86dd2bb2367f6a08635277f652f5a32267941e0a02c2eaa063a05a0aa3c01` | Hardening final de syscall, SMAP local, NXE, pool e PE32+. |

## 12. Estado final consolidado por subsistema

A tabela seguinte diferencia o que foi efetivamente compilado e endurecido do que ainda depende de backend ou execução. Essa distinção é essencial para não confundir compatibilidade de ABI com compatibilidade funcional completa do Windows 10/11.

| Subsistema | Estado final consolidado |
|---|---|
| Boot AMD64 e memória | Compilável e endurecido contra truncamento, ranges inválidos e problemas de canonicalidade; boot runtime não exercitado. |
| NT 10.0/Build 19045 | Política centralizada em PEB, SharedUserData, registro e Win32; Build 22621 preparado como variante, sem alegar paridade total. |
| NX/DEP | NXE condicional e publicação coerente quando suportado; não é W^X global. |
| SMEP/SMAP | SMEP condicional; STAC/CLAC local exception-safe; SMAP global deliberadamente não habilitado. |
| Syscalls/SEH/unwind | Dispatcher e RTL AMD64 endurecidos; unwind não reescrito; runtime de exceção não testado em debugger/QEMU. |
| Pool | `0xDD` em checked build com bounds; não substitui Special Pool ou detector completo de double free. |
| CI | Validação estrutural PE32+ AMD64; não é autenticação criptográfica nem HVCI/VBS. |
| Perflib | Snapshot e adapter live com fontes reais; servidor de registro Perflib completo não foi fabricado. |
| NVMe/xHCI/UASP | Scaffolds e contratos opt-in; I/O real, DMA, UASP e boot não comprovados. |
| PCIe/ECAM/MSI | ECAM MCFG opcional e capabilities detectadas; MSI/MSI-X não programados/entregues integralmente. |
| IPv6/WLAN/NDIS | Dual-stack e parsing parcial; sem miniports físicos, WPA2/WPA3 ou offloads completos. |
| Bluetooth | Boundaries HCI/BTHPORT/BTHENUM/BTHHID; sem stack L2CAP/SDP e pareamento operacional. |
| Gráficos | Boundaries D2D/DWrite/D3D/Vulkan e rasterizador CPU mínimo; sem WDDM/Mesa/ICD GPU completos. |
| NTFS/exFAT | NTFS read-only por padrão com gate experimental endurecido; exFAT apenas boundary de boot sector sem mount. |
| ACPI power | S1/S2/S3/S4/S5 traduzidos para backends existentes; S0ix recusado; runtime de suspensão não executado. |
| HID-I2C | Boundary com validação de descritor/report; sem transações I2C, miniport KMDF ou touchpad funcional. |

## 13. Itens que permaneceram pendentes por decisão de segurança

Não foram promovidos SMP AMD64 completo, NUMA multi-node, filas lock-free DPC/IRP, Large Pages x64, SMAP global, CFG, KASLR, IOMMU/VT-d/AMD-Vi, HVCI/VBS, W^X global, NVMe com DMA e I/O completo, xHCI/UASP completo, MSI/MSI-X message-based, uACPI de produção, WLAN nativa, offloads NDIS, Bluetooth completo, Mesa3D/LLVMpipe, WDDM real, TLS 1.3 integral, BCrypt AES-GCM/ECDH completo, NTFS write/journaling, exFAT mount, S0ix, hibernação completa com restore testado e Precision Touchpad.

Esses itens não foram omitidos por erro de empacotamento. Eles dependem de backends, estruturas de estado, testes de stress, imagens de filesystem, firmware, hardware ou runtime que não estavam disponíveis ou não eram suficientemente completos. Promovê-los por stubs ou falsos sucessos teria reduzido a segurança e a auditabilidade do sistema.

## 14. Autoria e créditos consolidados

A manutenção e as contribuições desta linha de auditoria são atribuídas a **Liandro Lopes** (`anjoleandrolopes@gmail.com`). O crédito técnico consolidado é:

> Modernização do Kernel AMD64 — PTEs, PFN de 64 bits e mitigação de overflow; hardening de CPU — DEP via `EFER.NXE`, `CR4.SMEP` e janelas `STAC/CLAC`; enumeração e suporte a PCIe ECAM via ACPI MCFG; unificação da identidade NT 10.0 Build 19045 no PEB, Registry e Win32; scaffolds e arquitetura para NVMe 1.4+, xHCI USB 3.x e Release Pipeline 2.0/2.1/2.2.

Na Release 3.0 foram adicionados filesystems, power management e HID-I2C sob a mesma política de autoria. Na Release 3.1, cada um dos cinco arquivos de código alterados recebeu o marcador `Release 3.1 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>`. Os créditos históricos upstream do ReactOS, Wine, ACPICA e componentes derivados não foram removidos.

## 15. Conclusão

Desde a primeira atualização, o projeto evoluiu de uma auditoria de gargalos AMD64 para uma sequência de entregas compiláveis e auditáveis: base NT10/AMD64, hardening de boot e memória, utilitários de diagnóstico, harness de validação, scaffolds de hardware moderno, rede e gráficos, telemetria e unwind, filesystems/energia/HID-I2C e hardening estrutural final de syscalls, NXE, pool e CI.

O estado final é adequado para continuidade de desenvolvimento e auditoria, mas não deve ser descrito como uma implementação integral do Windows 10/11 ou como suporte nativo completo a todos os dispositivos modernos. A aceitação técnica comprovada é: **build AMD64 PASS, linkedição PASS, ISO PASS, autoria PASS, inspeção estática PASS e runtime QEMU NOT_RUN**. Essa distinção é o principal resultado de segurança de todo o trabalho.

## Referências locais

[1]: ../phase1/relatorio-fase1-diagnostico-x64.md "Diagnóstico inicial da Fase 1"
[2]: ../nt10-phase8/relatorio-consolidado-fases-1-8.md "Relatório consolidado das Fases 1–8"
[3]: ../guide-final/reactos-guide-final-report.md "Síntese de kernel, hardware, rede, Bluetooth e gráficos"
[4]: ../nt10-phase9/relatorio-fase9-hardening.md "Hardening AMD64, syscalls, pool e limites NUMA"
[5]: ../final/relatorio-final-reactos-nt10-amd64.md "Relatório intermediário de consolidação NT10/AMD64"
[6]: ../release30-module8/RELEASE_3_0_MODULE_8_FINAL_REPORT.md "Release 3.0 — Módulo 8"
[7]: ../release31/RELEASE_3_1_FINAL_SECURITY_REPORT.md "Release 3.1 — relatório final de segurança"
[8]: ../release22/RELEASE_2_2_FINAL_REPORT.md "Release 2.2 — DbgHelp, Perflib e SEH/unwind"
