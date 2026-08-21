# Relatório Técnico Final — Release 3.0, Módulo 8

**Projeto:** ReactOS NT 10.0 / AMD64, compatibilidade de referência Build 19045  
**Módulo:** File Systems & Power Management  
**Contribuição:** Liandro Lopes — [`anjoleandrolopes@gmail.com`](mailto:anjoleandrolopes@gmail.com)  
**Data do build:** 21 de agosto de 2026  
**Estado:** compilado e auditado; runtime QEMU não executado por ausência do binário no ambiente.

## 1. Resumo executivo

O Módulo 8 foi tratado de forma incremental e conservadora. A solicitação original incluía um NTFS completo de leitura/escrita, recuperação por journaling, ACLs, indexação B-tree, reparse points, um exFAT operacional, transições ACPI S3/S4/S0ix e um touchpad Precision Touchpad sobre HID-I2C. A auditoria do checkout demonstrou que esses recursos não possuem, em todos os casos, backends suficientes para serem promovidos diretamente ao boot padrão sem risco de corrupção, falso sucesso ou regressão de inicialização.

A entrega desta etapa implementa **hardening e boundaries compiláveis**, não uma alegação de suporte integral que os testes disponíveis não poderiam comprovar. O NTFS continua read-only por padrão e recebeu validação mais rigorosa no gate experimental de escrita. O novo `exfat.sys` reconhece de forma bounded um boot sector exFAT, mas recusa montagem até existir backend completo de volume. O ACPI clássico recebeu um tradutor explícito para S1/S2/S3/S4/S5, rollback de estado em falha e propagação de erros; S0ix retorna `STATUS_NOT_SUPPORTED` porque não existe backend Modern Standby validado. O `hidi2c.sys` foi criado como boundary isolado, com validação de descritor e reports, sem gerar eventos sintéticos e sem ser carregado automaticamente.

> **Conclusão:** o Módulo 8 está pronto como incremento arquitetural seguro e compilável. Não está correto classificá-lo como “NTFS full read/write”, “exFAT operacional”, “S0ix implementado” ou “Precision Touchpad funcional” nesta release.

## 2. Escopo implementado

| Área | Alteração entregue | Estado de promoção |
|---|---|---|
| NTFS | Hardening do gate `EnableWriteSupport`, validação de tipo/tamanho e preservação do modo read-only padrão. | PASS de compilação; escrita global permanece opt-in e experimental. |
| exFAT | `exfat.h`, `exfat.c`, CMake e recurso RC; reconhecimento bounded do boot sector e recusa explícita de mount sem backend. | PASS de compilação; driver não promovido à ISO. |
| ACPI power | Contrato Release 3.0, tradutor S1/S2/S3/S4/S5, recusa explícita de S0ix, rollback do estado anterior quando `acpi_suspend` falha e propagação do erro. | PASS de compilação; runtime de suspensão não executado. |
| ACPI capabilities | `WakeFromD1` deixou de ser anunciado incondicionalmente; só é anunciado quando o handle ACPI informa wake capability. | PASS de compilação. |
| HID over I2C | `hidi2c.h`, `hidi2c.c`, CMake e recurso RC; validações bounded de descritor e reports, sem input sintético. | PASS de compilação; boundary não promovido à ISO. |
| uACPI | Nenhuma ativação do `acpi_new` no boot padrão. | Deliberadamente não promovido: OSL, PnP, IRQ, PCI e MMIO ainda têm stubs. |

O NTFS moderno oferece journaling transacional, recuperação após falha e ACLs em sistemas Windows suportados, conforme a documentação oficial da Microsoft [1]. O checkout auditado, porém, ainda retorna `STATUS_NOT_IMPLEMENTED` em grupos de FSCTL relacionados ao USN journal e possui escrita limitada. Por isso, o relatório distingue a capacidade desejada da capacidade realmente validada.

## 3. Detalhes técnicos

### 3.1 NTFS

A inicialização do driver continua com `EnableWriteSupport = FALSE`. O caminho experimental passou a validar a configuração antes de habilitar escrita: tipo esperado, tamanho mínimo da entrada e resultado do registro são tratados sem converter falhas em `STATUS_SUCCESS`. A alteração preserva os créditos upstream e impede que uma configuração inválida habilite escrita em todos os volumes.

Não foram implementados nesta etapa o replay de `$LogFile`, o USN journal, a recuperação transacional, a cobertura integral de ACLs, o crescimento completo de índices `$I30`, todos os reparse tags ou um caminho de criação/overwrite livre de hipóteses. Esses itens exigem imagens de teste, recuperação após interrupção, verificação de fixups USA, validação de data runs, testes de concorrência e critérios de rollback.

