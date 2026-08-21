# Changelog — ReactOS NT 10.0 / AMD64 Release 3.1

**Contribuição:** Liandro Lopes <anjoleandrolopes@gmail.com>  
**Objetivo:** hardening verificável e consolidação de segurança do núcleo AMD64.

## Implementado

A Release 3.1 endurece o dispatcher AMD64 em `ntoskrnl/ke/amd64/traphandler.c`. O caminho agora rejeita stacks de usuário não canônicas, endereços acima de `MmUserProbeAddress`, índices de tabela de serviços inválidos, descritores que excedem `MAX_SYSCALL_PARAMS` e faixas de parâmetros que poderiam ultrapassar o limite de usuário. Os erros são explícitos: `STATUS_ACCESS_VIOLATION` para faixa inválida e `STATUS_INVALID_SYSTEM_SERVICE` para descritor ou serviço inválido.

Em `ntoskrnl/mm/ARM3/virtual.c`, a janela local `STAC`/`CLAC` permanece exception-safe e foi documentada como a invariável necessária para cópias sob SMAP. A release não habilita SMAP global sem cobertura de todos os acessos privilegiados equivalentes.

Em `ntoskrnl/ke/amd64/kiinit.c`, a publicação de `NXSupportPolicy` passa a acompanhar o estado efetivo de `KF_NX_ENABLED`, evitando que opções de boot anunciem DEP desligado quando `EFER.NXE` está habilitado pelo hardware. Em `ntoskrnl/mm/ARM3/expool.c`, o checked build preserva o preenchimento `0xDD` e calcula o payload com proteção contra underflow de metadados.

Em `drivers/crypto/ci/ci.c`, o validador PE32+ recebeu verificações bounded de cabeçalhos, tabela de seções, ranges raw do arquivo e ranges virtuais da imagem antes de aceitar o formato AMD64.

## Validação

O build completo `ninja -j2 bootcd` foi concluído sem erros de compilação ou link. O build registrou quatro warnings não fatais, associados à geração ISO/nomes ISO-9660 longos. A ISO AMD64 foi gerada com 312.475.648 bytes e SHA-256 `50e86dd2bb2367f6a08635277f652f5a32267941e0a02c2eaa063a05a0aa3c01`.

A autoria foi auditada nos cinco arquivos de código alterados: `missing_author_count=0`. O QEMU permaneceu `NOT_RUN_MISSING_BINARY` porque `qemu-system-x86_64` não está instalado neste ambiente.

## Não promovido

CFG, KASLR, IOMMU/VT-d/AMD-Vi, HVCI/VBS, W^X global e SMAP global não foram declarados implementados. A release também não afirma validação de runtime para page faults, syscalls malformadas, EFER.NXE em hardware, pool poisoning observado em debugger ou rejeição dinâmica de PE corrompido. Esses itens permanecem tarefas futuras até existir backend completo e matriz de testes executável.

## Artefatos

O patch, o relatório técnico, o manifesto, o log do build e a validação final acompanham este changelog no diretório `release31/`.
