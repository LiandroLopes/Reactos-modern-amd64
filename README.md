# ReactOS NT 10.0 / AMD64 - Modernized Release

Repositório oficial do release técnico de modernização do núcleo e do subsistema Win32 do ReactOS para a arquitetura **AMD64 (x86_64)**, com foco em compatibilidade com os padrões do **Windows 10 / NT 10.0 (Build 19045)**.

---

## 📌 Sobre o Projeto

Este repositório consolida refatorações e extensões na arquitetura de 64 bits do ReactOS, com foco em:

* Correção de limitações relacionadas a ponteiros e memória física acima de 4 GiB.
* Melhorias de segurança baseadas em recursos de hardware AMD64.
* Preparação para DEP/NX, SMEP e SMAP.
* Suporte estrutural a PCIe ECAM através de ACPI MCFG.
* Melhorias de compatibilidade com componentes e aplicações modernas.
* Estruturas preparatórias (*scaffolds*) para subsistemas modernos.

> **Nota:** componentes classificados como *scaffold*, *discovery-only* ou *preparação* não devem ser interpretados como implementações completas de drivers ou subsistemas.

---

## 📊 Inventário de Artefatos de Release

* **Imagem ISO Bootável (`bootcd.iso`):** 312.475.648 bytes (312 MB)

  * **SHA-256:** `cc099357d50ba0be455e6558c983a9f9985a94a839bd7d4ebbc2851ab2c5a93a`
* **Patch Consolidado Unificado (`reactos-nt10-amd64-release.patch`):** 228.947 bytes (6.356 linhas)

  * **SHA-256:** `cb8fb1eabef77fbd98ddc5ac9dcf96e9340ef580e6e3f7418b74866f959fb1fe`
* **Documentação de Arquitetura (`ARCHITECTURE_NT10_X64.md`):** guia técnico de engenharia e compilação.

---

## 🛠️ Principais Melhorias Arquiteturais

### 1. Loader e Memória de 64 Bits

* Correções relacionadas a truncamentos de PFNs em 64 bits no `FreeLdr`.
* Ajustes defensivos no banco de dados PFN.
* Ajustes no dimensionamento do `NonPagedPool`.
* Sanitização de blocos de memória liberados com o padrão `0xDD` em builds de depuração.

### 2. Identidade e Compatibilidade NT 10.0

* Sincronização da versão exposta no PEB e `SharedUserData`.
* Atualização de `CurrentBuildNumber` para `19045`.
* Ajustes relacionados a `RtlGetVersion`.
* Implementação de APIs de mitigação de processos:

  * `GetProcessMitigationPolicy`
  * `SetProcessMitigationPolicy`

> **Importante:** NT 10.0 / Build 19045 é o **alvo de compatibilidade** deste projeto. Isso não significa compatibilidade completa com todo o Windows 10 19045.

### 3. Hardening de Segurança — CPU e Kernel

* Ativação condicional do `EFER.NXE`.
* Ativação de `CR4.SMEP` quando suportado pela CPU.
* Helpers `STAC/CLAC` para acessos protegidos à memória de usuário.
* Validações de endereços canônicos.
* Validação de limites no dispatcher de syscalls.
* Proteções contra overflow no cálculo de parâmetros.
* Sanitização de memória liberada em builds de depuração.

### 4. Barramentos e Armazenamento Modernos

* Suporte estrutural a PCIe ECAM através de ACPI MCFG.
* Sondagem de BARs de 64 bits.
* Preparação para DMA de 64 bits.
* Estruturas de descoberta para NVMe.
* Estruturas de descoberta para USB 3.x / xHCI / UASP.

> **Status:** NVMe e xHCI/UASP atualmente devem ser considerados *discovery-only scaffolds*, e não drivers completos.

### 5. Subsistemas e Runtimes

* Estruturas para rede IPv4/IPv6.
* Componentes relacionados a TLS.
* Estruturas de integração com `fltmgr.sys`.
* Notificações estendidas de criação de processos.
* Validação estrutural de imagens PE32+.
* Ferramentas de diagnóstico.
* Estruturas preparatórias para Direct2D, DirectWrite, Direct3D 11/12, Vulkan e WDDM.

> **Status:** os componentes gráficos modernos permanecem classificados como *scaffolds estruturais* enquanto não houver validação funcional completa.

---

## 🧪 Estado de Validação

| Área                             | Estado                             |
| -------------------------------- | ---------------------------------- |
| Build AMD64                      | 🟢 Comprovado                      |
| Dispatcher AMD64                 | 🟢 Implementação concreta          |
| Validação de parâmetros          | 🟢 Implementada                    |
| NXE / DEP                        | 🟢 Implementado / runtime pendente |
| SMEP                             | 🟢 Implementado / runtime pendente |
| SMAP                             | 🟡 Preparação parcial              |
| Pool poisoning                   | 🟢 Implementado em DBG             |
| PE32+ validation                 | 🟢 Implementação estrutural        |
| PCIe ECAM                        | 🟡 Runtime pendente                |
| NVMe                             | 🟠 Scaffold                        |
| xHCI / UASP                      | 🟠 Scaffold                        |
| WDDM                             | 🟠 Scaffold                        |
| Direct3D                         | 🟠 Scaffold                        |
| Vulkan                           | 🟠 Scaffold                        |
| Boot em QEMU                     | 🔴 Ainda não validado              |
| Hardware físico                  | 🔴 Ainda não validado              |
| Compatibilidade completa NT 10.0 | 🔴 Não comprovada                  |

---

## 📋 Auditoria Técnica

A Release 3.1 passou por uma auditoria técnica do código, build, segurança AMD64 e estado dos componentes.

➡️ [Ver Auditoria Técnica Final — Release 3.1](docs/reports/06-final-audit-release-3.1.md)

A auditoria distingue entre funcionalidades implementadas, funcionalidades compiladas, funcionalidades que ainda precisam de validação em runtime e componentes classificados como *scaffold*.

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
```

## 🔬 Próximas Etapas

1. Validar o boot em QEMU.
2. Criar testes automatizados para NXE/DEP e SMEP.
3. Validar PCIe ECAM e ACPI MCFG.
4. Testar o dispatcher de syscalls com entradas inválidas.
5. Expandir a implementação de armazenamento NVMe.
6. Expandir xHCI/UASP.
7. Aumentar a cobertura de compatibilidade NT 10.0.
8. Substituir gradualmente scaffolds por implementações funcionais.

---

## 🤖 Uso de Inteligência Artificial

Ferramentas de Inteligência Artificial foram utilizadas como **assistência durante o desenvolvimento, análise, refatoração, debugging e documentação**.

A utilização de IA não substitui a necessidade de revisão, compilação, testes e validação técnica.

O código publicado neste repositório deve ser avaliado por sua implementação, reprodutibilidade e comportamento técnico.

---

## 📜 Status do Projeto

Este projeto é uma **linha experimental de modernização do ReactOS para AMD64**, destinada a pesquisa, desenvolvimento, testes e colaboração.

As funcionalidades devem ser consideradas de acordo com o estado de validação documentado neste repositório.

Contribuições, testes, revisão técnica e críticas construtivas são bem-vindos.
