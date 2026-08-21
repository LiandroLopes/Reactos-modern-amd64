# Fase 9 — Hardening AMD64, validação de syscalls, pool e limites NUMA

**Projeto:** ReactOS auditado para compatibilidade NT 10.0 AMD64  
**Build:** `build-reactos-nt10-amd64`  
**Data:** 19 de agosto de 2026

## Escopo e critério de segurança

Esta etapa aplicou apenas mudanças que preservam o ABI existente e que podem ser validadas no snapshot atual. O objetivo não foi declarar suporte completo a SMEP, SMAP ou NUMA quando as camadas auxiliares ainda não fornecem as invariantes necessárias. Em particular, a detecção de CPU já existia para SMEP/SMAP, mas a habilitação de SMAP foi deliberadamente bloqueada porque o corpus atual de probes e capturas não envolve acessos de memória de usuário com uma disciplina uniforme de `STAC`/`CLAC`.

> **Princípio adotado:** uma mitigação parcialmente integrada não deve ser habilitada globalmente; em caso de incompatibilidade, o sistema deve publicar a capacidade real e manter o fallback explícito.

## Alterações aplicadas

| Camada | Arquivo | Alteração | Estado |
|---|---|---|---|
| CR4 AMD64 | `ntoskrnl/include/internal/amd64/ke.h` | Adicionados `X86_CR4_SMEP` (`0x00100000`) e `X86_CR4_SMAP` (`0x00200000`). | Aplicado |
| Inicialização CPU | `ntoskrnl/ke/amd64/kiinit.c` | SMEP é habilitado somente quando `KF_SMEP` é anunciado por CPUID. | Aplicado |
| NX/DEP | `ntoskrnl/ke/amd64/kiinit.c` | EFER.NXE passou a depender de `KF_NX_BIT`; CPUs sem NX publicam `ALWAYSOFF` e não recebem `KF_NX_ENABLED`. | Aplicado |
| Syscall AMD64 | `ntoskrnl/ke/amd64/traphandler.c` | RSP não-user não é mais truncado; a chamada falha com `STATUS_ACCESS_VIOLATION`. O intervalo completo de argumentos de stack é validado antes da cópia. | Aplicado |
| Pool | `ntoskrnl/mm/ARM3/expool.c` | Blocos liberados são preenchidos com `0xDD` em builds `DBG`, incluindo big pages, lookaside por CPU/global e caminho de coalescência. | Aplicado |
| SMAP | `ntoskrnl/ke/amd64/kiinit.c` | A capacidade `KF_SMAP` continua detectada, mas CR4.SMAP não é habilitado até que probes/capturas tenham wrappers seguros de `STAC`/`CLAC`. | Deliberado |
| NUMA | `ntoskrnl/ke/krnlinit.c`, `ntoskrnl/mm/ARM3/expool.c` | Nenhum patch especulativo foi aplicado: a topologia continua com `KeNumberNodes = 1` e o pool ainda possui assert de single-node. | Pendente |
| Filas lock-free | DPC/IRP | Nenhuma substituição global por `InterlockedCompareExchange128` foi feita; as listas atuais têm invariantes de IRQL, ownership e estruturas intrusivas que exigem desenho completo antes de alterar o scheduler. | Pendente |

## Detalhes de implementação

### SMEP e NXE

`KiGetFeatureBits` já converte os bits CPUID leaf 7 para `KF_SMEP` e `KF_SMAP`, enquanto CPUID extended leaf `0x80000001` informa `KF_NX_BIT`. A inicialização agora usa esses estados de forma coerente. O código não grava EFER.NXE em uma CPU que não anuncia NX e não publica `NX_SUPPORT_POLICY_ALWAYSON` nesse caso. Na sequência final de configuração de syscall, o bit `MSR_NXE` também é aplicado somente quando `KF_NX_ENABLED` está presente.

SMEP é habilitado com `mov cr4` condicional. SMAP não é habilitado ainda: o kernel acessa buffers de usuário por centenas de caminhos específicos, e habilitar SMAP sem um mecanismo de exceção-safe para limpar AC em todos esses caminhos poderia transformar operações legítimas em falhas de proteção ou deixar AC ativo após uma exceção.

### Limites no dispatcher de syscall

O dispatcher AMD64 continua responsável apenas por validar seu próprio acesso à stack. O código agora rejeita um `TrapFrame->Rsp` acima de `MmUserProbeAddress`, em vez de truncá-lo. Quando há argumentos na stack, calcula `((Count + 1) * sizeof(ULONG64))` com aritmética de 64 bits, valida overflow e garante que a faixa completa permaneça abaixo do limite de usuário antes de copiar para a scratch area do kernel.