| Capacidade NTFS solicitada | Estado no Módulo 8 |
|---|---|
| Leitura e montagem existentes | Mantidas e compiladas. |
| Escrita completa | Não promovida; gate experimental permanece desligado por padrão. |
| Journaling/recovery | Não implementado integralmente; sem fallback de sucesso. |
| ACLs completas | Não declaradas como concluídas nesta etapa. |
| B-trees e índices grandes | Apenas infraestrutura existente e hardening incremental; não promoção integral. |
| Reparse points | Tags não suportadas continuam rejeitadas honestamente. |

### 3.2 exFAT

A especificação exFAT define uma estrutura de volume com regiões de boot principal e backup, FAT, heap de clusters e diretórios, além de tamanhos de arquivo de 64 bits [2]. O boundary criado segue essa direção somente no nível de reconhecimento seguro: valida assinatura, tamanho mínimo, campos de deslocamento e consistência aritmética antes de aceitar o setor como candidato.

O `DriverEntry` permanece isolado e o caminho de filesystem control recusa mount enquanto não houver implementação completa de leitura de FAT, bitmap de alocação, cluster heap, diretórios, checksums de boot region, tratamento de backup region, locks e testes de imagem. O CMake compila o módulo para validação, mas não há `INF` nem `add_cd_file` que o insira automaticamente na ISO.

### 3.3 ACPI, S3, S4 e S0ix

O ACPI clássico mantém o fluxo existente para `IRP_MN_SET_POWER`, mas agora delega a tradução do estado do sistema a `Release30PowerTranslateSystemState`. S1 e S2 preservam suas correspondências ACPICA; S3 chama o backend ACPICA de S3; S4 chama o backend de hibernação; S5 chama o estado de desligamento; e o retorno a Working/S0 apenas atualiza o estado sem invocar suspensão de firmware.

Quando `acpi_suspend` falha, o estado anterior do FDO é restaurado e o erro é preservado até a conclusão do IRP. Isso evita que a chamada ao driver inferior masque uma falha de firmware. As propriedades de wake do PDO ACPI também deixaram de ser anunciadas de forma incondicional: `WakeFromD1` só é habilitado quando existe um handle ACPI com capacidade de wake declarada.

A documentação de estados de suspensão distingue S1, S2, S3 e S4 por retenção de contexto e latência; S4 depende de uma imagem de hibernação em disco [3]. Modern Standby/S0ix não é apenas outro valor de enumeração: depende de coordenação de dispositivos, firmware e low-power idle. Como esse backend não existe no caminho validado, o contrato retorna `STATUS_NOT_SUPPORTED` de forma explícita.

O `drivers/bus/acpi_new` não foi ativado. Seu entrypoint e sua OSL ainda contêm callbacks não implementados para temporização, eventos, locks, alocação, mapeamento, IRQ, PCI e I/O. Ativá-lo nesta fase violaria o critério de não promover recursos incompletos ao boot padrão.

### 3.4 HID over I2C e Precision Touchpad

O transporte HID-I2C oficial exige uma pilha de miniport, recursos ACPI/SPB e GPIO, descritores HID, interrupção e transações I2C reais. A documentação da Microsoft descreve HIDI2C como um miniport KMDF que estende HID para I2C e requer que a conexão HID-I2C e a interrupção apareçam primeiro nos recursos ACPI [4].

O boundary desta release valida comprimentos e descritores antes de qualquer interpretação e rejeita reports sem transporte confirmado. Não foram criados PDOs falsos, não foram injetados movimentos no input do sistema e não foi declarado suporte funcional a gestos de touchpad. A criação do arquivo `hidi2c.sys` serve como ponto de integração futura, não como driver operacional de hardware.

## 4. Validação de build e artefatos

O build incremental dos alvos alterados terminou sem erros de compilação ou link. Em seguida, o build completo `ninja -j2 bootcd` foi executado novamente após a auditoria de autoria e gerou a ISO final.

| Verificação | Resultado |
|---|---:|
| `ntfs.sys` | PASS — target compilado |
| `exfat.sys` | PASS — `36.504` bytes |
| `acpi.sys` | PASS — `509.328` bytes |
| `hidi2c.sys` | PASS — `35.008` bytes |
| `ninja -j2 bootcd` | PASS |
| `bootcd.iso` | PASS — `312.475.648` bytes |
| Auditoria de autoria | PASS — `MISSING_AUTHOR_COUNT=0` |
| Promoção automática de exFAT/hidi2c à ISO | PASS — `NOT_PROMOTED` |
| Execução QEMU | `NOT_RUN` — `qemu-system-x86_64` ausente |

