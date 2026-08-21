# Auditoria Técnica Final — ReactOS NT 10.0 / AMD64 Release 3.1

**Projeto:** ReactOS-modern-amd64
**Release:** 3.1
**Arquitetura:** AMD64 / x86-64
**Compatibilidade declarada:** NT 10.0 / Build 19045
**Data da auditoria:** 21 de agosto de 2026
**Status:** Auditoria técnica preliminar baseada em código, patch, artefatos de build e documentação publicada.

---

## 1. Objetivo

Este documento apresenta uma avaliação independente das alterações publicadas na Release 3.1, distinguindo:

* implementação efetivamente presente no código;
* implementação compilada;
* implementação que necessita de validação em runtime;
* scaffolds ou estruturas preparatórias;
* funcionalidades ainda não comprovadas.

A auditoria evita considerar um componente funcional apenas porque ele possui um binário compilado.

---

## 2. Evidências analisadas

Foram analisados:

* patch de segurança da Release 3.1;
* patch consolidado AMD64/NT 10;
* log de build;
* arquivo de validação final;
* documentação arquitetural;
* relatório consolidado;
* relatório de auditoria de segurança;
* artefatos SHA-256 da Release 3.1.

---

## 3. Resultado executivo

### 🟢 Implementado no código

* Validação de endereços canônicos no dispatcher AMD64.
* Validação do limite `MmUserProbeAddress`.
* Verificação do intervalo completo dos parâmetros de syscall.
* Proteção contra overflow no cálculo do tamanho dos parâmetros.
* Ativação condicional de NXE/DEP.
* Ativação de SMEP quando suportado pela CPU.
* Helper de acesso protegido com STAC/CLAC.
* Sanitização de memória liberada em builds de depuração.
* Validação estrutural de imagens PE32+ AMD64.

### 🟡 Implementado, mas necessita de validação em runtime

* Efetividade do NXE/DEP durante execução.
* Efetividade do SMEP em cenários de tentativa de execução de página de usuário.
* Comportamento dos caminhos protegidos por STAC/CLAC.
* Robustez do dispatcher diante de parâmetros malformados.
* Comportamento do sistema após erros de acesso de memória.

### 🟠 Estrutural/scaffold

* NVMe.
* xHCI/UASP.
* Direct3D 11/12.
* Vulkan.
* WDDM.
* Componentes gráficos modernos.

Esses componentes não devem ser apresentados como drivers ou stacks funcionais completos sem testes adicionais.

### 🔴 Ainda não comprovado

* Boot completo em QEMU.
* Boot em hardware físico.
* Compatibilidade ampla com aplicações Windows 10.
* Funcionamento de drivers modernos em hardware real.
* Compatibilidade completa com NT 10.0.
* Estabilidade prolongada sob carga.

---

## 4. AMD64 — Dispatcher de Syscalls

### Estado: 🟢 Implementação concreta / 🟡 runtime pendente

O `KiSystemCallHandler` recebeu validação explícita de endereços de usuário.

Foi adicionada uma função de validação de endereço canônico e uma verificação conjunta com `MmUserProbeAddress`.

O cálculo do tamanho dos parâmetros também é limitado e o intervalo completo é verificado antes da cópia.

### Avaliação

A alteração é tecnicamente significativa porque protege o dispatcher antes da operação de cópia e evita confiar apenas em um teste simples do endereço inicial.

### Testes recomendados

Adicionar testes para:

1. endereço canônico válido;
2. endereço acima de `MmUserProbeAddress`;
3. endereço não canônico;
4. overflow no cálculo do intervalo;
5. número de parâmetros acima do limite;
6. `UserRsp` próximo ao limite superior.

---

## 5. NXE / DEP

### Estado: 🟢 Implementação de hardware / 🟡 runtime pendente

A inicialização AMD64 foi modificada para verificar o suporte da CPU ao NX antes de alterar `EFER.NXE`.

Quando suportado, o código ativa NXE e publica `NX_SUPPORT_POLICY_ALWAYSON`.

