# ReactOS NT 10.0 / AMD64 — Release 3.1
## Relatório final de hardening e consolidação de segurança

**Autor da contribuição:** Liandro Lopes <anjoleandrolopes@gmail.com>  
**Alvo:** ReactOS AMD64 com identidade NT 10.0 / Build 19045  
**Data da validação:** 21 de agosto de 2026 (UTC)

> **Resumo executivo.** A Release 3.1 implementa hardening verificável nos caminhos AMD64 de despacho de syscalls, cópia protegida por SMAP, política de NXE/DEP, sanitização de pool em checked build e validação estrutural de imagens PE32+. O build completo `ninja -j2 bootcd` foi concluído sem erros de compilação ou link. A validação de runtime em QEMU não foi executada porque `qemu-system-x86_64` não está instalado; por isso, nenhum resultado de hardware ou boot é apresentado como PASS.

## 1. Escopo implementado

A alteração foi limitada aos caminhos que puderam ser auditados diretamente no checkout. O objetivo foi aumentar a resistência contra ponteiros de usuário inválidos, descritores de syscall corrompidos, páginas executáveis indevidas, uso-after-free observado em checked build e imagens PE32+ estruturalmente malformadas. A implementação preserva os créditos históricos do ReactOS e adiciona a atribuição exigida de Liandro Lopes em todos os cinco arquivos de código alterados.

| Área | Arquivo | Resultado implementado |
|---|---|---|
| Dispatcher AMD64 | `ntoskrnl/ke/amd64/traphandler.c` | Checagem de endereço user-mode canônico, limite `MmUserProbeAddress`, índice de tabela de serviços, contagem máxima de parâmetros e aritmética bounded da faixa de argumentos. Falhas retornam `STATUS_ACCESS_VIOLATION` ou `STATUS_INVALID_SYSTEM_SERVICE`, conforme a causa. |
| SMAP | `ntoskrnl/mm/ARM3/virtual.c` | Preservação e explicitação das janelas locais `STAC`/`CLAC` dentro de bloco exception-safe. Não foi ativado SMAP global sem auditoria de todos os caminhos privilegiados de cópia. |
| NXE/DEP | `ntoskrnl/ke/amd64/kiinit.c` | A política publicada em `SharedUserData` passa a refletir o estado efetivo de `EFER.NXE`/`KF_NX_ENABLED`, sem anunciar `ALWAYSOFF` quando a proteção de hardware está ativa. |
| Pool poisoning | `ntoskrnl/mm/ARM3/expool.c` | Sanitização `0xDD` preservada no caminho `DBG`; cálculo do payload passou a ser bounded para evitar underflow quando metadados de pool estiverem corrompidos. |
| Integridade de código | `drivers/crypto/ci/ci.c` | Validação de assinatura PE32+, tamanho mínimo dos cabeçalhos, `SizeOfHeaders`, `SizeOfImage`, tabela de seções, faixas raw no arquivo e faixas virtuais na imagem antes de aceitar o formato. |

## 2. Detalhes de segurança

### 2.1 Dispatcher e memória de usuário

O dispatcher rejeita `UserRsp` fora da metade baixa canônica AMD64 ou acima de `MmUserProbeAddress`. Também rejeita valores abaixo do tamanho mínimo necessário para a leitura do frame. O índice da tabela de serviços é comparado a `NUMBER_SERVICE_TABLES`, e o número de parâmetros derivado do descritor não pode exceder `MAX_SYSCALL_PARAMS`.

A faixa de parâmetros é calculada somente depois do limite de contagem. A multiplicação por `sizeof(ULONG64)` é, portanto, bounded, e a soma não é realizada antes de verificar a distância até `MmUserProbeAddress`. Como o dispatcher não sabe se cada argumento é escalar ou ponteiro, a validação específica de conteúdo continua corretamente nos caminhos `ProbeFor*` e de captura de cada syscall.

### 2.2 SMEP/SMAP e cópias privilegiadas

O helper AMD64 de cópia mantém `STAC` imediatamente antes da região que pode tocar memória de usuário e `CLAC` nos caminhos de saída normal e de exceção. Essa delimitação reduz a janela de acesso privilegiado quando SMAP está ativo. A Release 3.1 não afirma que todos os acessos de memória do kernel foram auditados para SMAP global; ativar CR4.SMAP globalmente sem essa cobertura poderia causar falhas legítimas em caminhos não convertidos.

### 2.3 NXE/DEP

A inicialização AMD64 já vincula a habilitação de `EFER.NXE` à capacidade reportada pelo processador. A Release 3.1 elimina uma inconsistência de publicação: opções de boot não podem fazer `SharedUserData->NXSupportPolicy` anunciar `ALWAYSOFF` depois de o hardware ter habilitado NXE. Em CPUs sem suporte, a política permanece `ALWAYSOFF` e o kernel não tenta escrever o bit.

Esse incremento não transforma automaticamente todas as alocações históricas de stack, pool, seção ou driver em uma política global W^X. Proteção por página continua dependendo dos atributos solicitados e dos caminhos de gerenciamento de memória existentes. Portanto, a evidência permite afirmar **NXE/DEP habilitado e publicado coerentemente quando suportado**, não uma garantia de W^X global para cada página do sistema.

### 2.4 Pool poisoning

