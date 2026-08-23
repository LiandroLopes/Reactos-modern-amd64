# Relatório da Fase 1 — Diagnóstico do estado x86_64 do ReactOS e RosBE

**Autor:** Manus AI  
**Escopo:** somente mapeamento e diagnóstico; nenhuma alteração foi aplicada ao código-fonte.  
**Data da análise:** 19 de agosto de 2026  
**Artefatos analisados:** `reactos-master.zip` e `RosBE-master.zip`

## 1. Conclusão executiva

O snapshot fornecido contém uma trilha AMD64 real no FreeLoader, no HAL e no `ntoskrnl`, mas ela ainda não configura uma implementação x86_64 integralmente estabilizada. O caminho de compilação reconhece `ARCH=amd64`, define as macros esperadas e seleciona fontes específicas de 64 bits; entretanto, componentes centrais continuam dependendo de fontes i386 compartilhadas, de preparação manual de paginação/GDT/IDT no loader e de diversos stubs ou invariantes não tratados.

A conclusão mais importante da Fase 1 é que **não é seguro iniciar uma refatoração ampla**. O primeiro ciclo deve ser limitado a quatro contratos: handoff do loader para o kernel, inicialização da memória virtual e do PFN database, despacho de exceções/syscalls e seleção reproduzível do toolchain. O SMP AMD64 e a modernização de USB/ACPI devem ser tratados em ciclos separados, pois não são apenas problemas de ponteiro ou alinhamento: existem caminhos explicitamente não implementados.

> **Diagnóstico:** o código apresenta uma base arquitetural AMD64 suficiente para investigação incremental, mas não há evidência, neste ambiente, de que o snapshot configure, compile, inicialize e execute de forma limpa em x86_64 puro. A validação de compilação foi bloqueada pela ausência local do CMake, Bison, Flex, GCC/Clang e dos cross-compilers MinGW.

| Área | Estado observado | Severidade | Consequência imediata |
|---|---|---:|---|
| Seleção arquitetural | `ARCH=amd64` é reconhecido e define macros AMD64 | Média | A seleção existe, mas precisa de toolchain reproduzível |
| Loader AMD64 | Page tables, GDT, IDT, TSS e mapeamentos são montados manualmente | **P0** | Falhas no handoff podem ocorrer antes da entrada estável do kernel |
| Inicialização do kernel | Há caminho AMD64 dedicado, mas vários `FIXME` afetam features e stack/TSS | **P0** | Boot pode depender de invariantes não verificados |
| Memória virtual | Há inicialização de PML4/PFN/pools, com `UNIMPLEMENTED` e `ASSERT(FALSE)` em bootstrap | **P0** | Alto risco de falha precoce ou corrupção de estado |
| Exceções/RTL | Dispatcher existe, mas handlers centrais ainda estão incompletos | **P0** | Faults legítimos podem terminar em bugcheck/assert |
| Syscalls | Entrada AMD64 monta parâmetros, mas `KiSystemService` permanece não implementado | P1 | Sistema pode iniciar sem oferecer execução normal de syscalls |
| SMP AMD64 | `KeStartAllProcessors` e `HalStartNextProcessor` não implementados | P1 | O caminho efetivo é uniprocessador |
| ACPI moderno | `acpi_new`/uACPI existe, mas não é incluído pelo build principal | P1 | O backend moderno não é o backend ativo |
| USB moderno | EHCI/OHCI/UHCI estão presentes; não há driver xHCI/USB 3 no snapshot | P1 | Hardware USB contemporâneo fica sem caminho nativo evidente |
| RosBE | Script Windows define alvo AMD64, mas o pacote Unix fornecido contém somente Base-i386 | **P0** | A reprodução do build AMD64 fica comprometida |

## 2. Proveniência, limites e método

Os arquivos foram descompactados em uma área de auditoria separada e tratados como dados. O snapshot não contém diretórios `.git` nos níveis examinados; portanto, não é possível atribuir os arquivos a um commit, branch ou tag específica. O relatório usa os caminhos e linhas do snapshot local como evidência primária, enquanto os links de referência apontam para os caminhos oficiais dos projetos.

| Artefato | SHA-256 | Tamanho |
|---|---|---:|
| `reactos-master.zip` | `af60b699fdeb548ffc53d557837b80b8ac0158512c886b6d396f1875b6200937` | 112.404.148 bytes |
| `RosBE-master.zip` | `72670a78d2534c9ba5206bfae35d4f5644dab43b18a9b1c1d068386e226f77c7` | 1.056.114 bytes |

