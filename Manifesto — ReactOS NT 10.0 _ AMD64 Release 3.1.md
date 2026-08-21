# Manifesto — ReactOS NT 10.0 / AMD64 Release 3.1

**Contribuição:** Liandro Lopes <anjoleandrolopes@gmail.com>  
**Data:** 2026-08-21 UTC  
**Estado geral:** BUILD PASS; HARDENING STATIC PASS; RUNTIME NOT_RUN

## Artefatos principais

| Artefato | Caminho | Tamanho | SHA-256 | Estado |
|---|---|---:|---|---|
| ISO AMD64 | `build-reactos-nt10-amd64/bootcd.iso` | 312.475.648 bytes | `50e86dd2bb2367f6a08635277f652f5a32267941e0a02c2eaa063a05a0aa3c01` | PASS — gerada pelo bootcd |
| Kernel UP | `build-reactos-nt10-amd64/ntoskrnl/ntoskrnl.exe` | 2.381.835 bytes | `c79aaab5d6901c8ba244609442c1b31c092642bcae30293ceb639373f1dc6747` | PASS — link concluído |
| Kernel SMP | `build-reactos-nt10-amd64/ntoskrnl/ntkrnlmp/ntkrnlmp.exe` | 2.391.264 bytes | `beda311b8a6f127f01028cbc5cac28d70739733e5e0cf2b5bc2c1c7f28d1f2d2` | PASS — link concluído |
| Code Integrity | `build-reactos-nt10-amd64/drivers/crypto/ci/ci.sys` | 35.012 bytes | `bc2ec9306e8fd7b18816527a64ced2dc27afe24e3777676c4b13ec7858662a99` | PASS — link concluído |
| Patch | `release31/reactos-nt10-amd64-release31-security.patch` | 17.642 bytes | `9b5ca9aa6ed96ac21780207e14086d2fea0001cbfd797b92542d290d63928c0e` | PASS — escopo auditável |

## Arquivos de evidência

| Arquivo | Conteúdo |
|---|---|
| `release31-final-bootcd-build.log` | Log integral do `ninja -j2 bootcd`. |
| `release31-final-validation.txt` | Contagens de erros/warnings, autoria, tamanhos, hashes e runtime. |
| `RELEASE_3_1_FINAL_SECURITY_REPORT.md` | Relatório técnico completo. |
| `CHANGELOG_RELEASE_3_1.md` | Changelog público. |

## Escopo de código

| Arquivo | Alteração |
|---|---|
| `ntoskrnl/ke/amd64/traphandler.c` | Canonicalidade de `UserRsp`, limites de user-mode, tabela de serviços e parâmetros bounded. |
| `ntoskrnl/mm/ARM3/virtual.c` | Autoria e documentação da janela local exception-safe `STAC`/`CLAC`. |
| `ntoskrnl/ke/amd64/kiinit.c` | Publicação coerente da política NX com `KF_NX_ENABLED`/EFER.NXE. |
| `ntoskrnl/mm/ARM3/expool.c` | Sanitização `0xDD` em checked build com tamanho de payload bounded. |
| `drivers/crypto/ci/ci.c` | Validação estrutural PE32+ AMD64 e limites raw/virtuais das seções. |

Todos os cinco arquivos contêm:

```c
/* Release 3.1 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */
```

A auditoria final encontrou `missing_author_count=0`.

## Estados de validação

| Critério | Estado | Evidência/limite |
|---|---|---|
| Compilação dos kernels AMD64 | PASS | `ntoskrnl.exe` e `ntkrnlmp.exe` linkados. |
| Compilação do `ci.sys` | PASS | Target `ci` linkado sem erro. |
| Build completo `bootcd` | PASS | `ninja -j2 bootcd` concluído. |
| Erros de compilação/link | PASS | `0` no log final. |
| Warnings | PASS COM RESSALVA | 4 warnings não fatais de geração ISO/nomes ISO-9660 longos. |
| Auditoria de autoria | PASS | `missing_author_count=0`. |
| Boot QEMU | NOT_RUN | `qemu-system-x86_64` ausente. |
| Teste físico de SMEP/SMAP/NXE | NOT_RUN | Sem CPU/VM de runtime disponível nesta execução. |
| CFG/KASLR/IOMMU/HVCI/W^X global | NÃO PROMOVIDO | Fora do escopo funcional desta entrega. |

## Integridade e autoria

Este manifesto não transforma validação estática em validação de runtime. A ISO é um artefato de build, não uma prova de que cada mitigação foi exercitada em hardware. Os créditos históricos upstream foram preservados; a contribuição desta etapa pertence a **Liandro Lopes**.