O caminho posterior de inicialização também preserva a política de NX em vez de permitir que uma opção posterior contradiga a configuração de hardware.

### Avaliação

Existe implementação real no caminho de inicialização do kernel.

Entretanto, a existência da instrução de configuração não comprova sozinha que todos os caminhos de paginação e execução estão funcionando corretamente.

### Teste necessário

Criar um teste que:

1. aloque uma página;
2. marque a página como não executável;
3. tente executar código nessa página;
4. confirme a exceção esperada;
5. registre o resultado no sistema.

---

## 6. SMEP

### Estado: 🟢 Implementação / 🟡 runtime pendente

A inicialização verifica o suporte da CPU e configura `CR4.SMEP`.

Isso representa habilitação real do mecanismo de hardware, e não apenas uma API de compatibilidade.

### Teste necessário

Criar um teste controlado de execução de código de usuário a partir de contexto privilegiado.

O resultado esperado deve ser documentado sem provocar corrupção permanente do sistema.

---

## 7. SMAP

### Estado: 🟡 Preparação parcial

Foi implementado um helper `MiSmapCopyMemory` que utiliza STAC antes da cópia e CLAC em bloco `finally`, garantindo que o estado seja restaurado mesmo em caso de exceção.

Os caminhos de cópia analisados reutilizam esse helper.

### Limitação

O SMAP global não está sendo habilitado.

Essa decisão é tecnicamente coerente com a necessidade de garantir que todos os acessos kernel→usuário estejam devidamente protegidos.

### Conclusão

Não classificar esta parte como "SMAP totalmente implementado".

Classificação correta:

**Preparação para SMAP / proteção localizada de acessos.**

---

## 8. Sanitização de Pool

### Estado: 🟢 Implementação em Checked/Debug Build

Foi adicionada sanitização de memória liberada utilizando o padrão `0xDD`.

O mecanismo está condicionado a `DBG`, evitando o custo de preenchimento no caminho de produção.

### Benefício

A técnica facilita a identificação determinística de referências obsoletas durante desenvolvimento e debugging.

### Limitação

Isso não constitui, sozinho, uma mitigação completa contra Use-After-Free.

Deve ser descrito como mecanismo de diagnóstico/hardening de debug.

---

## 9. Validação PE32+

### Estado: 🟢 Implementação estrutural / 🟡 validação de integração

Foi introduzido código para verificar:

* assinatura DOS;
* posição dos cabeçalhos NT;
* assinatura PE;
* arquitetura AMD64;
* formato PE32+;
* quantidade de seções;
* tamanho do optional header;
* limites dos cabeçalhos.

### Limitação

Validação estrutural de PE não equivale a autenticação criptográfica.

O componente não deve ser apresentado como um sistema completo de Code Integrity sem assinatura, política e verificação criptográfica adequadas.

---

## 10. Build

### Estado: 🟢 Comprovado

A validação da Release 3.1 registra:

* `bootcd_exit=0`;
* `build_errors=0`;
* quatro warnings;
* ISO criada com sucesso;
* `ntoskrnl.exe` criado;
* `ntkrnlmp.exe` criado;
* `ci.sys` criado.

Portanto, a compilação e o empacotamento do conjunto publicado estão comprovados pelo artefato de validação.

---

## 11. Runtime

### Estado: 🔴 Não comprovado

A validação registra:

`qemu=NOT_RUN_MISSING_BINARY`

Portanto, a auditoria não deve afirmar que a Release 3.1 foi validada em execução no QEMU.

Também não existe, nos artefatos analisados, evidência equivalente de execução em hardware físico.

Essa distinção é importante para manter a precisão técnica do projeto.

---

## 12. Compatibilidade NT 10.0 / Build 19045

### Estado: 🟡 Compatibilidade de identidade/API, não compatibilidade total

O projeto sincroniza elementos de identidade NT 10.0 e expõe `CurrentBuildNumber = 19045`, além de APIs relacionadas a mitigação.

Isso pode ser descrito como:

**NT 10.0 compatibility layer / identity work**

e não como:

**compatibilidade completa com Windows 10 19045**.

Compatibilidade completa exigiria uma matriz muito maior de APIs, comportamento, drivers, subsistemas e aplicações.

---

## 13. Hardware moderno

### NVMe / xHCI / UASP

**Estado: 🟠 Scaffold / discovery**

Esses componentes devem continuar classificados como preparação estrutural enquanto não houver:

* enumeração comprovada;
* inicialização do dispositivo;
* transferência real;
* interrupções;
* DMA;
* tratamento de erros;
* testes em hardware ou emulador.

### PCIe ECAM

**Estado: 🟡 Implementação a validar em runtime**

O projeto declara suporte ao espaço de configuração PCIe ECAM através de ACPI MCFG.

A implementação deve receber testes de enumeração em máquina virtual ou hardware compatível antes de ser considerada totalmente validada.

---

## 14. Gráficos

Direct2D, DirectWrite, Direct3D 11/12, Vulkan e WDDM aparecem como estruturas/scaffolds.

### Estado: 🟠

Não devem ser apresentados como implementação funcional completa.

O objetivo atual deve ser descrito como:

**arquitetura preparatória para integração futura.**

---

## 15. Classificação geral

| Área                             | Classificação                      |
| -------------------------------- | ---------------------------------- |
| Build AMD64                      | 🟢 Comprovado                      |
| Dispatcher AMD64                 | 🟢 Implementado                    |
| Validação de parâmetros          | 🟢 Implementado                    |
| NXE/DEP                          | 🟢 Implementado / runtime pendente |
| SMEP                             | 🟢 Implementado / runtime pendente |
| SMAP                             | 🟡 Preparação parcial              |
| Pool poisoning                   | 🟢 Implementado em DBG             |
| PE32+ validation                 | 🟢 Implementado estruturalmente    |
| PCIe ECAM                        | 🟡 Necessita runtime               |
| NVMe                             | 🟠 Scaffold                        |
| xHCI/UASP                        | 🟠 Scaffold                        |
| WDDM                             | 🟠 Scaffold                        |
| Direct3D                         | 🟠 Scaffold                        |
| Vulkan                           | 🟠 Scaffold                        |
| QEMU runtime                     | 🔴 Não executado                   |
| Hardware físico                  | 🔴 Não comprovado                  |
| Compatibilidade completa NT 10.0 | 🔴 Não comprovada                  |

---

## 16. Próximas prioridades

### Prioridade 1 — Runtime

Disponibilizar QEMU e executar:

* boot;
* kernel initialization;
* syscall tests;
* NX/DEP tests;
* SMEP tests;
* PCI enumeration.

### Prioridade 2 — Testes automatizados

Criar testes reproduzíveis para as alterações de segurança.

### Prioridade 3 — PCIe

Validar ECAM/MCFG com dispositivos reais ou virtuais.

### Prioridade 4 — Storage

Transformar o scaffold NVMe em uma implementação mínima funcional.

### Prioridade 5 — Documentação

Manter claramente separados:

* implemented;
* validated;
* scaffold;
* planned.

---

## 17. Conclusão

A Release 3.1 possui alterações reais no código do kernel AMD64 e evidencia uma compilação bem-sucedida dos componentes modificados.

Os pontos mais fortes tecnicamente são:

1. endurecimento do dispatcher AMD64;
2. validação de limites de parâmetros;
3. ativação condicional de NXE;
4. ativação de SMEP;
5. proteção localizada com STAC/CLAC;
6. sanitização de pool em builds de depuração;
7. validação estrutural PE32+.

A principal limitação atual não é a ausência de código, mas a ausência de **validação em runtime**.

Portanto, a próxima etapa do projeto deve priorizar testes executáveis e reproduzíveis, especialmente em QEMU e, posteriormente, hardware físico.

**Classificação geral da Release 3.1:**

> **Implementação arquitetural significativa, compilável e parcialmente validada, com diversas funcionalidades ainda dependentes de validação em runtime e alguns subsistemas explicitamente classificados como scaffolds.**
