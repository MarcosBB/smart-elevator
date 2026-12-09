# Smart Elevator

Especificação formal de um sistema inteligente de controle de múltiplos elevadores, desenvolvida para a disciplina de Métodos Formais.

## Sobre o projeto

O Smart Elevator modela o funcionamento de um conjunto de elevadores que atende solicitações de usuários em diferentes andares. A coordenação é descrita formalmente para que o comportamento do sistema possa ser analisado, validado e verificado segundo regras matemáticas precisas. Os requisitos do sistema estão detalhados em [Regras de Negócio](docs\business_rules.md).

Neste projeto, o termo **sistema** refere-se ao modelo do controle dos elevadores, enquanto **especificação formal** refere-se à descrição desse sistema na linguagem do Método B.

## Objetivos

- Representar o estado dos elevadores, dos andares e das solicitações de transporte.
- Coordenar vários elevadores para atender chamadas de forma eficiente.
- Evitar situações inválidas, como um elevador estar em dois andares ao mesmo tempo.
- Garantir que as operações respeitem as invariantes definidas no modelo.
- Usar técnicas de Métodos Formais para aumentar a confiança na especificação.


## Abordagem formal

O sistema é descrito pelo **Método B**, uma abordagem baseada em máquinas abstratas, estados, operações, invariantes e provas de consistência.

De forma geral, o modelo contém:

- **Variáveis de estado:** posição, direção e situação de cada elevador, além das chamadas pendentes.
- **Invariantes:** propriedades que devem permanecer verdadeiras durante toda a execução do sistema.
- **Operações:** ações permitidas, como solicitar um elevador, mover um elevador e operar suas portas.
- **Pré-condições:** condições necessárias para que uma operação possa ser executada.
- **Inicialização:** estado inicial válido para todos os elevadores e solicitações.

As operações só podem alterar o estado quando suas condições são satisfeitas. Assim, o comportamento permitido pelo modelo é restrito às situações consideradas válidas pelas regras formais.


## Verificação

O modelo pode ser analisado com ferramentas compatíveis com o Método B, como o ProB ou o Atelier B, para explorar estados, verificar invariantes e apoiar a validação das operações.

## Contexto acadêmico

Este projeto foi desenvolvido como atividade da disciplina de Métodos Formais. Seu objetivo principal é aplicar especificação e verificação formal a um problema de controle concorrente: a coordenação de vários elevadores que compartilham chamadas, andares e recursos.

## Implementation

A IMPLEMENTATION que refina a máquina abstrata do projeto **Smart Elevator** está detalhada no [Plano de Implementacao - Smart Elevator (B-Method / Atelier-B)](docs\implementation.md).  

## Código C e interface

O código C do sistema é gerado automaticamente pelo Atelier B a partir de `ElevatorContext_i.imp` e `ElevatorSystem_i.imp` e fica versionado em `codigo/gerado/`. A interface de terminal (ncurses) está em `codigo/interface/main.c` e só inclui os headers gerados (`ElevatorSystem.h` e `ElevatorContext.h`). Ela é "burra": para cada comando chama a operação `_OK` e, se ela devolver `TRUE`, a operação real.

| Comando | O que faz |
|---|---|
| `make rodar` | Compila a interface com o código gerado e abre (precisa só de um compilador C e ncurses) |
| `make gerar` | Roda o Atelier B (type check, B0 Check e tradução para C) e atualiza `codigo/gerado/` |
| `make provar` | Gera as obrigações de prova, roda o provador automático e grava o resumo em `docs/provas.txt` |

`make gerar` e `make provar` usam o `bbatch` do Atelier B. Por padrão ele é procurado em `/Applications/atelierb-free-arm64-24.04.2.app/Contents/Resources`; para outra instalação, defina `ATELIERB_HOME`.

Teclas da interface: setas escolhem o andar e o elevador; `s`/`d` chamam para subir/descer no andar; `c` pede o andar como destino na cabine do elevador; `a` despacha as chamadas; `m` move o elevador um andar; `o`/`f` abrem/fecham as portas; espaço dá um passo da simulação; `p` liga/desliga a simulação automática; `q` sai.

## Autores
- Marcos Beraldo Barros
- Elildes Fortaleza Santos

