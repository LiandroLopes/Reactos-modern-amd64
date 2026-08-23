# Relatório técnico final — Release 2.2

## Identificação do release

Este relatório registra a conclusão da **Release 2.2 do pacote ReactOS NT 10.0 / AMD64**, executada sobre o checkout auditado em `/home/ubuntu/work/reactos-audit/reactos-zip/reactos-master`. A política de implementação foi incremental: cada módulo foi alterado, compilado e validado antes da passagem ao seguinte. A documentação e o empacotamento foram produzidos somente depois da conclusão dos módulos e do build completo da imagem.

A atribuição desta etapa é de **Liandro Lopes** (`anjoleandrolopes@gmail.com`), preservando os créditos históricos upstream presentes nos arquivos derivados de ReactOS e Wine. A auditoria automatizada de autoria terminou com `MISSING_AUTHOR_COUNT=0`; a evidência está em [`author-audit.txt`](author-audit.txt).

> **Escopo efetivamente entregue:** PDB/DbgHelp bounded, adapter Perflib live com fontes reais do kernel, e hardening defensivo do dispatcher SEH/unwind AMD64. Interfaces incompletas, como resolução remota via symsrv, integração simbólica plena do KD64 e backend de registro Perflib completo, permanecem boundaries explícitos e não são anunciadas como implementadas.

## Resultado executivo

Os três módulos da Release 2.2 foram integrados ao checkout e o build completo `ninja -j2 bootcd` terminou na etapa `[1526/1526]`, gerando uma nova `bootcd.iso`. O resultado é um build compilável e empacotável; entretanto, a validação de boot em QEMU permaneceu `NOT_RUN`, pois `qemu-system-x86_64` não está instalado no ambiente. Portanto, a evidência disponível é de compilação, linkedição, inspeção estática e geração de ISO, não de execução completa do sistema.

| Item | Resultado | Evidência ou limite |
|---|---:|---|
| Módulo 1 — DbgHelp/PDB | Concluído | Validação bounded do cabeçalho RSDS/GUID; integração remota e KD64 simbólico continuam boundary. |
| Módulo 2 — Perflib/telemetria | Concluído em modo seguro | Snapshot de kernel e adapter live em KernelBase; consultas usam `NtQuerySystemInformation`; não foi criado servidor de registro fictício. |
| Módulo 3 — SEH/unwind AMD64 | Concluído em hardening | Validações de contexto, stack, `UNWIND_INFO`, opcodes e overflow; runtime de exceção ainda requer QEMU/debugger. |
| Build AMD64 | PASS | `ninja -j2 bootcd`, etapa final `[1526/1526]`. |
| ISO | Gerada | 312.475.648 bytes; SHA-256 `13a6a7d8cf771b499c89076a7ce575a0572e2ba8aefaad311665c3d7e3e34256`. |
| QEMU | NOT_RUN | Binário ausente no ambiente. |
| Autoria | PASS | `MISSING_AUTHOR_COUNT=0`. |

## Módulo 1 — DbgHelp, CodeView e PDB

O parser CodeView/PDB foi endurecido no caminho RSDS. O tamanho disponível do bloco é propagado ao estado `msc_debug_info.root_size`, e a validação rejeita assinaturas ou GUIDs quando o cabeçalho não cabe no limite informado. Isso impede que o parser trate dados truncados como um cabeçalho PDB válido. O contrato alterado está em [`msc.c`](../reactos-zip/reactos-master/dll/win32/dbghelp/msc.c) e [`mscvpdb.h`](../reactos-zip/reactos-master/sdk/include/wine/mscvpdb.h).

O módulo não declara resolução remota de símbolos como concluída. `symsrv.dll`, pesquisa em servidor de símbolos e a ligação plena entre KD64, tabelas de runtime e nomes de função continuam explicitamente fora do caminho operacional. Essa decisão segue a regra de não retornar sucesso genérico para um backend inexistente.

## Módulo 2 — Perflib e telemetria