A varredura foi estática. Foram enumerados arquivos, diretórios específicos de arquitetura, manifestos CMake/RosBE e referências a macros arquiteturais, `TODO`, `FIXME`, `UNIMPLEMENTED`, `ASSERT(FALSE)` e conversões ponteiro–inteiro. Esses contadores são **indicadores de triagem**, não provas automáticas de bugs: uma conversão explícita para `ULONG_PTR`, por exemplo, pode ser correta, enquanto um cast de ponteiro para tipo de 32 bits pode ser perigoso. Cada candidato crítico precisa de análise de fluxo e compilação com os avisos apropriados.

## 3. Inventário estrutural dos alvos solicitados

A árvore principal possui os quatro subsistemas examinados. O número de arquivos inclui fontes, headers, manifestos, recursos e arquivos de build; ele não representa linhas de código.

| Subárvore | Arquivos | Tamanho descompactado | Diretórios AMD64 relevantes |
|---|---:|---:|---|
| `ntoskrnl` | 473 | 11 MB | `include/internal/amd64`, `ke/amd64`, `mm/amd64`, `ps/amd64`, `kd64/amd64`, `kdbg/amd64` |
| `hal` | 147 | 2,8 MB | `halx86/smp/amd64` |
| `boot` | 342 | 5,1 MB | `freeldr/.../arch/amd64`, `arch/uefi/amd64`, `ntldr/arch/amd64` |
| `drivers` | 2.581 | 49 MB | poucos arquivos nomeados AMD64; predominância de fontes compartilhadas |
| **Total** | **3.543** | **67,9 MB** | — |

A cobertura nomeada AMD64 está concentrada no kernel e no bootloader. O `drivers` contém 1.212 arquivos C, 771 headers e 138 fontes C++, mas somente uma pequena fração possui referências nominais a AMD64; isso não implica automaticamente incompatibilidade, pois a maior parte dos drivers WDM é compartilhada entre arquiteturas. O risco principal nos drivers é a disciplina de tipos, DMA, recursos PCI/ACPI e contratos de barramento, não a existência de um diretório `amd64` por driver.

## 4. Caminho de compilação AMD64

O `CMakeLists.txt` raiz exige que `ARCH` seja explicitamente definido como `i386`, `amd64`, `arm` ou `arm64`. Para AMD64, ele registra `_M_AMD64`, `_M_X64`, `_AMD64_`, `__x86_64__` e `_WIN64`, ativa assembly e escolhe a tabela de endereços-base de 64 bits. O próprio arquivo avisa que um CMake que não seja o customizado do RosBE pode causar problemas, e exige Bison e Flex durante a configuração [1].

O manifesto do kernel seleciona cinco unidades assembly AMD64, múltiplas unidades C específicas de `ke/amd64`, `mm/amd64` e `ps/amd64`, além de `kd64/amd64/kdx64.c`. Entretanto, a mesma lista AMD64 ainda inclui `ntoskrnl/config/i386/cmhardwr.c`, `ntoskrnl/mm/i386/page.c`, `ntoskrnl/kd/i386/kdserial.c` e `ntoskrnl/kdbg/i386/i386-dis.c`. Essa herança pode ser deliberada para código comum, mas deve ser classificada arquivo a arquivo antes de qualquer tentativa de “limpeza” arquitetural [2].

O HAL AMD64 continua sendo construído a partir de `halx86`. O alvo `hal` usa componentes `generic`, `acpi`, `up` e `apic`; o alvo `halmp` usa `generic`, `acpi`, `smp` e `apic`. O componente SMP seleciona `smp/amd64/apentry.S` e `smp/amd64/spinup.c`, mas a função `HalStartNextProcessor` retorna `FALSE` sem realizar a partida de um AP. O problema, portanto, não é apenas de seleção CMake: falta o mecanismo de bring-up SMP [3].

No FreeLoader, o bloco AMD64 adiciona `arch/amd64/misc.S`, porém ainda puxa `arch/i386/i386bug.c` e `arch/i386/ntoskrnl.c`. No caminho UEFI há uma limitação explícita: o loader mapeia somente 1 GiB e força o `uefildr` para a image base `0x10000`. Essa decisão deve ser considerada uma restrição operacional do boot, não uma mera preferência de linker [4].

### Gargalos de build identificados

