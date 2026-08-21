# Relatório final — execução incremental do guia ReactOS AMD64

## Escopo e critério de aceitação

A execução seguiu a ordem solicitada: **Kernel/Segurança**, **NVMe/USB 3.x**, **Barramentos/Rede IPv6/Wi-Fi/Bluetooth** e **Interface/Direct2D/WDDM**. Cada módulo foi tratado separadamente, recompilado quando havia um alvo real no Ninja e incorporado à geração da imagem somente quando o build aceitava sua receita. Recursos sem backend, dispatcher, filas, scheduler ou verificação criptográfica completa permaneceram opt-in ou retornaram erro explícito; nenhum caminho foi convertido em sucesso falso.

> A presença de um binário na ISO comprova integração de build e empacotamento, não comprova que o subsistema ofereça toda a semântica do Windows 10/11.

## Resultado executivo

A árvore AMD64 foi recompilada incrementalmente e a etapa `ninja bootcd` terminou com a criação da imagem de instalação. A ISO final está em `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64/bootcd.iso`, possui **312.475.648 bytes** e SHA-256 **82978e56f62d4961cceb81aaa3d1b96a85ff0053b5163f05e3b57068fa8f7e61**. O log completo está em `guide-final/bootcd-final.log` e os metadados determinísticos em `guide-final/iso-metadata.txt`.

| Área | Resultado de build | Estado funcional reportado | Política aplicada |
|---|---|---|---|
| Kernel AMD64 e hardening | `ntoskrnl.exe`, `ntkrnlmp.exe`, HAL e componentes auditados presentes | Inicialização x64 e proteções já integradas; SMP completo, NUMA e Large Pages continuam limitados | Não anunciar suporte não implementado |
| FLTMGR, callbacks e CI | `fltmgr.sys`, callbacks Ex e `ci.sys` compiláveis | Registro/validação defensiva; dispatcher completo de minifiltros, callback de objetos e confiança criptográfica permanecem incompletos | Retornos explícitos de não suporte |
| NVMe/StorPort | `nvme.sys` opt-in e StorPort presentes quando o alvo existe | Boundary de descoberta/contrato; Admin Queue, I/O Queues, DMA completo e dispatch de comandos não habilitados | Não registrar como driver funcional por padrão |
| USB 3.x/xHCI/UASP | `xhci.sys` opt-in e USB legado compilável | Scaffold xHCI; UASP e fallback operacional completo não foram inventados | Fallback legado preservado |
| PCIx/MSI-X | `pcix.sys` compilado | Metadados/capabilities preservados; programação e entrega de vetores MSI-X continuam parciais | Detecção não é tratada como alocação |
| IPv6/NDIS/Wi-Fi | `tcpip.sys`, `ndis.sys`, `ws2_32.dll`, `wlanapi.dll`, `wlansvc.exe`, utilitários presentes | Dual-stack e parsing IPv6 parciais; WLANAPI/WLANSVC mantêm boundaries e stubs seguros; NBL/offloads não são declarados completos | Não alegar DNS AAAA, WPA2/WPA3 ou offload pleno |
| Bluetooth | `fbtusb.sys` e boundaries `bthport.sys`, `bthenum.sys`, `bthhid.sys`, `bluetoothapis.dll` presentes | Transporte HCI legado e contratos opt-in; L2CAP/SDP, pareamento, PDO dinâmico e HID funcional não estão completos | Não publicar dispositivos falsos |
| WDDM/Direct2D/DirectWrite/D3D/Vulkan | `dxgkrnl.sys`, `d2d1.dll`, `dwrite.dll`, `d3d11.dll`, `d3d12.dll`, `vulkan-1.dll` presentes | Boundaries ABI mínimos; sem scheduler WDDM, VRAM, composição, layout, DXVK/VKD3D ou ICD GPU | Devices/factories inexistentes retornam incompatibilidade |

## Fase 1 — Kernel e Segurança

O suporte AMD64, as correções de ponteiros e os caminhos de versão NT10 previamente auditados foram preservados. O hardening inclui NX/DEP condicional, SMEP quando anunciado pela CPU, sanitização de pool em builds de depuração, validação de RSP no dispatcher e instrumentação SMAP condicionada ao CR4 efetivo. A disciplina STAC/CLAC foi mantida limitada aos probes protegidos; SMAP não deve ser habilitado globalmente se a janela de acesso não estiver coberta.