Não foi adicionada uma checagem genérica aos quatro registradores de argumento. O dispatcher não sabe se um registrador contém um ponteiro, um handle, um tamanho ou um valor escalar; essa classificação pertence à assinatura da syscall e aos respectivos `ProbeForRead`, `ProbeForWrite` ou caminhos de captura.

### Sanitização de pool

A sanitização foi limitada a `DBG` para não inserir um `memset` em cada free de produção. O helper preenche com `0xDD` somente a parte visível ao chamador, depois que o header, a tag, a quota e os contadores já foram consumidos. Em big pages o intervalo cobre `PageCount << PAGE_SHIFT`; em blocos pequenos cobre `BlockSize * POOL_BLOCK_SIZE - sizeof(POOL_HEADER)`, antes do eventual push em lookaside ou da coalescência.

Esse mecanismo não substitui Special Pool, verificação de listas ou um detector de dupla liberação. Ele torna referências após free mais determinísticas em builds de depuração e evita que caminhos de lookaside escapem à sanitização.

## Validação

O comando executado foi:

```text
ninja ntoskrnl ntkrnlmp
```

Resultado: **sucesso**, com link dos dois artefatos:

```text
ntoskrnl/ntoskrnl.exe
ntoskrnl/ntkrnlmp/ntkrnlmp.exe
```

Os warnings observados são os warnings históricos de funções de probe estáticas não usadas (`DefaultQueryInfoBufferCheck`, `DefaultSetInfoBufferCheck` e `ProbeAndCaptureUnicodeString`). Não apareceu erro novo de C, C++ ou link introduzido pelos patches.

A validação de símbolos encontrou `KiInitializeCpu`, `KiSystemCallHandler` e `ExFreePoolWithTag`. A desmontagem do binário mostrou a sequência `test ... 0x20000000` para a capacidade NX, `wrmsr` para EFER e `mov cr4` seguido de `or rax, 0x100000` para SMEP. Não há sequência de `or` com `0x200000` para SMAP, como esperado pela decisão de segurança documentada.

## Limitações e próximos passos seguros

A ausência de topologia NUMA dinâmica permanece uma limitação estrutural: `KeNumberNodes` é inicializado como um único nó e o alocador de pool contém uma asserção correspondente. Priorizar um descritor NUMA local em `ntoskrnl/mm/amd64/init.c` sem primeiro criar descoberta de SRAT/SLIT, estruturas `KNODE` dinâmicas e afinidade por PRCB produziria apenas uma aparência de suporte. A alteração deve ser feita em uma fase própria, começando pelo parser de firmware e pela publicação consistente de `KeNodeBlock`.

A substituição de filas DPC/IRP por uma lista lock-free de 128 bits também permanece pendente. A instrução `InterlockedCompareExchange128` pode fornecer atomicidade, mas não resolve sozinha reclamation, ABA, ownership de `LIST_ENTRY`, regras de IRQL e cancelamento de IRPs. Uma migração segura exigiria uma estrutura nova, testes de stress e uma ponte de compatibilidade, não uma troca textual do spinlock global.

SMAP pode ser habilitado em uma etapa posterior somente depois de encapsular acessos de usuário em helpers que garantam `STAC`/`CLAC` em blocos `__try/__finally` ou mecanismo equivalente de restauração de AC. Até lá, manter SMAP desativado é mais seguro do que publicar uma proteção que quebra os caminhos de captura do kernel.

## Arquivos de evidência

- [Validação do build](hardening-validation.txt)
- [Resumo da desmontagem](hardening-disassembly-summary.txt)
- [Desmontagem de `KiInitializeCpu`](kiinitializecpu-disassembly.txt)
- [Log completo do build](kernel-hardening-build-2.log)

## Referências

[1]: ../../reactos-zip/reactos-master/ntoskrnl/ke/amd64/cpu.c "Detecção CPUID e feature bits AMD64"
[2]: ../../reactos-zip/reactos-master/ntoskrnl/ke/amd64/kiinit.c "Inicialização de CPU AMD64"
[3]: ../../reactos-zip/reactos-master/ntoskrnl/ke/amd64/traphandler.c "Dispatcher de syscalls AMD64"
[4]: ../../reactos-zip/reactos-master/ntoskrnl/mm/ARM3/expool.c "Alocador de pool ARM3"
[5]: ../../reactos-zip/reactos-master/ntoskrnl/ke/krnlinit.c "Topologia atual de nós NUMA"
[6]: ../../reactos-zip/reactos-master/sdk/include/ndk/amd64/ketypes.h "Feature bits e políticas NX AMD64"
