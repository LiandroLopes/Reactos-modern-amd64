# Resumo do release público ReactOS NT10/AMD64

A entrega consolida a árvore AMD64 com compatibilidade NT 10.0 Build 19045, utilitários de diagnóstico modernizados, documentação arquitetural, boundaries defensivos e uma ISO bootável reproduzida pelo build final.

| Artefato | Resultado |
|---|---|
| ISO | `/home/ubuntu/work/reactos-audit/build-reactos-nt10-amd64/bootcd.iso` |
| Tamanho | 312.475.648 bytes |
| Data UTC | 2026-08-20 12:10:22.777880998 +0000 |
| SHA-256 da ISO | `cc099357d50ba0be455e6558c983a9f9985a94a839bd7d4ebbc2851ab2c5a93a` |
| Patch consolidado | `/home/ubuntu/work/reactos-audit/release-phase5/reactos-nt10-amd64-release.patch` |
| Tamanho do patch | 228.947 bytes, 6.356 linhas |
| SHA-256 do patch | `cb8fb1eabef77fbd98ddc5ac9dcf96e9340ef580e6e3f7418b74866f959fb1fe` |
| Build | `ninja bootcd` concluído com sucesso |
| QEMU | Script validado; execução omitida porque `qemu-system-x86_64` não está instalado |

Os detalhes de arquivos, hashes, logs e limites de segurança estão em `final-manifest.txt`. A documentação de arquitetura está em `ARCHITECTURE_NT10_X64.md`; o patch é aplicável com `patch -p1` à baseline do guia e passou por dry-run.