O Módulo 2 foi implementado sem fabricar contadores. O contrato público foi estendido em [`perflib.h`](../reactos-zip/reactos-master/sdk/include/psdk/perflib.h) com IDs e layout explícitos para o snapshot ReactOS. O provider de kernel em [`perf.c`](../reactos-zip/reactos-master/ntoskrnl/ex/perf.c) coleta fontes mantidas pelo próprio kernel: tempos por processador a partir dos PRCBs, estatísticas de I/O sob `IoStatisticsLock` e uso/alocações do pool por `ExQueryPoolUsage`. O arquivo foi registrado no conjunto de fontes do kernel para as variantes uniprocessador e SMP.

No modo usuário, [`perflib.c`](../reactos-zip/reactos-master/dll/win32/kernelbase/wine/perflib.c) fornece o adapter de consulta live. Ele consulta `SystemBasicInformation`, `SystemPerformanceInformation`, `SystemProcessorPerformanceInformation` e `SystemHandleInformation`. A utilização média de CPU é calculada por delta entre amostras reais de idle/total; a primeira amostra retorna zero por não possuir intervalo anterior, em vez de inventar uma porcentagem. Pool paginado/não paginado, páginas disponíveis, transferências e operações de I/O, contagem de handles e valores por CPU são serializados com bounds de tamanho e retornos de erro específicos.

A chamada de `SystemHandleInformation` usa o tamanho mínimo do cabeçalho para obter a contagem produzida pelo kernel. O kernel pode retornar `STATUS_INFO_LENGTH_MISMATCH` depois de contar os handles, e o adapter aceita somente esse caso conhecido, preservando a contagem real já escrita no cabeçalho. Nenhum buffer de enumeração arbitrariamente grande é alocado para mascarar a ausência de limites.

As APIs de consulta foram exportadas em [`kernelbase_ros.spec`](../reactos-zip/reactos-master/dll/win32/kernelbase/kernelbase_ros.spec). As APIs originais de ciclo de vida do provider também receberam validação de handles, ownership das instâncias, contagem de contadores, aritmética de tamanho e tratamento de overflow. `PerfStopProvider`, `PerfDeleteInstance` e consultas inválidas retornam erros específicos como `ERROR_INVALID_HANDLE`, `ERROR_INVALID_PARAMETER`, `ERROR_NOT_FOUND` ou `ERROR_INSUFFICIENT_BUFFER`.

O módulo não cria uma implementação fictícia de `HKLM\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Perflib`. A integração com um backend completo de registro e com coletores externos precisa ser adicionada posteriormente, quando houver um caminho de registro validado. A entrega atual é um provider/snapshot seguro e compilável, adequado para ser consumido por ferramentas do sistema sem declarar uma semântica de registro que ainda não existe.

## Módulo 3 — SEH/unwind AMD64

O dispatcher AMD64 em [`ntoskrnl/ke/amd64/except.c`](../reactos-zip/reactos-master/ntoskrnl/ke/amd64/except.c) recebeu validações antes da construção do frame de exceção em modo usuário. O caminho verifica contexto disponível, faixa de endereço de usuário, valores canônicos, underflow de `UserRsp` e espaço necessário para o frame. O tratamento de `STATUS_STACK_OVERFLOW` usa retry único controlado e evita repetir indefinidamente uma construção que já falhou. O comportamento upstream foi mantido onde não havia evidência segura para uma alteração maior.

A RTL AMD64 em [`unwind.c`](../reactos-zip/reactos-master/sdk/lib/rtl/amd64/unwind.c) valida versão de `UNWIND_INFO`, quantidade de slots, opcodes reservados, formas inválidas de `UWOP_ALLOC_LARGE`, machine-frame e limites antes de ler códigos ou avançar o frame. Caminhos leaf também recebem bounds antes de ler o endereço de retorno. O mecanismo de unwind não foi reescrito; o hardening foi limitado a impedir loops, leituras fora de tabela e aritmética de stack não validada.

[`sdk/lib/rtl/amd64/except.c`](../reactos-zip/reactos-master/sdk/lib/rtl/amd64/except.c) mantém `RtlpGetExceptionAddress` como boundary documentado quando não existe um `EXCEPTION_RECORD` ativo. O código não inventa um endereço de exceção a partir de um contexto parcial. A integração simbólica completa com KD64 permanece não implementada e requer testes de debugger/serial antes de promoção.

## Build e artefatos

