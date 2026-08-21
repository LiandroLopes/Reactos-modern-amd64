# Auditoria e modernização incremental do ReactOS — Entrega final

**Autor:** Manus AI  
**Data:** 19 de agosto de 2026  
**Árvore auditada:** `/home/ubuntu/work/reactos-audit/reactos-zip/reactos-master`  
**Referência original:** `/home/ubuntu/work/reactos-audit/reactos-original/reactos-master`  
**Build principal:** `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64`  
**Configuração:** AMD64, Release, `REACTOS_NT_COMPAT_BUILD=19045`, `DLL_EXPORT_VERSION=0xA00`

## Síntese executiva

A auditoria foi concluída de forma modular, preservando a arquitetura do ReactOS e alterando apenas contratos e caminhos necessários. O resultado é um build AMD64 NT10 compilável, com identidade compatível `10.0.19045`, opção preparada para `10.0.22621`, reforços de boot/memória, NXE/DEP efetivo quando suportado, SMEP condicional, canário seletivo no dispatcher de syscall, sanitização de pool em builds de depuração, contratos Win32/Wine selecionados e backend ECAM MCFG opcional no PCIx.

A imagem de instalação final foi regenerada depois dos patches de hardening. Ela foi identificada como ISO 9660 bootável com setor MBR/DOS e entradas El Torito para BIOS/EFI. A compilação comprova consistência de integração; entretanto, não substitui um smoke test em QEMU/KVM ou firmware real, que não estava disponível no ambiente.

| Área | Resultado final | Estado operacional |
|---|---|---|
| Boot e memória AMD64 | Validações de PFN, canonicalidade, CR3, page tables, APIC e limites de pool | Compilado |
| Compatibilidade NT 10.0 | PEB, SharedUserData, registro e `RtlGetVersion` usam política compatível | Ativo; default 19045 |
| ETW/WDF/energia | Fallbacks sem `STATUS_SUCCESS`/`ERROR_SUCCESS` falso | Endurecido |
| StorPort e PCI BAR64 | DMA 64-bit opt-in, `StorPortGetVirtualAddress`, BARs de 64 bits | Compilado |
| NX/DEP | EFER.NXE condicional a CPUID e política coerente | Ativo quando suportado |
| SMEP | CR4.SMEP condicional a `KF_SMEP` | Ativo quando suportado |
| SMAP | Detectado, mas não habilitado sem STAC/CLAC em todos os probes | Deliberadamente pendente |
| Syscalls AMD64 | RSP e intervalo de argumentos validados antes da cópia | Endurecido |
| Stack canary | `KiSystemCallHandler` protegido seletivamente; SSP global desligado | Compilado |
| Pool | Preenchimento `0xDD` em frees de builds `DBG` | Compilado |
| SMP | UP funcional; startup AMD64 MP permanece incompleto | Pendente |
| Win32/Wine | `kernel32` mitigation DEP, exports DPI existentes em `user32_vista`, validação de `ntdll`/`shell32` | Compilado |
| uACPI | `acpi_new` não selecionado porque ainda possui entry point/primitives incompletas | Não ativado artificialmente |
| PCIe ECAM | MCFG validado, segmento PCI 0 catalogado, fallback legado preservado | Opcional |
| MSI/MSI-X | Capabilities e offsets detectados; vetores não programados | Detecção somente |
| NUMA | Topologia permanece single-node no snapshot | Pendente |
| ISO x64 | `ninja bootcd` concluído após hardening | Gerada |

## Alterações estruturais por fase

### Fases 1–3: AMD64, NT10 e hardware de base

O caminho AMD64 do loader e da memória foi reforçado para rejeitar PFNs inválidos, endereços não canônicos, ranges inconsistentes, CR3 inválido, loops de tabelas de páginas e limites excessivos de pool. O build cruzado confirmou `rosload.exe`, `freeldr_pe.exe`, `ntoskrnl.exe`, `ntkrnlmp.exe`, `ntdll.dll`, `storport.sys`, `storahci.sys` e `halmp.dll`.

