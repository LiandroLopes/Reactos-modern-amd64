<!-- Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. -->

# Relatório Técnico de Auditoria Estrutural — ReactOS NT 10.0 / AMD64 — Atualização 2.0

**Autor:** Manus AI  
**Base:** release público NT10/AMD64 e atualização solicitada em `pasted_content_8.txt`  
**Estado:** auditoria atualizada após o primeiro incremento seguro do NVMe

## 1. Resumo executivo

A base ReactOS NT 10.0/AMD64 já possui bootcd compilável, contrato de versão 19045, hardening parcial de CPU, IPv4/IPv6 estrutural, boundaries para gráficos, segurança, Bluetooth, USB 3.x e NVMe, além de utilitários de diagnóstico modernizados. A atualização 2.0 confirma que os principais bloqueios para uso em hardware contemporâneo continuam concentrados em cinco áreas: SMP AMD64, entrega real de MSI/MSI-X, controlador NVMe operacional, xHCI/UASP funcional e uma camada gráfica com backend efetivo.

O primeiro incremento desta atualização foi aplicado somente onde existe validação estrutural segura. O `nvme.sys` agora possui uma máquina de estados explícita, contratos de layout para Admin Submission Queue e Admin Completion Queue, validações de alinhamento/overflow e uma opção CMake experimental desligada por padrão. O driver continua **discovery-only** no caminho de release: não escreve em `CC`, `AQA`, `ASQ`, `ACQ` ou doorbells, não habilita DMA e não assume conclusão de SRBs.

> A política de segurança permanece: recursos incompletos não devem ser forçados no caminho de boot nem mascarados por `STATUS_SUCCESS` ou `ERROR_SUCCESS`.

## 2. Diagnóstico atualizado dos gargalos

| Subsistema | Estado após a atualização 2.0 | Impacto em hardware real | Decisão de engenharia |
|---|---|---|---|
| SMP AMD64 | O caminho de inicialização de APs continua não validado; a inicialização observada é compatível com o caminho uniprocessador atual. | CPUs multicore não devem ser consideradas plenamente exploradas pelo kernel. | Preparar INIT-SIPI-SIPI, PRCB por CPU, IPI e scheduler somente com teste QEMU/hardware e rollback seguro. |
| MSI/MSI-X | O árbitro ainda empacota interrupções legadas e `CONNECT_MESSAGE_BASED` permanece não suportado sem backend APIC de entrega. | Controladores que dependem exclusivamente de mensagens podem não concluir I/O. | Manter `STATUS_NOT_SUPPORTED`; adicionar contratos somente quando vetor, afinidade, EOI e teardown estiverem implementados. |
| SMAP | Janelas STAC/CLAC locais existem nos caminhos auditados; a ativação global de `CR4.SMAP` continua bloqueada. | Um caminho de acesso a usuário não auditado poderia causar falha de página ou abrir uma janela de segurança. | Expandir a auditoria de MDLs, syscalls e cópias user/kernel antes da ativação global. |
| NVMe | O scaffold evoluiu de descoberta simples para estado observacional e layout validado de filas, mas permanece discovery-only. | Ainda não é possível inicializar ou usar um SSD NVMe como disco de boot. | Implementar DMA, reset, Admin commands, polling/interrupts, PRP/SGL e SRB translation em etapas testáveis. |
| xHCI/UASP | Scaffold opt-in; rings, slots, endpoints e UASP real ainda não estão habilitados. | USB 3.x/Type-C não pode ser declarado plenamente funcional. | Construir rings e state machine atrás de boundary; preservar stack USB 2.0 até validação. |
| Gráficos | `dxgkrnl`, D2D/DWrite, D3D11/D3D12 e Vulkan fornecem ABI/boundaries, sem backend de aceleração efetivo. | Aplicativos modernos podem carregar bibliotecas mas não obter pipeline gráfico funcional. | Priorizar framebuffer UEFI/GOP e renderização software antes de anunciar WDDM/Mesa. |
| WLAN | `wlanapi.dll` e `wlansvc.exe` continuam contratos/stubs sem backend de rádio, autenticação e perfis completos. | Wi-Fi moderno não deve ser considerado operacional. | Integrar NDIS/WLAN somente com miniport e testes de associação reais. |
| HDAudio | O driver universal deve ser tratado como camada independente; codecs e power management não foram validados nesta atualização. | Áudio pode depender de enumerador, codec e verbos específicos. | Validar CORB/RIRB, codecs, streams e D-state em hardware ou emulação antes de promover a release. |
| UEFI/GPT | O caminho BIOS/bootcd existente permanece a referência validada; UEFI puro, `bootx64.efi` e GPT ainda requerem integração e teste separados. | Máquinas sem CSM podem não inicializar pelo caminho atual. | Implementar carregador EFI em paralelo, sem remover BIOS antes de validar fallback. |