| Gargalo | Evidência | Impacto |
|---|---|---|
| Toolchain customizado esperado | CMake raiz emite aviso quando não é o CMake ReactOS/RosBE | Pode gerar regras ou flags incompatíveis |
| Dependências de geração | `find_package(BISON REQUIRED)` e `find_package(FLEX REQUIRED)` | Configuração não inicia sem Bison/Flex |
| Cross-compiler ausente | Não há `x86_64-w64-mingw32-gcc` ou `i686-w64-mingw32-gcc` no ambiente | Não foi possível validar ABI PE/COFF |
| RosBE-Windows rígido | Script AMD64 exige host `MINGW32` e uma string exata de GCC 8.1.0 | Instalação é sensível ao ambiente e à versão do host |
| Inconsistência de versões documentadas | Cabeçalho do script fala em GCC 8.4.0; a checagem exige GCC 8.1.0 | Reprodutibilidade deve ser resolvida antes de compilar |
| RosBE-Unix incompleto no pacote | Há somente `Base-i386`; `charch` retorna para i386 quando não encontra `amd64/version.sh` | `charch amd64` não seleciona um toolchain AMD64 neste pacote |

A tentativa de configuração foi deliberadamente limitada ao CMake, sem compilação. Ela não pôde ser executada: o sandbox não possui `cmake`, `ninja`, `gcc`, `clang`, `bison`, `flex` nem os cross-compilers MinGW. Assim, **não há log de erro de compilação do ReactOS nesta fase**; há apenas a constatação reproduzível de que o ambiente necessário não está instalado.

## 5. Arquivos que exigem intervenção imediata antes de alterações amplas

A prioridade abaixo é baseada no risco de impedir o boot, no acoplamento ao caminho AMD64 e na presença de falhas explícitas. Nenhum arquivo desta tabela foi alterado.

| Prioridade | Arquivo | Evidência observada | Motivo da intervenção |
|---|---|---|---|
| P0 | `boot/freeldr/freeldr/ntldr/arch/amd64/winldr.c` | `FIXME` para PTEs físicos e PDEs do HAL; cópia do IDT comentada; falha de page tables sem bugcheck; `MempUnmapPage` vazio | É o contrato de memória e contexto imediatamente anterior ao kernel |
| P0 | `ntoskrnl/ke/amd64/kiinit.c` | Features large/global/MTRR/PAT apenas reportadas; `RspBase` marcado `FIXME`; `KeNumberProcessors++` marcado `FIXME` | Centraliza CPU 0, PCR, TSS, MSRs, NX e entrada do kernel |
| P0 | `ntoskrnl/mm/amd64/init.c` | `UNIMPLEMENTED` para limite percentual do nonpaged pool; `LoaderBad` termina em `ASSERT(FALSE)`; construção manual do PFN DB | Qualquer erro de layout ou descritor pode falhar no bootstrap da memória |
| P0 | `ntoskrnl/ke/amd64/except.c` | `KeRaiseUserException` e `KiNpxNotAvailableFaultHandler` não implementados; GPF/IRET contêm `UNIMPLEMENTED`/`ASSERT(FALSE)`; stack overflow e NX têm `FIXME` | Faults legítimos não podem ser tratados como caminho estável |
| P1 | `ntoskrnl/ke/amd64/traphandler.c` | `KiSystemService` termina em `UNIMPLEMENTED` e `__debugbreak`; validação de contagem de parâmetros usa assert | Afeta a execução de syscalls após o boot |
| P1 | `ntoskrnl/ke/amd64/mproc.c` | `KeStartAllProcessors` é somente `UNIMPLEMENTED` | Demonstra que SMP AMD64 não está fechado |
| P1 | `hal/halx86/smp/amd64/spinup.c` | `HalStartNextProcessor` retorna `FALSE` | Impede o handoff HAL–kernel para APs |
| P1 | `boot/freeldr/freeldr/CMakeLists.txt` | Alvo AMD64 ainda inclui duas fontes i386 | Deve ser validado como herança intencional ou acoplamento indevido |
| P1 | `ntoskrnl/ntos.cmake` | Fontes AMD64 misturadas com `config/i386`, `mm/i386`, `kd/i386` e `kdbg/i386` | Primeiro ponto para separar código compartilhado de dependência arquitetural |
| P1 | `drivers/bus/CMakeLists.txt` | Inclui `acpi`, mas não inclui `acpi_new` | O stack uACPI moderno não é o backend ativo |
| P1 | `drivers/bus/acpi_new/CMakeLists.txt` | Compila biblioteca uACPI e `main.c`, mas não é referenciado pelo manifesto principal | Deve virar backend selecionável antes de substituir o ACPI legado |
| P1 | `drivers/usb/CMakeLists.txt` | EHCI/OHCI/UHCI; `usbstor_new` comentado; nenhum xHCI | Não há caminho de controlador USB 3/xHCI no build atual |
| P0 | `RosBE-Windows/Buildtoolchain/buildtoolchain-mingw32-amd64.sh` | Alvo `x86_64-w64-mingw32`, host MSYS2 MINGW32, GCC host fixado em 8.1.0, `--disable-multilib` | Sem toolchain reproduzível, qualquer correção C/C++ fica sem validação |
| P0 | `RosBE-Unix/Base-i386/scripts/rosbelibrary.sh` e layout do pacote | `change_architecture` só aceita arquitetura que possua `version.sh`; pacote fornecido só possui `scripts/i386` | A variante Unix entregue não seleciona AMD64 |

