# Pacote público do código-fonte — ReactOS NT 10.0 / AMD64

Este pacote contém a **árvore-fonte completa do checkout auditado**, incluindo as alterações realizadas nas Releases 1.0, 2.0, 2.1, 2.2, 3.0 e 3.1. O diretório raiz do arquivo é `reactos-master/`.

## Conteúdo

A árvore inclui o código original disponível no checkout, os arquivos modificados, os novos contratos/boundaries, os scripts de validação e a documentação de arquitetura incluída no próprio repositório. O pacote não inclui apenas a ISO ou binários: ele contém os fontes necessários para inspeção e recompilação.

Os principais caminhos modificados ou adicionados incluem `ntoskrnl/`, `sdk/lib/rtl/amd64/`, `sdk/include/reactos/`, `sdk/include/psdk/`, `dll/win32/dbghelp/`, `dll/win32/kernelbase/`, `drivers/filesystems/ntfs/`, `drivers/filesystems/exfat/`, `drivers/bus/acpi/`, `drivers/hid/hidi2c/`, `drivers/crypto/ci/`, `drivers/usb/xhci/`, `drivers/storage/port/nvme/`, `drivers/network/`, `win32ss/gdi/dxgkrnl/`, `dll/win32/d2d1/` e os utilitários de diagnóstico.

## Integridade

O arquivo fonte foi gerado diretamente de:

```text
/home/ubuntu/work/reactos-audit/reactos-zip/reactos-master
```

O checkout original veio de um arquivo-fonte do ReactOS e não contém um diretório `.git`; por isso, o patch consolidado e os relatórios anexos registram o escopo das alterações em relação aos baselines utilizados durante a auditoria.

Depois de baixar, valide o arquivo com:

```sh
sha256sum reactos-nt10-amd64-release31-source.tar.gz
```

Depois de extrair:

```sh
tar -xzf reactos-nt10-amd64-release31-source.tar.gz
cd reactos-master
```

Para reconstruir usando o fluxo documentado pelo próprio ReactOS, consulte `README.md`, `CONTRIBUTING.md`, `CODING_STYLE.md` e `ARCHITECTURE_NT10_X64.md`. As opções específicas do build auditado foram AMD64, `REACTOS_NT_COMPAT_BUILD=19045`, `DLL_EXPORT_VERSION=0xA00`, `STACK_PROTECTOR=OFF` e `SYSCALL_STACK_PROTECTOR=ON`.

## Evidência e limites

Os relatórios anexos documentam o que foi compilado e o que foi apenas mantido como boundary. A existência de um driver ou API no código não significa que exista suporte operacional completo ao hardware correspondente. QEMU não foi executado neste ambiente por ausência de `qemu-system-x86_64`; portanto, a comunidade deve executar testes de boot, storage, rede, gráficos, energia e input antes de promover os boundaries.

A autoria das contribuições da auditoria é de **Liandro Lopes** (`anjoleandrolopes@gmail.com`), preservando os créditos históricos upstream do ReactOS, Wine, ACPICA e componentes derivados. O relatório consolidado descreve a linha do tempo completa e os marcadores de autoria.

## Arquivos anexos

O pacote de entrega acompanha o relatório consolidado, relatórios por release, changelogs, manifests, patches, logs de build, hashes e evidências de autoria. Use o relatório consolidado como índice técnico principal.