## 3. Mapa de drivers mandatórios

Para computadores modernos, o requisito mínimo não é um único driver, mas uma cadeia coerente de firmware, barramento, interrupção, DMA, armazenamento e apresentação. O mapa abaixo distingue necessidade arquitetural de implementação já comprovada.

| Camada | Componentes | Necessidade | Estado verificável |
|---|---|---:|---|
| Armazenamento | `nvme.sys` + `storport.sys` | Obrigatória para SSD NVMe | `storport` existente; NVMe com boundary estrutural e sem I/O ativo |
| Barramento | `pci.sys`/`pcix.sys`, ACPI MCFG/ECAM, MSI/MSI-X | Obrigatória para enumerar e interromper dispositivos PCIe modernos | ECAM/boundaries existentes; mensagens ainda bloqueadas |
| USB | `xhci.sys`, USB core, UASP | Obrigatória para USB 3.x e Type-C | Scaffold opt-in; não substitui USB 2.0 |
| Vídeo | UEFI GOP/linear framebuffer, camada gráfica, WDDM/Mesa opcional | Necessária para boot sem BIOS VGA e para UI moderna | ABI/boundary gráfica existente; framebuffer GOP ainda pendente |
| Rede | `ndis.sys`, miniports Ethernet, TCP/IP dual-stack, WLAN opcional | Necessária para Ethernet moderna; Wi-Fi exige miniport e autenticação | Dual-stack estrutural; WLAN ainda sem backend de rádio |
| Áudio | `hdaudio.sys`, bus/codec e streams | Necessária para áudio HD integrado | Deve ser validada separadamente; não foi promovida nesta etapa |
| Energia/ACPI | `acpi.sys`, estados D0–D3, S3/S0ix e DMA/IOMMU | Necessária para suspensão, energia e segurança de DMA | Requer auditoria independente antes de qualquer promessa de compatibilidade |

A tabela não autoriza carregar drivers binários de terceiros. A compatibilidade com um contrato de driver depende de ABI, segurança de kernel, objetos WDF, DMA, interrupções, PnP, power management e semântica de teardown; um shim que apenas exporta nomes não é equivalente a uma implementação funcional.

## 4. Primeiro incremento NVMe aplicado

Em [`drivers/storage/port/nvme/nvme.h`](../reactos-zip/reactos-master/drivers/storage/port/nvme/nvme.h), foram adicionados os tipos `NVME_CONTROLLER_STATE`, `NVME_QUEUE_LAYOUT` e `NVME_REGISTER_SNAPSHOT`. O extension agora preserva o estado de descoberta, metadados de stride, capacidade e layouts das filas administrativas sem converter endereços físicos em ponteiros truncados.

Em [`drivers/storage/port/nvme/nvme.c`](../reactos-zip/reactos-master/drivers/storage/port/nvme/nvme.c), as validações rejeitam BAR inexistente, I/O BAR, base abaixo da primeira página, desalinhamento e overflow do window de registradores. Os comprimentos das filas são calculados com verificação de multiplicação e arredondamento de página. `NvmeHwInitialize` recusa a ativação enquanto DMA, reset, interrupções e teardown não existirem; `NvmeHwStartIo` não reivindica SRB algum fora do estado `Operational` com ambas as filas prontas.

O CMake de [`drivers/storage/port/nvme/CMakeLists.txt`](../reactos-zip/reactos-master/drivers/storage/port/nvme/CMakeLists.txt) possui `REACTOS_NVME_ENABLE_EXPERIMENTAL=OFF` por padrão. O alvo `ninja drivers/storage/port/nvme/nvme.sys` recompilou com sucesso no build AMD64 ativo. Isso valida compilação e contratos de dados, não valida hardware NVMe.

## 5. Estratégias de inovação, com limites

A integração Mesa3D/LLVMPipe/Zink é uma oportunidade para renderização software ou tradução multiplataforma, mas deve ser tratada como projeto de runtime e driver, não como simples cópia de DLLs. O primeiro alvo seguro é um framebuffer linear UEFI/GOP com sincronização e limites de memória bem definidos; somente depois deve-se avaliar WDDM ou um backend Mesa.

Uma camada NDIS/StorPort pode reduzir o custo de portar drivers, mas não torna automaticamente seguros drivers oficiais de terceiros. O boundary deve validar tamanhos, IRQL, DMA, recursos PnP, callbacks e teardown. O mesmo princípio vale para KMDF: exportar símbolos sem objetos, locks, work items, power policy e contratos de I/O coerentes não é compatibilidade.