## 6. Diagnóstico detalhado do boot e do kernel AMD64

### 6.1 Handoff de paginação e contexto de CPU

`winldr.c` aloca a PML4 e cria um self-map recursivo, mas deixa em aberto a origem dos PTEs físicos e o mapeamento das PDEs do espaço HAL. `WinLdrMapSpecialPages` cria estruturas para a área HAL sem validar todas as devoluções. A função de unmapping é vazia, o que torna impossível desfazer de modo controlado um mapeamento temporário caso uma etapa posterior falhe.

O caminho de GDT/IDT é especialmente sensível. O loader aloca GDT+IDT, zera a região e instala o descritor, mas a cópia da IDT anterior está comentada. Isso significa que o próximo ciclo deve provar, em ordem, que as entradas são preenchidas pelo kernel antes de qualquer interrupção habilitada e que o IDT carregado pelo loader não é usado como se estivesse funcional. O TSS também é alocado sem um tratamento de falha equivalente ao da GDT+IDT.

Há ainda um ponto que merece auditoria de representação física: o endereço do APIC é obtido de `MsrValue.LowPart`, descartando o `HighPart`. Embora muitas plataformas mantenham o LAPIC abaixo de 4 GiB, a rotina deve expressar e validar a largura física suportada, em vez de depender de truncamento implícito. Essa alteração, se necessária, só deve ser feita após confirmar os tipos de `LARGE_INTEGER`, `PHYSICAL_ADDRESS` e `HARDWARE_PTE` usados pelo loader.

### 6.2 Inicialização de CPU, PCR, TSS e stack

`KiInitMachineDependent` reconhece large pages, global pages, MTRR e PAT, mas apenas imprime que o suporte ainda não é usado. A lista `REQUIRED_FEATURE_BITS` inclui vários desses recursos; portanto, há uma diferença entre “o processador possui a feature” e “o kernel está pronto para operar corretamente com ela”. Essa diferença deve ser eliminada por contrato: ou a feature deixa de ser requisito, ou a ativação/uso precisa ser implementada e testada.

`KiInitializePcr` deriva `RspBase` diretamente de `Tss->Rsp0`, marcado como `FIXME`, e o TSS usa uma I/O map base fixa sem inicialização documentada do mapa. O startup do processador 0 também reaproveita o GDT/IDT/TSS preparados pelo loader. Esse acoplamento torna o boot sensível à representação dos descritores e à identidade entre endereços físicos e virtuais após a troca de CR3.

O contador `Cpu = KeNumberProcessors++` está marcado como temporário. Em uma configuração SMP, isso não é uma operação suficiente para alocação segura de índices de CPU; em uma configuração uniprocessador, mascara o fato de que o caminho de AP não está implementado. A correção deve ser precedida por uma decisão explícita de política: primeiro estabilizar UP AMD64 e só depois ativar SMP, ou fechar simultaneamente o protocolo de AP startup.

### 6.3 Memória virtual e PFN database

A inicialização AMD64 usa quatro níveis de paginação, recria mapeamentos do espaço de sistema, constrói nonpaged pool e percorre os descritores de memória do loader. A estrutura existe, porém falhas que deveriam ser classificadas e tratadas ainda derrubam o processo com asserts. O caso `LoaderBad` chama `ASSERT(FALSE)`, a política `MmMaximumNonPagedPoolPercent` chama `UNIMPLEMENTED` e o atributo de cache das páginas livres está acompanhado de uma dúvida sobre o valor correto.