A compatibilidade NT10 foi centralizada em `sdk/include/reactos/nt10compat.h` e `sdk/include/reactos/version.cmake`. A versão interna ReactOS `0.4.17` foi preservada, enquanto o PEB, `KUSER_SHARED_DATA`, `CurrentBuildNumber` do registro e `RtlGetVersion` passaram a usar a política compatível do build. Os stubs ETW deixaram de retornar sucesso falso.

Na camada de hardware, StorPort respeita `Dma64BitAddresses`, implementa `StorPortGetVirtualAddress` e o HAL PCI calcula BARs de 64 bits sem truncamento. Esses patches não afirmam suporte NVMe nativo: o snapshot ainda não contém um driver NVMe completo.

### Fase 4: NX/DEP, integridade de pilha e SMP

O kernel AMD64 agora grava EFER.NXE somente quando `KF_NX_BIT` foi anunciado pelo CPUID. Em CPUs sem NX, a política publicada é `NX_SUPPORT_POLICY_ALWAYSOFF` e `KF_NX_ENABLED` não é forçado. A sequência posterior de configuração de syscall preserva a mesma decisão, em vez de inserir `MSR_NXE` incondicionalmente.

A proteção de stack foi mantida seletiva para evitar alterar globalmente PSEH/SEH, ABI e o custo em máquinas restritas. A opção CMake independente liga `stack_protect` apenas em `KiSystemCallHandler` nos targets `ntoskrnl` e `ntkrnlmp`, com runtime SSP ligado somente quando a opção é solicitada. O prólogo assembly de entrada de syscall não foi modificado.

A auditoria do scheduler confirmou que filas de ready, locks de PRCB, estado intrusivo de `KTHREAD` e balanceamento entre processadores não permitem trocar o mecanismo por um lock-free parcial seguro. `KeStartAllProcessors`/startup AMD64 SMP continuam como limitação documentada, sem substituir o caminho existente por uma implementação incompleta.

### Fase 5: exports Win32/Wine

O build NT10 foi reconfigurado com `DLL_EXPORT_VERSION=0xA00`, habilitando exports versionados NT6+/NT10 sem alterar o default de variantes históricas. `kernel32` recebeu `GetProcessMitigationPolicy` e `SetProcessMitigationPolicy` para `ProcessDEPPolicy`, com validação de ponteiros, cópia protegida por SEH e falha explícita para classes de mitigação ainda não suportadas.

As APIs DPI do `user32` já estavam implementadas em `user32_vista/dpi.c`; não foi criada uma duplicação. `shell32` compilou mantendo Known Folder APIs incompletas como stubs explícitos, sem prometer semântica não existente. `ntdll`, `kernel32`, `user32` e `shell32` foram validados no build AMD64.

### Fase 6: uACPI, MCFG/ECAM e MSI/MSI-X

A investigação confirmou que o driver efetivamente selecionado pelo build ainda é o ACPICA legado. O `drivers/bus/acpi_new`/uACPI não foi forçado para o boot porque seu `DriverEntry` e suas primitivas de memória, I/O, locks, RSDP, PCI e interrupções não formam um backend de produção. Essa decisão evita transformar um módulo compilável em uma falsa ativação de ACPI.

No PCIx, `PciGetAcpiTable` passou a devolver a tabela validada e liberar os mapeamentos corretamente. A tabela MCFG é consultada de forma opcional; entradas inválidas são ignoradas e a ausência de MCFG não impede o boot. O catálogo atual é limitado ao segmento PCI 0 para evitar truncar segment groups ainda não representados pelas estruturas do snapshot.

O backend ECAM calcula endereços com aritmética de 64 bits, valida bus/device/function, limita o espaço de configuração a 4 KiB, verifica overflow e usa `MmMapIoSpace` não cacheável. Quando nenhuma janela MCFG se aplica, o provider/HAL legado continua sendo usado.

