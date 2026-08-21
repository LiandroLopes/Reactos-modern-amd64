# ReactOS NT 10.0 / AMD64 - Modernized Release

Repositório oficial do release técnico de modernização do núcleo e do subsistema Win32 do ReactOS para a arquitetura **AMD64 (x86_64)**, elevando a compatibilidade para os padrões do **Windows 10 / NT 10.0 (Build 19045)**.

---

## 📌 Sobre o Projeto
Este repositório consolida refatorações profundas na arquitetura de 64 bits do ReactOS, resolvendo limitações históricas de truncamento de ponteiros e memória física acima de 4 GiB, adicionando mitigações de segurança de CPU por hardware (DEP/NX, SMEP, SMAP), suporte a barramentos modernizados via PCIe ECAM (ACPI MCFG) e stubs de compatibilidade para navegadores, antivírus e softwares modernos.

---

## 📊 Inventário de Artefatos de Release

* **Imagem ISO Bootável (`bootcd.iso`):** 312.475.648 bytes (312 MB)
  * **SHA-256:** `cc099357d50ba0be455e6558c983a9f9985a94a839bd7d4ebbc2851ab2c5a93a`
* **Patch Consolidado Unificado (`reactos-nt10-amd64-release.patch`):** 228.947 bytes (6.356 linhas)
  * **SHA-256:** `cb8fb1eabef77fbd98ddc5ac9dcf96e9340ef580e6e3f7418b74866f959fb1fe`
* **Documentação de Arquitetura (`ARCHITECTURE_NT10_X64.md`):** Guia técnico completo de engenharia e compilação.

---

## 🛠️ Principais Melhorias Arquiteturais

1. **Loader e Memória de 64 Bits:**
   - Correção de truncamentos de PFNs em 64 bits no `FreeLdr` (`winldr.c`).
   - Ajustes defensivos no banco de dados PFN e no dimensionamento do *NonPagedPool*.
   - Sanitização de blocos de memória liberados com o padrão `0xDD` em builds de depuração.

2. **Identidade NT 10.0 Unificada:**
   - Sincronização da versão exposta no PEB, `SharedUserData`, registro (`CurrentBuildNumber = 19045`) e `RtlGetVersion`.
   - Implementação de APIs de mitigação de processos em `kernel32.dll` (`GetProcessMitigationPolicy` / `SetProcessMitigationPolicy`).

3. **Hardening de Segurança (CPU & Kernel):**
   - Ativação real do bit `EFER.NXE` (DEP via hardware) e `CR4.SMEP`.
   - Bracketing exception-safe com janelas `STAC/CLAC` para cópias seguras de memória (preparação SMAP).
   - Validações estritas de pilhas de usuário e limites de ponteiros no dispatcher de syscalls (`KiSystemCallHandler`).

4. **Barramentos e Armazenamento Modernos:**
   - Suporte a espaço de configuração estendido de 4 KiB via PCIe ECAM (tabela ACPI MCFG).
   - Sondagem correta de BARs de 64 bits e alocação de DMA de 64 bits no driver `StorPort`.
   - Inclusão dos scaffolds de drivers discovery-only para **NVMe M.2** e **USB 3.x (xHCI/UASP)**.

5. **Subsistemas e Runtimes:**
   - Pilha de rede dual-stack IPv4/IPv6 com LwIP integrado e suporte a TLS 1.2/1.3 no `schannel.dll`.
   - Minifiltros de antivírus (`fltmgr.sys`), notificações de processos estendidas (`PsSetCreateProcessNotifyRoutineEx`) e validadores PE32+ (`ci.sys`).
   - Abas de E/S e memória atualizadas no Gerenciador de Tarefas (`taskmgr.exe`) e inclusão das ferramentas de diagnóstico `msinfo32.exe` e `dxdiag.exe`.
   - Scaffolds estruturais para Direct2D, DirectWrite, Direct3D 11/12, Vulkan e WDDM (`dxgkrnl.sys`).

---

## ⚙️ Guia Rápido de Compilação

Para recompilar a imagem ISO a partir da árvore e do patch fornecidos:

```bash
# Aplicar o patch consolidado em uma árvore limpa
patch -p1 < reactos-nt10-amd64-release.patch

# Configurar com CMake e Ninja
mkdir -p build-reactos-nt10-amd64
cd build-reactos-nt10-amd64
cmake -G Ninja \
  -DARCH=amd64 \
  -DREACTOS_NT_COMPAT_BUILD=19045 \
  -DDLL_EXPORT_VERSION=0xA00 \
  -DSTACK_PROTECTOR=OFF \
  -DSYSCALL_STACK_PROTECTOR=ON \
  ../reactos-master

# Compilar a ISO de boot
ninja bootcd

```text
# Compilar a ISO de boot
ninja bootcd

## 📋 Auditoria Técnica

A Release 3.1 passou por uma auditoria técnica do código, build, segurança AMD64 e estado dos componentes.

➡️ [Ver Auditoria Técnica Final — Release 3.1](docs/reports/06-final-audit-release-3.1.md)
](https://github.com/LiandroLopes/Reactos-modern-amd64/blob/main/README.md)