**ISO final:** `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64/bootcd.iso`  
**SHA-256:** `5e2d6db8fd597898cce6875207285b1134b292c49200d3bd88921588469a241e`  
**Timestamp do arquivo:** `2026-08-21 11:09:31 +0000`

Os hashes dos módulos compilados são:

| Artefato | SHA-256 |
|---|---|
| `exfat.sys` | `cd8b4ea8ff98f3f2fec3b0b906b16eb2a5dd7e8542428b89450c7d97a22075fb` |
| `hidi2c.sys` | `762aec8174b3d0137c5574a8f50351170720fa41c8315368d6622360254660fd` |
| `acpi.sys` | `d649c7bc45ae40848c4db95fa3f0e2d42bfb23aadd7741b4bee7fea91b576dd9` |

Os avisos exibidos pelo ACPICA são warnings de funções estáticas não utilizadas (`AcpiTracePoint`, `AcpiDebugPrintRaw` e `AcpiDebugPrint`); não houve erro de compilação nem erro de link. O QEMU foi reportado como `NOT_RUN`, não como PASS, em conformidade com a política de retornos honestos.

## 5. Arquivos modificados

| Caminho | Responsabilidade |
|---|---|
| `drivers/filesystems/ntfs/ntfs.c` | Gate experimental de escrita endurecido. |
| `drivers/filesystems/exfat/exfat.h` | Contrato bounded exFAT. |
| `drivers/filesystems/exfat/exfat.c` | Reconhecimento e boundary read-only. |
| `drivers/filesystems/exfat/CMakeLists.txt` | Build isolado. |
| `drivers/filesystems/exfat/exfat.rc` | Metadados do módulo. |
| `drivers/filesystems/CMakeLists.txt` | Registro do subdiretório exFAT. |
| `drivers/bus/acpi/include/release30_power.h` | Contrato S1/S2/S3/S4/S0ix/S5. |
| `drivers/bus/acpi/release30_power.c` | Tradução de estados e recusa de S0ix. |
| `drivers/bus/acpi/power.c` | Propagação de falhas e rollback. |
| `drivers/bus/acpi/buspdo.c` | Wake capability condicionada ao ACPI real. |
| `drivers/bus/acpi/precomp.h` | Inclusão do contrato Release 3.0. |
| `drivers/bus/acpi/CMakeLists.txt` | Inclusão do tradutor no target ACPI. |
| `drivers/hid/hidi2c/hidi2c.h` | Contrato HID-I2C bounded. |
| `drivers/hid/hidi2c/hidi2c.c` | Boundary do transporte HID-I2C. |
| `drivers/hid/hidi2c/CMakeLists.txt` | Build isolado. |
| `drivers/hid/hidi2c/hidi2c.rc` | Metadados do módulo. |
| `drivers/hid/CMakeLists.txt` | Registro do subdiretório hidi2c. |

Cada arquivo modificado contém o crédito de **Liandro Lopes** e preserva os créditos históricos upstream.

## 6. Itens deliberadamente não promovidos

Não foram promovidos NTFS write global, replay de journal, USN journal, ACL completa, todas as reparse tags, exFAT mount/read/write, ativação de uACPI, S0ix/Modern Standby, hibernação completa com restore testado, transações SPB/GPIO reais, enumeração de touchpad ou geração de eventos HID sintéticos. Esses itens permanecem próximos incrementos, condicionados a testes offline e runtime específicos.

> A ausência desses recursos não é uma falha de empacotamento. É uma decisão de segurança: o sistema não deve afirmar que uma operação foi concluída quando o backend ou a validação ainda não existem.

## 7. Referências

[1]: https://learn.microsoft.com/en-us/windows-server/storage/file-server/ntfs-overview "Microsoft Learn — NTFS overview"

[2]: https://learn.microsoft.com/en-us/windows/win32/fileio/exfat-specification "Microsoft Learn — exFAT file system specification"

[3]: https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/system-sleeping-states "Microsoft Learn — System Sleeping States"

[4]: https://learn.microsoft.com/en-us/windows-hardware/drivers/hid/hid-over-i2c-guide "Microsoft Learn — Introduction to HID over I2C"