O primeiro ciclo de correção não deve tentar otimizar large pages, global pages ou cache attributes simultaneamente. Ele deve estabelecer invariantes observáveis: todas as páginas de page tables usadas pelo kernel estão descritas no PFN DB; cada range de memória do loader é tratado de forma total; todo endereço passado a `MiAddressTo*` está canonicamente representado; e cada `MxGetNextPage` tem uma resposta de falha que não deixa uma PTE parcialmente publicada.

### 6.4 Exceções, RTL e syscalls

A IDT AMD64 é construída em `KeInitExceptions`, com offsets de 64 bits divididos entre as partes low/middle/high. O dispatcher de exceções converte trap frame em `CONTEXT`, tenta encaminhar faults de user mode e usa SEH2 para sondar a pilha. Contudo, a falta de tratamento para stack overflow, NX fault e `KeRaiseUserException`, combinada com o caminho de GPF que termina em assert, impede considerar esse subsistema completo.

O caminho de syscall também deve ser separado do bring-up inicial. `KiSystemCallHandler` decodifica o número do serviço e copia parâmetros, mas `KiSystemService` permanece explicitamente não implementado. Além disso, a contagem de parâmetros tem uma proteção por `ASSERT(FALSE)` para valores inesperados. Antes de qualquer refatoração, é necessário confirmar o layout de `KTRAP_FRAME`, a convenção de stack alignment de 16 bytes, a posição do return address e a política de sondagem da memória de usuário.

## 7. Diagnóstico da camada de drivers e hardware

A árvore de drivers é grande e predominantemente compartilhada entre arquiteturas. A análise identificou 384 arquivos sob `drivers/bus`, 271 sob `drivers/storage`, 106 sob `drivers/usb`, 26 sob `drivers/hid`, 691 sob `drivers/network` e 537 sob `drivers/filesystems`. O número elevado de conversões ponteiro–inteiro encontrado por heurística — 2.472 ocorrências em drivers — deve ser tratado como backlog de auditoria, não como contagem de bugs confirmados.

### 7.1 ACPI

O backend legado `drivers/bus/acpi` é o que aparece no manifesto `drivers/bus/CMakeLists.txt`. Em paralelo, `drivers/bus/acpi_new` contém uma biblioteca uACPI, `uacpiosl.c`, `main.c`, INF e recursos, mas não é adicionado pelo build principal. A oportunidade correta é criar uma interface de backend que preserve o contrato PnP/resource/power atual e permita selecionar uACPI em configuração controlada. A substituição direta do legado, sem uma ponte de compatibilidade e sem testes de namespace, seria prematura.

### 7.2 USB

O manifesto USB ativa `usbd`, `usbehci`, `usbhub`, `usbohci`, `usbport`, `usbstor` e `usbuhci`; `usbstor_new` está comentado. Não foram encontrados arquivos ou módulos nomeados `xhci` ou `usb3` no snapshot. Há muitos `TODO`/`FIXME` em `usbport`, `usbhub`, EHCI, OHCI, UHCI, armazenamento e áudio. O caminho moderno deve começar por uma abstração de host-controller e DMA que preserve URB e USBPORT, seguida de um miniport xHCI separado; não se deve misturar essa mudança com a troca do backend ACPI.

### 7.3 PCI, DMA e storage

Os diretórios PCI e storage já possuem pontos de entrada para recursos e DMA, mas o inventário mostra pouca cobertura explícita de MSI-X, SR-IOV e IOMMU. Isso não prova ausência completa das APIs, mas indica que a modernização deve começar por contratos comuns: descrição de BARs e recursos traduzidos por ACPI/PCI, endereços físicos com largura explícita, mapeamento DMA coerente e interrupções MSI/MSI-X com fallback seguro.

### 7.4 Arquitetura de drivers recomendada

A ponte de modernização deve ser incremental. Primeiro, deve existir uma camada comum de contextos, filas, cancelamento, DMA e recursos, com tipos `PHYSICAL_ADDRESS`, `ULONG_PTR`, `SIZE_T` e alinhamento explicitamente verificados. Depois, os barramentos devem expor capacidades modernas sem obrigar cada driver legado a conhecer detalhes de ACPI, IOMMU ou xHCI. A adoção de uma infraestrutura equivalente a WDF pode ser estudada posteriormente; nesta fase, implementar uma camada WDF completa seria um projeto independente e não um “refactor” cirúrgico.