Foram adicionados ou estabilizados contratos para notificações de processo Ex e Object Callback com validação de parâmetros e lifetime. O `fltmgr` rejeita registros ou anexações que não possuem frame real, e o boundary `ci.sys` realiza validação estrutural PE32+ AMD64 sem aceitar isso como assinatura criptográfica válida. Large Pages x64, NUMA multi-node, SMP AMD64 completo e uma política de confiança de drivers continuam fora do conjunto funcional.

## Fase 2 — NVMe e USB 3.x

O skeleton NVMe foi integrado ao diretório de portas de armazenamento e ligado ao contrato StorPort como componente opt-in. Ele preserva endereços PCI/BAR de 64 bits, mas não reivindica hardware nem implementa as filas Admin/I/O necessárias para operação de produção. O scaffold xHCI segue a mesma política: está compilável e separado dos controladores USB legados, mas não substitui EHCI/UHCI nem anuncia UASP funcional sem USBPORT, gerenciamento de endpoints e tratamento completo de transferências.

Os relatórios detalhados estão em `guide-phase3/phase3-summary.md` e `guide-phase3/storage-usb-artifacts.txt`.

## Fase 3 — Barramentos e Rede

`pcix.sys`, `tcpip.sys`, `ndis.sys`, `ws2_32.dll`, `wlanapi.dll`, `wlansvc.exe`, `bthport.sys`, `bthenum.sys`, `bthhid.sys`, `bluetoothapis.dll`, `ipconfig.exe`, `ping.exe` e `route.exe` foram verificados no build. O LwIP/TCPIP e `ws2_32` contêm caminhos AF_INET6 e parsing de literais IPv6, mas DNS AAAA, rotas/gateways IPv6 e a cobertura dos utilitários continuam parciais. WLANAPI/WLANSVC retornam `ERROR_CALL_NOT_IMPLEMENTED` onde não há backend WLAN; não há promessa de WPA2/WPA3 ou persistência completa de perfis.

No Bluetooth, `fbtusb` permanece a base legada para transporte HCI USB. Os boundaries BTHPORT/BTHENUM/BTHHID não criam PDOs ou dispositivos HID sem eventos de descoberta autorizados, canais L2CAP/SDP e lifetime PnP. O relatório detalhado está em `guide-phase4/phase4-summary.md`.

## Fase 4 — Interface, Direct2D e WDDM

Os targets válidos foram `dxg.sys` e `dxgthk.sys`; os aliases `dxg.dll` e `dxgthk.dll` não são targets DLL no build atual. `dxgkrnl.sys` foi compilado como boundary DXGK de 64 bits. D2D1, DirectWrite, D3D11, D3D12 e Vulkan foram mantidos como superfícies mínimas: não criam factories COM, devices, contexts, command queues ou ICDs inexistentes. Consequentemente, a ISO não deve ser descrita como possuindo aceleração GPU, WDDM completo, DXVK/VKD3D ou compatibilidade integral com Chromium, Firefox ou Office.

## Evidência e reprodutibilidade

Os logs e manifestos por fase ficam no diretório `/home/ubuntu/work/reactos-audit/guide-phase*`. O patch comparativo desta execução está em `guide-final/reactos-guide-final.patch`. A imagem e o relatório podem ser auditados usando `guide-final/iso-metadata.txt`, `guide-final/final-manifest.txt`, os relatórios de cada fase e o log final do `bootcd`.

A geração do ISO emitiu apenas os avisos usuais do ISO-9660 sobre nomes longos; as etapas de `mkisofs` e `isohybrid` foram concluídas. A validação feita nesta sessão foi de compilação, empacotamento, presença de artefatos e hash. Não houve smoke test QEMU porque o ambiente não disponibiliza QEMU/KVM operacional.

## Limitações remanescentes

O trabalho consolidado é uma base incremental e auditável, não uma implementação completa do Windows 10/11. Permanecem pendentes o backend real de NVMe, xHCI/UASP, programação MSI/MSI-X, SMP/NUMA completo, DNS AAAA e roteamento IPv6 integral, WLAN nativa, BTHPORT/L2CAP/SDP, WDDM/DXGI real, Direct2D/DirectWrite completos, TLS 1.3 efetivo conforme backend, AES-GCM/ECDH completos no BCrypt e validação criptográfica de assinaturas de drivers.
