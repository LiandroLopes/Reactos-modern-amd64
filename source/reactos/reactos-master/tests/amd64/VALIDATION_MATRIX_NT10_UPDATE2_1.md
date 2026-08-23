# Matriz de Validação — ReactOS NT10/AMD64 — Release 2.1

**Módulo:** 0 — Harness e contratos de teste  
**Autor da atualização:** Liandro Lopes  
**Estado:** pré-execução e execução incremental; nenhum teste ausente é convertido em aprovação.

## Objetivo

Esta matriz separa compilação, validação estrutural, smoke test emulado e teste funcional de hardware. A presença de um binário compilado ou de um scaffold não comprova que o hardware foi inicializado, que DMA foi executado ou que uma operação de usuário foi concluída.

| ID | Área | Pré-condição | Teste | Resultado permitido | Promoção |
|---|---|---|---|---|---|
| M0-BUILD-01 | Build | CMake/Ninja configurados para AMD64 | Compilar target isolado | `PASS` sem erro de compilação/link | Necessário para qualquer módulo |
| M0-BUILD-02 | Boot padrão | Configuração default do build | Verificar `REACTOS_NVME_ENABLE_EXPERIMENTAL=OFF` | `PASS` se experimental permanecer desligado | Obrigatório antes de ISO |
| M0-STATIC-01 | NVMe | Fonte disponível | Verificar estados, validação de BAR, alinhamento e overflow | `PASS` se contratos existirem e I/O não for reivindicado sem estado operacional | Necessário antes de Admin I/O |
| M0-STATIC-02 | Interrupções | HAL atual | Verificar que `CONNECT_MESSAGE_BASED` não retorna sucesso falso | `PASS` se continuar `STATUS_NOT_SUPPORTED` sem backend APIC | Obrigatório antes de MSI/MSI-X |
| M0-STATIC-03 | DMA | Drivers NVMe/xHCI | Procurar limites explícitos de tamanho e ownership | `PASS` se caminhos experimentais forem opt-in | Necessário antes de rings reais |
| M0-QEMU-01 | Smoke boot | QEMU e ISO disponíveis | Inicializar ISO com serial e timeout | `PASS`, `FAIL` ou `NOT_RUN` | Necessário antes de habilitar hardware |
| M0-QEMU-02 | NVMe virtual | QEMU com dispositivo NVMe e imagem de teste | Executar somente quando controlador e driver estiverem prontos | `PASS` somente com Identify/completion observáveis | Necessário antes de SRB I/O |
| M0-QEMU-03 | xHCI/HID | QEMU com `qemu-xhci` | Verificar enumeração e entrada HID | `PASS` somente com eventos observáveis | Necessário antes de substituir USB legado |
| M0-RELEASE-01 | ISO | Todos os módulos promovidos | `ninja bootcd`, hash, graft list e tipo ISO | `PASS` com evidência arquivada | Obrigatório para publicação |

## Estados de saída

| Estado | Significado |
|---|---|
| `PASS` | O teste executou e satisfez o critério específico. |
| `FAIL` | O teste executou e encontrou uma falha. A promoção é bloqueada. |
| `NOT_RUN` | O teste não pôde ser executado por dependência ausente, como QEMU ou hardware. Não é aprovação. |
| `BLOCKED` | O teste foi deliberadamente impedido porque o backend ainda não é seguro. |
| `SKIP_OPTIONAL` | Artefato opcional ausente; não equivale a falha do build principal. |

## Contratos de segurança

O harness não instala pacotes, não altera o host, não usa KVM automaticamente e não escreve em registradores reais fora do processo QEMU. O caminho NVMe experimental deve permanecer separado da configuração padrão. Qualquer comando que envolva DMA, doorbell, interrupção, reset ou escrita MMIO requer teste dedicado, timeout e teardown.

A matriz deve ser atualizada em cada incremento. O changelog de cada execução deve registrar **Liandro Lopes** como autor da atualização de requisitos/provenance, mantendo intactos os créditos históricos dos arquivos upstream.

## Registro inicial

| Execução | Estado |
|---|---|
| Auditoria dos anexos 9/10 | `PASS` |
| Mapa de impacto | `PASS` |
| Harness Módulo 0 | `IN_PROGRESS` |
| NVMe Admin controlado | `BLOCKED_UNTIL_M0_VALIDATED` |

## Referências

[1]: `file:///home/ubuntu/upload/pasted_content_9.txt` "Requisitos funcionais da Release 2.1"

[2]: `file:///home/ubuntu/upload/pasted_content_10.txt` "Resumo de marcos estruturais e atribuição da atualização"