O scanner de capabilities PCIx registra offsets de MSI e MSI-X no PDO após validar o tamanho do espaço de configuração. Isso é somente descoberta. A programação dos dispositivos, alocação de vetores, afinidade, tabela MSI-X e entrega message-based ainda não existem; por isso `IoConnectInterruptEx` rejeita explicitamente caminhos message-based não suportados, em vez de retornar sucesso falso.

### Fase 7: ISO x64

O comando `ninja bootcd` foi executado novamente após o hardening da Fase 9. A geração final usou `mkisofs` e `isohybrid`, com entrada BIOS/MBR e entrada EFI El Torito. Warnings do compilador no HAL PCI e warnings de nomes ISO longos foram registrados, mas não impediram o link ou a criação da imagem.

| Propriedade | Valor |
|---|---|
| Caminho | `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64/bootcd.iso` |
| Tamanho | `311.427.072 bytes` |
| Tipo | ISO 9660 CD-ROM bootável, MBR/DOS, El Torito BIOS/EFI |
| SHA-256 | `9bfcdfb2f3e874fe7a4ee160f3ce5b7145e97e35c6149041f42dccc87e61f5aa` |
| Log final | `/home/ubuntu/work/reactos-audit/nt10-phase9/bootcd-after-hardening.log` |
| Verificação final | `/home/ubuntu/work/reactos-audit/nt10-phase9/final-iso-validation.txt` |

### Fase 9: hardening avançado

Foram adicionados os valores canônicos `X86_CR4_SMEP` e `X86_CR4_SMAP`. SMEP é habilitado em `KiInitializeCpu` somente se `KF_SMEP` estiver presente. SMAP permanece detectado, mas não é habilitado, porque todos os caminhos de acesso a memória de usuário precisariam usar uma disciplina exception-safe de `STAC`/`CLAC`; habilitá-lo sem essa garantia poderia quebrar capturas legítimas ou deixar o bit AC ativo após exceções.

O dispatcher AMD64 deixou de truncar RSP inválido para `MmUserProbeAddress`. Agora rejeita RSP acima do limite de usuário com `STATUS_ACCESS_VIOLATION` e valida, com aritmética de 64 bits, o intervalo completo de parâmetros de stack antes da cópia. O dispatcher não tenta classificar registradores como ponteiros, handles ou escalares; essa responsabilidade continua nas syscalls específicas e nos seus `ProbeForRead`/`ProbeForWrite`.

O pool recebeu sanitização automática em builds `DBG`, preenchendo blocos liberados com `0xDD` antes do caminho de lookaside/coalescência e big pages antes de `MiFreePoolPages`. O preenchimento cobre o espaço visível ao chamador e não sobrescreve metadados que ainda são usados para quota, tag ou contabilidade. O modo retail não recebe o custo de um `memset` global.

O suporte NUMA não foi falsificado. O snapshot continua com `KeNumberNodes = 1` e asserts de single-node; não há parser SRAT/SLIT nem estruturas dinâmicas de nós que permitam selecionar o descritor local do PRCB. Da mesma forma, não foi feita uma substituição textual das filas DPC/IRP por `InterlockedCompareExchange128`: atomicidade de 128 bits não resolve sozinha ABA, reclamation, cancelamento de IRP, ownership de listas intrusivas e regras de IRQL.

## Validação final

Os kernels foram recompilados com:

```text
ninja ntoskrnl ntkrnlmp
```

O resultado foi bem-sucedido para `ntoskrnl.exe` e `ntkrnlmp.exe`. A desmontagem do `KiInitializeCpu` compilado mostrou a leitura/modificação de EFER, a verificação de capacidade NX e `mov cr4` com `or rax, 0x100000` para SMEP. Não apareceu uma operação correspondente a `0x200000` para SMAP, conforme a decisão documentada.

A ISO final foi então reconstruída com:

```text
ninja bootcd
```

O formato foi identificado como `ISO 9660 CD-ROM filesystem data (DOS/MBR boot sector) 'ReactOS' (bootable)`. O build não foi executado em firmware/QEMU/KVM; portanto, a integração MCFG/ECAM e a sequência de boot permanecem validadas estaticamente e por compilação, não por execução em hardware virtual.

## Artefatos para entrega

| Artefato | Caminho |
|---|---|
| Relatório final | `/home/ubuntu/work/reactos-audit/final/relatorio-final-reactos-nt10-amd64.md` |
| Patch unificado final | `/home/ubuntu/work/reactos-audit/final/reactos-nt10-amd64-final.patch` |
| Inventário final de mudanças | `/home/ubuntu/work/reactos-audit/final/reactos-nt10-amd64-change-inventory.txt` |
| SHA-256 do patch | `/home/ubuntu/work/reactos-audit/final/final-patch-size.txt` |
| ISO x64 final | `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64/bootcd.iso` |
| SHA-256 e identificação da ISO | `/home/ubuntu/work/reactos-audit/nt10-phase9/final-iso-validation.txt` |
| Relatório de hardening | `/home/ubuntu/work/reactos-audit/nt10-phase9/relatorio-fase9-hardening.md` |
| Validação dos kernels | `/home/ubuntu/work/reactos-audit/nt10-phase9/hardening-validation.txt` |
| Desmontagem de `KiInitializeCpu` | `/home/ubuntu/work/reactos-audit/nt10-phase9/kiinitializecpu-disassembly.txt` |
| Relatório uACPI/ECAM/MSI | `/home/ubuntu/work/reactos-audit/nt10-phase6/relatorio-fase6-uacpi-ecam-msi.md` |
| Relatório consolidado das Fases 1–8 | `/home/ubuntu/work/reactos-audit/nt10-phase8/relatorio-consolidado-fases-1-8.md` |

O patch final possui **2.826 linhas** e SHA-256 `c3894f0dc60079ddcedec718a3c9983996bdba4a315167e6a4085b50c639121d`. A ISO final possui **311.427.072 bytes** e SHA-256 `9bfcdfb2f3e874fe7a4ee160f3ce5b7145e97e35c6149041f42dccc87e61f5aa`.

## Limitações remanescentes

A entrega não inclui um driver NVMe nativo completo, programação de MSI/MSI-X, substituição do ACPICA pelo uACPI, startup SMP AMD64 completo, topologia NUMA dinâmica ou filas lock-free de DPC/IRP. Esses itens exigem contratos e testes próprios; ativá-los por stubs ou retornos de sucesso seria contrário ao critério de segurança adotado nesta auditoria.

A ISO é um artefato de build bootável, não uma confirmação de boot em máquina real. Antes de qualquer uso em hardware, recomenda-se executar testes em firmware BIOS e UEFI, verificar enumeradores PCIe com MCFG presente e ausente, exercitar o fallback legado, validar caminhos `IoConnectInterruptEx` e executar testes de stress de pool e syscall em build `DBG`.

## Referências locais

[1]: ../nt10-phase8/relatorio-consolidado-fases-1-8.md "Relatório consolidado das Fases 1–8"
[2]: ../nt10-phase9/relatorio-fase9-hardening.md "Relatório da Fase 9 — hardening AMD64"
[3]: ../nt10-phase6/relatorio-fase6-uacpi-ecam-msi.md "Relatório de uACPI, MCFG/ECAM e MSI/MSI-X"
[4]: ../nt10-phase9/final-iso-validation.txt "Checksum e identificação da ISO final"
[5]: ../nt10-phase9/hardening-validation.txt "Validação dos kernels hardenizados"
[6]: ../final/reactos-nt10-amd64-final.patch "Patch unificado final"
[7]: ../final/reactos-nt10-amd64-change-inventory.txt "Inventário final de mudanças"