O boot UEFI puro deve ser implementado em paralelo ao caminho BIOS. ACPI MCFG comunica as janelas de configuração ECAM dos host bridges PCIe, e PNP0A08 identifica bridges PCI Express; os dados de firmware precisam ser validados antes de transformados em mapeamentos de memória [1] [2]. A fonte normativa para códigos e especificações PCI Express continua sendo a PCI-SIG [3].

## 6. Roadmap executável revisado

| Ordem | Próxima entrega | Critério de aceitação | Bloqueio de promoção |
|---:|---|---|---|
| 1 | NVMe read-only observacional e DMA de filas em ambiente controlado | BAR/registradores lidos sem escrita destrutiva; filas alocadas e liberadas sem leak | QEMU com NVMe ou hardware de teste; timeout e reset implementados |
| 2 | Admin commands e polling de completions | `Identify` e `Get Features` com timeout, validação de phase bit e teardown | Nenhum SRB de usuário até I/O administrativo passar repetidamente |
| 3 | SMP e interrupções | APs iniciados, PRCB/GS/TSS próprios, IPI/EOI e afinidade demonstrados | Smoke test com 4 CPUs e teste de falha de AP |
| 4 | MSI/MSI-X | vetor alocado, mensagem entregue, afinidade e desconexão idempotente | Backend APIC completo; sem fallback silencioso para sucesso |
| 5 | I/O NVMe e boot | Read/write, PRP/SGL, flush, namespace e reset | QEMU NVMe e teste de corrupção/desligamento |
| 6 | xHCI/UASP | Command/Transfer/Event Rings, slot state e HID/UASP | USB 3 virtualizado e físico com stress básico |
| 7 | UEFI/GOP e GPT | `bootx64.efi` carrega kernel e framebuffer com mapa de memória validado | Máquina UEFI sem CSM e retorno ao caminho BIOS |
| 8 | NDIS/miniports/HDAudio | Miniport real enumera, transmite/recebe ou reproduz áudio com teardown | Hardware identificado e logs sem falha de IRQL/DMA |

## 7. Validação atual e artefatos

A validação concluída nesta atualização é parcial e deve ser divulgada dessa forma. O driver NVMe recompilou no target individual. O smoke test QEMU permanece preparado, porém não executado quando o binário `qemu-system-x86_64` está ausente. A ISO pública anterior não deve ser rotulada como contendo o novo incremento até que um `ninja bootcd` completo seja executado novamente.

| Evidência | Estado |
|---|---|
| Auditoria dos requisitos 2.0 | Concluída em `release2/requirements-audit.md` |
| Impact map da árvore | Gerado em `release2/impact-map.txt` |
| Build individual `nvme.sys` | Passou |
| I/O NVMe real | Não habilitado |
| SMP real | Não habilitado |
| MSI/MSI-X real | Não habilitado |
| SMAP global | Não habilitado |
| QEMU | Script preparado; execução depende da presença do emulador |
| ISO 2.0 | Pendente de build completo após a consolidação desta atualização |

## Referências

[1]: https://docs.kernel.org/PCI/acpi-info.html "Linux Kernel Documentation — ACPI considerations for PCI host bridges"

[2]: https://uefi.org/specs/ACPI/6.6/06_Device_Configuration.html "UEFI Forum — ACPI Specification 6.6, Device Configuration"

[3]: https://pcisig.com/specifications "PCI-SIG — Specifications"

## 8. Resultado do build da atualização 2.0

O `ninja bootcd` foi executado no build AMD64 NT10 ativo e terminou sem `FAILED`, `error:` ou `ninja: build stopped`. A ISO resultante foi reconhecida como filesystem ISO 9660 bootável com setor de boot DOS/MBR. O graft list confirma a inclusão dos targets `nvme.sys`, `taskmgr.exe`, `msinfo32.exe` e `dxdiag.exe` nos caminhos de bootcd.

| Artefato | Resultado |
|---|---|
| ISO | `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64/bootcd.iso` |
| Tamanho | 312.475.648 bytes |
| Data UTC | 2026-08-21 02:00:53.722909282 +0000 |
| SHA-256 ISO | `f93c9b59d53b9c4bc2e2bd04faf021552d05addb84084e664e96cfc04bb2db01` |
| Patch 2.0 | Metadados finais registrados no manifesto 2.0 |
| SHA-256 patch | Metadados finais registrados no manifesto 2.0 |
| Dry-run do patch | PASS contra `baseline-reactos/reactos-master` |
| QEMU | Não executado se `qemu-system-x86_64` estiver ausente |

Os hashes dos targets compilados foram registrados em `release2/iso-validation-update2.txt`. Os 44 avisos de `Optional file skipped` correspondem a módulos opcionais ausentes e não foram classificados como falhas do build.