## 8. Plano de intervenção para a Fase 2, sem aplicar ainda

A sequência segura é primeiro tornar o ambiente reprodutível, depois obter falhas de compilação reais e somente então editar. O primeiro build deve usar `ARCH=amd64` em uma árvore de saída limpa, com configuração mínima focada em `boot`, `hal` e `ntoskrnl`. Os avisos devem incluir conversões ponteiro–inteiro, alinhamento, truncamento e protótipos incompatíveis; a lista exata depende do GCC/Clang efetivamente suportado pelo RosBE.

A primeira correção de código deve ser um contrato de handoff testável no loader: validar alocações, mapear e registrar PML4/PDP/PDE/PTE, publicar GDT/IDT/TSS com endereços canônicos e falhar de maneira explícita. Em seguida, o kernel deve validar `CR3`, descritores e PCR antes de habilitar interrupções. Só depois devem ser ajustados PFN database, pool e dispatch de exceções.

Nenhum patch deve ser aplicado a `winldr.c`, `kiinit.c`, `mm/amd64/init.c` ou `except.c` antes de registrar, para cada alteração, o invariante preservado, a largura dos tipos envolvidos, a condição de falha e o teste correspondente. O objetivo imediato não é “modernizar todo o kernel”, mas obter um caminho UP AMD64 determinístico e observável. O SMP, xHCI e a ativação de uACPI devem permanecer fora desse primeiro patchset.

## 9. Estado da Fase 1

A Fase 1 está concluída no escopo solicitado: os repositórios foram descompactados, as árvores `/ntoskrnl`, `/hal`, `/boot` e `/drivers` foram mapeadas, o caminho AMD64 foi rastreado até os manifestos de build, os gargalos foram classificados e os arquivos de intervenção imediata foram listados. **Não houve alteração de código-fonte, geração de patch ou remoção de arquivos.**

O próximo passo tecnicamente responsável é preparar ou fornecer um RosBE funcional para obter o primeiro conjunto de erros de compilação AMD64. Sem essa etapa, qualquer correção de tipos ou alinhamento seria apenas uma hipótese estática. A análise de Fase 2 pode começar estaticamente, mas a afirmação de “subida limpa” só deve ser feita após configuração, compilação, boot instrumentado e teste de regressão.

## Referências

[1]: https://github.com/reactos/reactos/blob/master/CMakeLists.txt "ReactOS — CMakeLists.txt raiz"
[2]: https://github.com/reactos/reactos/blob/master/ntoskrnl/ntos.cmake "ReactOS — manifesto de fontes do ntoskrnl"
[3]: https://github.com/reactos/reactos/blob/master/hal/halx86/smp.cmake "ReactOS — seleção de fontes SMP do HAL"
[4]: https://github.com/reactos/reactos/blob/master/boot/freeldr/freeldr/uefi.cmake "ReactOS — build UEFI do FreeLoader"
[5]: https://github.com/reactos/reactos/blob/master/boot/freeldr/freeldr/ntldr/arch/amd64/winldr.c "ReactOS — preparação de máquina AMD64 no loader"
[6]: https://github.com/reactos/reactos/blob/master/ntoskrnl/ke/amd64/kiinit.c "ReactOS — inicialização AMD64 do kernel"
[7]: https://github.com/reactos/reactos/blob/master/ntoskrnl/mm/amd64/init.c "ReactOS — inicialização de memória AMD64"
[8]: https://github.com/reactos/reactos/blob/master/ntoskrnl/ke/amd64/except.c "ReactOS — exceções AMD64"
[9]: https://github.com/reactos/reactos/blob/master/drivers/bus/CMakeLists.txt "ReactOS — manifesto principal de barramentos"
[10]: https://github.com/reactos/reactos/blob/master/drivers/bus/acpi_new/CMakeLists.txt "ReactOS — integração uACPI"
[11]: https://github.com/reactos/reactos/blob/master/drivers/usb/CMakeLists.txt "ReactOS — manifesto USB"
[12]: https://github.com/reactos/RosBE/blob/master/RosBE-Windows/Buildtoolchain/buildtoolchain-mingw32-amd64.sh "RosBE — construtor do toolchain AMD64 Windows"
[13]: https://github.com/reactos/RosBE/blob/master/RosBE-Unix/Base-i386/scripts/rosbelibrary.sh "RosBE — seleção de arquitetura Unix"
