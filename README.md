# ReactOS Modern AMD64 (NT 10.0 / Build 19045 Compatibility Architecture)


## 🇧🇷 Visão Geral (Português)

Este repositório consolida o projeto de modernização, estabilização e
hardening de segurança do **ReactOS para arquitetura AMD64 (x86_64)**,
expondo compatibilidade com **Windows 10 Version 22H2 (NT 10.0 / Build
19045)**.

### Destaques Técnicos das Releases:

- **Base Única e Oficial de Código (source/reactos/):** Árvore-fonte
  auditada do ReactOS com 16.971 arquivos, suporte nativo AMD64 e
  headers de compatibilidade NT 10.0.

- **Hardening de Segurança (Release 3.1):** Validação canônica de stack
  de usuário (UserRsp \<= 0x00007FFFFFFFFFFFULL), limite de chamadas de
  sistema, cópia de memória exception-safe com SMAP (STAC/CLAC),
  publicação coerente de DEP/NXE via EFER.NXE, sanitização de pool
  (0xDD) e validador estrutural de imagens PE32+.

- **Subsistemas de Armazenamento e Barramento (Release 3.0):** Limites
  defensivos de escrita NTFS (EnableWriteSupport), scaffold exFAT
  (exfat.sys), tradução formal de estados de energia ACPI S1–S5 e
  validação de descritores HID-I2C.

- **Telemetria e Diagnóstico (Release 2.2):** Parser RSDS/PDB 7.0
  endurecido, adaptador live de métricas de kernel em perflib.c e
  rotinas de unwinding SEH para AMD64.

## 🇺🇸 Overview (English)

This repository consolidates the modernization, stabilization, and
kernel security hardening of **ReactOS for AMD64 (x86_64)**,
establishing compatibility contracts with **Windows 10 Version 22H2 (NT
10.0 / Build 19045)**.

### Architectural & Security Highlights:

- **Single Source of Truth (source/reactos/):** Audited ReactOS source
  tree containing 16,971 files with AMD64 native support and NT 10.0
  compatibility headers.

- **Security Hardening (Release 3.1):** Canonical user stack validation
  (UserRsp \<= 0x00007FFFFFFFFFFFULL), service table bounds checking,
  exception-safe SMAP memory copy window (STAC/CLAC), hardware DEP/NXE
  synchronization (EFER.NXE), pool memory poisoning (0xDD), and PE32+
  structural parser.

- **Storage & Power Management (Release 3.0):** Bounded NTFS write gate,
  exFAT driver scaffold, formal ACPI S1–S5 sleep translation, and
  HID-I2C report validation.

- **Telemetry & Unwind (Release 2.2):** Hardened RSDS / PDB 7.0 parser,
  live Perflib kernel metrics adapter, and AMD64 SEH unwind frame
  dispatcher.

## 📁 Estrutura de Diretórios / Directory Layout

ReactOS-modern-amd64/

├── README.md \# Documento raiz bilíngue

├── LICENSE \# Notificação de licença unificada (GPL/LGPL/BSD)

├── CHANGELOG.md \# Histórico consolidado de alterações (Releases 1.0 a
3.1)

├── source/

│ └── reactos/ \# Código-fonte oficial completo
(reactos-nt10-amd64-release31-source.tar.gz)

├── patches/

│ ├── main/ \# Patches de arquitetura, loader, winldr e hardware

│ └── security/ \# Patches de hardening, SMAP/NXE, CI e Módulo 8

├── releases/

│ ├── v3.0/ \# Relatórios e patches da Release 3.0

│ ├── v3.1/ \# Imagem bootcd.iso, fontes e logs da Release 3.1

│ └── current/ \# Ponteiros para a release estável mais recente

├── docs/

│ ├── pt/ \# Documentação técnica em Português

│ │ ├── architecture/ \# Arquitetura NT 10.0 / AMD64

│ │ ├── reports/ \# Relatórios consolidados e técnicos

│ │ ├── audits/ \# Auditorias de segurança e hardening

│ │ ├── releases/ \# Manifestos e changelogs

│ │ ├── guides/ \# Guias de comandos Git e fluxo de trabalho

│ │ ├── LICENSE_REVIEW.md \# Revisão de conformidade de licenças

│ │ └── ORGANIZATION_REPORT.md \# Relatório detalhado da reorganização

│ └── en/ \# Technical Documentation in English

│ ├── architecture/ \# NT 10.0 / AMD64 Architecture Specs

│ ├── reports/ \# Consolidated Technical Reports

│ ├── audits/ \# Security Audits & Diagnostic Reports

│ ├── releases/ \# Manifests & Release Notes

│ ├── guides/ \# Git & GitHub Workflow Guides

│ ├── LICENSE_REVIEW.md \# License Compliance Review

│ └── ORGANIZATION_REPORT.md \# Reorganization Audit Report

├── build/

│ ├── logs/ \# Logs integrais de compilação (Ninja / GCC)

│ ├── validation/ \# Registros de validação estática e autoria

│ └── checksums/ \# Hashes criptográficos SHA-256

├── scripts/ \# Scripts auxiliares e scaffolds de contratos

└── archive/

├── duplicates/ \# Registro de instâncias redundantes unificadas

├── old_versions/ \# Pacotes e backups de releases anteriores

└── unidentified/ \# Registros intermediários e notas de desenvolvimento

## 👤 Autoria e Créditos / Authorship & Credits

- **Contribuições de Modernização, Auditoria e Hardening:** Liandro
  Lopes
  ([<u>anjoleandrolopes@gmail.com</u>](mailto:anjoleandrolopes@gmail.com))

- **Créditos Históricos Upstream:** ReactOS Project, Wine Project, Intel
  Corporation (ACPICA), e ARM3 Memory Manager contributors.