No checked build, o caminho de liberação preenche a região visível ao chamador com `0xDD` antes da reutilização ou coalescência. A nova função auxiliar calcula o tamanho a partir de `BlockSize` em `SIZE_T`, verificando se o total comporta o cabeçalho antes de subtrair. Em builds não-DBG, a macro permanece sem efeito, preservando o custo e a semântica de produção existentes.

### 2.5 Validação de PE32+

O validador de integridade de código verifica `MZ`, o deslocamento `e_lfanew`, `PE\0\0`, `AMD64`, `IMAGE_NT_OPTIONAL_HDR64_MAGIC`, número de seções e tamanhos de cabeçalho. A Release 3.1 acrescenta limites para a tabela de seções, `SizeOfHeaders`, `SizeOfImage`, `PointerToRawData`, `SizeOfRawData`, `VirtualAddress` e `VirtualSize`. Nenhum intervalo pode ultrapassar o buffer recebido ou a imagem virtual declarada antes de o formato ser aceito.

## 3. Evidência de compilação

O build completo foi executado no diretório AMD64 existente:

```text
cd /home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64
ninja -j2 bootcd
```

O resultado foi `[8/8]` na etapa final de geração da ISO, com `bootcd.iso` criado. O log contém **0 ocorrências de erros de compilação, referências indefinidas ou falhas de build**. Foram registradas quatro mensagens `warning:` associadas à geração ISO/avisos de nomes ISO-9660 longos; elas não são erros de compilação ou link e foram preservadas no log, não suprimidas.

| Artefato | Tamanho | SHA-256 |
|---|---:|---|
| `bootcd.iso` | 312.475.648 bytes | `50e86dd2bb2367f6a08635277f652f5a32267941e0a02c2eaa063a05a0aa3c01` |
| `ntoskrnl.exe` | 2.381.835 bytes | `c79aaab5d6901c8ba244609442c1b31c092642bcae30293ceb639373f1dc6747` |
| `ntkrnlmp.exe` | 2.391.264 bytes | `beda311b8a6f127f01028cbc5cac28d70739733e5e0cf2b5bc2c1c7f28d1f2d2` |
| `ci.sys` | 35.012 bytes | `bc2ec9306e8fd7b18816527a64ced2dc27afe24e3777676c4b13ec7858662a99` |

A ISO foi gerada em `2026-08-21 11:40:29 UTC`. O relatório de validação separado registra os mesmos metadados em `release31-final-validation.txt`.

## 4. Validação de autoria e runtime

A auditoria dos cinco arquivos de código modificados encontrou `missing_author_count=0`. Cada arquivo contém o marcador:

```c
/* Release 3.1 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */
```

O runtime em QEMU ficou em **NOT_RUN_MISSING_BINARY**. Não há evidência nesta execução para afirmar boot, comportamento sob page fault, rejeição de syscall malformada, ativação real de SMAP, verificação de NXE em hardware, sanitização observada em debugger ou rejeição dinâmica de uma imagem PE malformada. Esses critérios exigem QEMU ou hardware de teste e devem permanecer pendentes em uma matriz de validação posterior.

## 5. Limites explícitos

A Release 3.1 não implementa CFG, KASLR, IOMMU/VT-d/AMD-Vi, HVCI/VBS, política W^X global ou SMAP global. Também não reescreve o mecanismo de unwind AMD64, o gerenciador de memória inteiro ou o loader de drivers. Esses itens não foram promovidos por falta de backend completo e de testes de regressão suficientes.

A ausência dessas promoções é deliberada. Um kernel que retorna sucesso para uma mitigação não aplicada ou ativa uma política global sem auditar todos os consumidores pode parecer mais compatível, mas ficaria menos seguro e mais difícil de depurar. O estado entregue é, portanto, **build PASS, hardening estático PASS, runtime NOT_RUN**, com limites registrados de forma explícita.

## 6. Arquivos de entrega

| Arquivo | Finalidade |
|---|---|
| `reactos-nt10-amd64-release31-security.patch` | Patch unificado dos cinco arquivos de segurança alterados. |
| `release31-final-bootcd-build.log` | Log integral do build `bootcd`. |
| `release31-final-validation.txt` | Hashes, tamanhos, contagens de erros/warnings e autoria. |
| `RELEASE_3_1_FINAL_SECURITY_REPORT.md` | Este relatório técnico. |
| `RELEASE_3_1_MANIFEST.md` | Manifesto de artefatos e estados de validação. |
| `CHANGELOG_RELEASE_3_1.md` | Changelog público da release. |

## Referências

[1]: https://learn.microsoft.com/en-us/windows/win32/memory/data-execution-prevention "Microsoft Learn — Data Execution Prevention"

[2]: https://learn.microsoft.com/en-us/windows/win32/debug/pe-format "Microsoft Learn — PE Format"

[3]: https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html "Intel — Software Developer Manuals"

[4]: https://reactos.org/wiki/Building_ReactOS "ReactOS Wiki — Building ReactOS"

[5]: https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/kernel-mode-code-signing-policy--windows-10 "Microsoft Learn — Kernel-Mode Code Signing Policy"

---

**Crédito de manutenção:** Liandro Lopes <anjoleandrolopes@gmail.com>. As contribuições históricas upstream foram preservadas nos arquivos-fonte.