O build final foi executado no diretório `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64` com o target `bootcd`. A compilação recompôs os kernels, a RTL e os módulos alterados; a linkedição terminou sem erro fatal e os warnings observados são warnings existentes de funções auxiliares não usadas, além das mensagens de arquivos opcionais ausentes durante a composição da imagem. O log completo está em [`bootcd-release22-final-build.log`](bootcd-release22-final-build.log).

| Artefato | Caminho | SHA-256 |
|---|---|---|
| ISO final | `build-reactos-nt10-amd64/bootcd.iso` | `13a6a7d8cf771b499c89076a7ce575a0572e2ba8aefaad311665c3d7e3e34256` |
| `ntoskrnl.exe` | `build-reactos-nt10-amd64/ntoskrnl/ntoskrnl.exe` | `76e5d493de8691625b4e01c73cc1df8847a773a1428a3af0b105fe68b92f1114` |
| `ntkrnlmp.exe` | `build-reactos-nt10-amd64/ntoskrnl/ntkrnlmp/ntkrnlmp.exe` | `fe2f40e0c89605827646240948e8a5e922adf0b7347ea713d371a5b23664c10d` |
| `librtl.a` | `build-reactos-nt10-amd64/sdk/lib/rtl/librtl.a` | `fcc7eec231347f1a3350edb33ada92c2ecc3f214aaa03e9f46b42ca797a6b513` |

A ISO tem **312.475.648 bytes** e foi criada em **21 de agosto de 2026, 03:39:50 UTC**, conforme [`final-artifact-metadata.txt`](final-artifact-metadata.txt). Os binários selecionados — `dbghelp.dll`, `kernelbase_ros.dll`, `d2d1.dll`, `dwrite.dll` e `dxgkrnl.sys` — foram encontrados no diretório de build; a listagem objetiva também está no mesmo arquivo.

## Critérios de aceitação

O critério de compilação foi atendido: o build completo terminou em `[1526/1526]` e a ISO foi gerada. O critério de telemetria foi atendido no nível de implementação e compilação: existem fontes reais, serialização bounded e exports do adapter. A leitura live dentro de uma sessão ReactOS não foi executada neste ambiente, portanto não é declarada como validada em runtime. O critério de estabilidade de dumps e stack traces foi atendido no nível de hardening estático e linkedição; a emissão real em COM1 depende de boot e debugger, que permanecem `NOT_RUN` sem QEMU.

O harness QEMU continua preparado para os modos de boot, NVMe e xHCI. Como `qemu-system-x86_64` não está instalado, a ausência foi reportada como **NOT_RUN**, não como PASS ou FAIL. Isso preserva a distinção entre capacidade não exercitada e regressão observada.

## Autoria e créditos

**Liandro Lopes** (`anjoleandrolopes@gmail.com`) é o autor e mantenedor das contribuições desta auditoria, incluindo a modernização do Kernel AMD64 com PTEs, PFN de 64 bits e mitigação de overflow; hardening de CPU com DEP via `EFER.NXE`, `CR4.SMEP` e janelas `STAC/CLAC`; enumeração e suporte a PCIe ECAM via ACPI MCFG; unificação da identidade NT 10.0 Build 19045 no PEB, Registry e Win32; scaffolds e arquitetura para NVMe 1.4+, xHCI USB 3.x e o pipeline Release 2.0/2.1/2.2.

Os créditos históricos upstream não foram removidos. A auditoria de autoria foi executada novamente depois da última rodada de alterações e produziu `MISSING_AUTHOR_COUNT=0`.

## Referências locais

[1]: ../reactos-zip/reactos-master/sdk/include/psdk/perflib.h "Contrato público Perflib"
[2]: ../reactos-zip/reactos-master/ntoskrnl/ex/perf.c "Snapshot de performance do kernel"
[3]: ../reactos-zip/reactos-master/dll/win32/kernelbase/wine/perflib.c "Adapter live Perflib"
[4]: ../reactos-zip/reactos-master/ntoskrnl/ke/amd64/except.c "Dispatcher AMD64"
[5]: ../reactos-zip/reactos-master/sdk/lib/rtl/amd64/unwind.c "RTL unwind AMD64"
[6]: bootcd-release22-final-build.log "Log do build final"
[7]: final-artifact-metadata.txt "Metadados e hashes finais"
[8]: author-audit.txt "Auditoria de autoria"
[9]: patch-validation.txt "Validação do patch consolidado"
