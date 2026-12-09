# Plano de Implementação -- Smart Elevator (B-Method / Atelier-B)

Este documento é a **fonte única de documentação** do refinamento da máquina
abstrata `ElevatorSystem` até a implementation B0 verificável pelo Atelier-B
e da geração do código C. Registra, para cada passo, o que foi feito, as
decisões de projeto e os quadros de rastreabilidade.

---

## Visão geral dos passos

| # | Passo | Arquivo principal | Status |
|---|---|---|---|
| 1 | Implementar o Contexto | `ElevatorContext.mch` / `ElevatorContext_i.imp` | Concluído |
| 2 | Definir a Arquitetura de Estado Concreto | `ElevatorSystem_i.imp` | Concluído (rev. 2026-12-09) |
| 3 | Escrever o Invariante de Ligação (Linking Invariant) | `ElevatorSystem_i.imp` | Concluído (rev. 2026-12-09) |
| 4 | Implementar a INITIALISATION | `ElevatorSystem_i.imp` | Concluído (rev. 2026-12-09) |
| 5 | Implementar Operações Simples (Acesso Direto O(1)) | `ElevatorSystem_i.imp` | Concluído |
| 6 | Implementar AssignElevatorUp e AssignElevatorDown | `ElevatorSystem_i.imp` | Concluído |
| 7 | Implementar MoveOneStep e OpenDoors | `ElevatorSystem_i.imp` | Concluído |
| 8 | Verificação de Tipo, B0 Check, Geração de POs e Prova | Atelier-B (`make provar`) | Concluído (prova automática) |
| 9 | Geração automática do código C | Atelier-B (`make gerar`) → `codigo/gerado/` | Concluído |
| 10 | Interface de terminal | `codigo/interface/main.c` | Concluído |
| 11 | Teste de refinamento do código gerado | `testes/teste_refinamento.py` (`make testar`) | Concluído |

---

## Passo 1 -- Implementar o Contexto

**Arquivos:** `ElevatorContext.mch` e `ElevatorContext_i.imp`
**Status:** Concluído (rev. 2 -- ajustado para conformidade com B0 Check)

### Descrição

`ElevatorContext` é uma máquina de parâmetros pura: declara apenas `SETS`,
`CONCRETE_CONSTANTS`, `ABSTRACT_CONSTANTS` e `PROPERTIES`, sem variáveis nem operações.
Sua implementation (`ElevatorContext_i.imp`) serve exclusivamente para fixar os valores
das constantes concretas em `VALUES`, tornando o modelo fechado (*ground*) para o ProB e
para o Atelier-B gerarem e verificarem as obrigações de prova sem configuração manual de constantes.

Para passar no **B0 Check** do Atelier-B, as constantes foram separadas em:
* **`CONCRETE_CONSTANTS`:** `MAX_FLOOR` e `ELEVATOR_COUNT` (tipadas com `1..MAXINT` em `PROPERTIES` e valoradas como literais inteiros em `VALUES`).
* **`ABSTRACT_CONSTANTS`:** `BOOL_TO_NAT` (mantida apenas no `.mch` para uso nas definições matemáticas de custo, pois B0 não permite conjuntos por extensão `{0, 1}` nem `BOOL` como domínio de arrays concretos).

```b
IMPLEMENTATION ElevatorContext_i
REFINES        ElevatorContext

VALUES
    MAX_FLOOR      = 29;
    ELEVATOR_COUNT = 4

END
```

### Quadro de rastreabilidade -- Passo 1

| Item | Constante | Classificação | Valor fixado | Restrição em PROPERTIES | Justificativa |
|---|---|---|---|---|---|
| 1 | `MAX_FLOOR` | `CONCRETE_CONSTANTS` | `29` | `MAX_FLOOR : 1..MAXINT & MAX_FLOOR = 29` | 30 andares (0-29): prédio alto, em que a escolha do elevador mais eficiente faz diferença |
| 2 | `ELEVATOR_COUNT` | `CONCRETE_CONSTANTS` | `4` | `ELEVATOR_COUNT : 1..MAXINT & ELEVATOR_COUNT = 4` | Múltiplos elevadores permitem testar despacho competitivo e casos de desempate |
| 3 | `BOOL_TO_NAT` | `ABSTRACT_CONSTANTS` | `{FALSE\|->0,TRUE\|->1}` | `BOOL_TO_NAT : BOOL --> {0,1} & BOOL_TO_NAT = {FALSE \|-> 0, TRUE \|-> 1}` | Usada nas DEFINITIONS de `ElevatorSystem` para calcular `detour_penalty` sem IF-expressão; mantida abstrata para não bloquear o B0 Check |

### Decisões de projeto

- Em `ElevatorContext.mch`, `INTEGER` foi substituído por `1..MAXINT` na tipagem de `CONCRETE_CONSTANTS` para atender às exigências de conjuntos finitos do B0.
- A constante `CABIN_SIZE` (`= ELEVATOR_COUNT * (MAX_FLOOR + 1)`), criada para o array linearizado de cabine, foi removida na revisão de 2026-12-09: a cabine passou a ser uma matriz de dois índices (ver Passo 2).
- `BOOL_TO_NAT` foi movida para `ABSTRACT_CONSTANTS` e removida de `VALUES` em `ElevatorContext_i.imp`, pois constantes abstratas não são traduzidas para código alvo.
- Para alterar a configuração basta editar `ElevatorContext.mch` e `ElevatorContext_i.imp`; `ElevatorSystem` e `ElevatorSystem_i` acessam as constantes via `SEES ElevatorContext`.

---


## Passo 2 -- Definir a Arquitetura de Estado Concreto

**Arquivo:** `ElevatorSystem_i.imp` -- cláusula `CONCRETE_VARIABLES`
**Status:** Concluído (rev. 2026-12-09)

### Descrição

Cada uma das 8 variáveis abstratas de `ElevatorSystem` é representada por um
array total B0. Duas restrições moldam os tipos:

* o B0 só aceita funções totais com domínio formado por intervalos de termos simples;
* o tradutor C do Atelier-B (C4B) exige que **todo array comece no índice 0**
  ("The lower bound of array should be zero"). Por isso os arrays indexados por
  elevador vão de `0` a `ELEVATOR_COUNT` e a posição `0` não é usada.

### Quadro de rastreabilidade -- Passo 2

| # | Variável concreta | Tipo B0 | Variável abstrata | Tipo abstrato | Codificação |
|---|---|---|---|---|---|
| 1 | `current_floor_i` | `(0..ELEVATOR_COUNT) --> (0..MAX_FLOOR)` | `current_floor` | `ELEVATORS --> FLOORS` | Mesmo valor, posição 0 sem uso |
| 2 | `travel_direction_i` | `(0..ELEVATOR_COUNT) --> DIRECTION` | `travel_direction` | `ELEVATORS --> DIRECTION` | Idem |
| 3 | `doors_open_i` | `(0..ELEVATOR_COUNT) --> BOOL` | `doors_open` | `ELEVATORS --> BOOL` | Idem |
| 4 | `pending_up_i` | `(0..MAX_FLOOR) --> BOOL` | `pending_up_calls` | `FLOORS (<:)` | Subconjunto -> flag `BOOL` por andar |
| 5 | `pending_down_i` | `(0..MAX_FLOOR) --> BOOL` | `pending_down_calls` | `FLOORS (<:)` | Idem |
| 6 | `assigned_up_i` | `(0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)` | `assigned_up_calls` | `FLOORS +-> ELEVATORS` | Função parcial -> sentinela `0` (sem elevador) |
| 7 | `assigned_down_i` | `(0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)` | `assigned_down_calls` | `FLOORS +-> ELEVATORS` | Idem |
| 8 | `cabin_req_i` | `(0..ELEVATOR_COUNT) * (0..MAX_FLOOR) --> BOOL` | `cabin_requests` | `ELEVATORS <-> FLOORS` | Relação -> matriz elevador x andar de `BOOL` |

### Decisões de projeto

* **Matriz em vez de array linearizado.** A versão anterior guardava `cabin_requests`
  num array `1..CABIN_SIZE` com índice `(e-1)*(MAX_FLOOR+1)+f+1`. O B0 aceita arrays
  de dois índices (`A * B --> T`, acessados como `cabin_req_i(e, f)`), o que elimina a
  conta do índice, a constante `CABIN_SIZE` e as POs de boa definição do índice.
  O array linearizado também não passaria no tradutor C, porque começava em 1.
* **Sentinela 0** em `assigned_*_i`: `0` não é elevador (`ELEVATORS = 1..ELEVATOR_COUNT`),
  então representa "chamada sem elevador atribuído".

---

## Passo 3 -- Escrever o Invariante de Ligação (Linking Invariant)

**Arquivo:** `ElevatorSystem_i.imp` -- cláusula `INVARIANT`
**Status:** Concluído (rev. 2026-12-09)

### O que o B0 Check verifica

O B0 Check verifica o **código** da implementação (`INITIALISATION`, corpos das
`OPERATIONS`, `VALUES`), que é o que vira C. Ele **não** verifica o `INVARIANT` nem
os invariantes e variantes de laço, que são só predicados para as provas. A versão
anterior deste passo tinha retirado do invariante as ligações de `pending_*`,
`assigned_*` e `cabin_requests` por achar que quantificadores, compreensões e imagem
inversa eram proibidos ali. Testado no Atelier-B em 2026-12-09: o B0 Check aceita
todas essas construções no `INVARIANT`.

Sem essas ligações, as variáveis abstratas `pending_*`, `assigned_*` e
`cabin_requests` ficariam soltas e as POs de refinamento de todas as operações que
as leem ou escrevem seriam falsas (não há como provar, por exemplo, que
`QueryPendingUp` devolve `bool(f : pending_up_calls)`).

### Código implementado

```b
INVARIANT
    /* tipagem das variáveis concretas */
    current_floor_i    : (0..ELEVATOR_COUNT) --> (0..MAX_FLOOR)             &
    travel_direction_i : (0..ELEVATOR_COUNT) --> DIRECTION                  &
    doors_open_i       : (0..ELEVATOR_COUNT) --> BOOL                       &
    pending_up_i       : (0..MAX_FLOOR) --> BOOL                            &
    pending_down_i     : (0..MAX_FLOOR) --> BOOL                            &
    assigned_up_i      : (0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)             &
    assigned_down_i    : (0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)             &
    cabin_req_i        : (0..ELEVATOR_COUNT) * (0..MAX_FLOOR) --> BOOL      &

    /* invariante de ligação (abstrato = função do concreto) */
    current_floor       = ELEVATORS_I <| current_floor_i    &
    travel_direction    = ELEVATORS_I <| travel_direction_i &
    doors_open          = ELEVATORS_I <| doors_open_i       &
    pending_up_calls    = pending_up_i~[{TRUE}]          &
    pending_down_calls  = pending_down_i~[{TRUE}]        &
    assigned_up_calls   = assigned_up_i   |>> {0}        &
    assigned_down_calls = assigned_down_i |>> {0}        &
    cabin_requests      = ELEVATORS_I <| cabin_req_i~[{TRUE}]
```

(`ELEVATORS_I == 1..ELEVATOR_COUNT` está em `DEFINITIONS`.)

### Decisões de projeto

* Cada variável abstrata é escrita como **função** das concretas, com operadores de
  conjunto simples (imagem inversa `~[{TRUE}]`, subtração de imagem `|>> {0}`,
  restrição de domínio `<|`). Nos testes, essa forma foi melhor para o provador
  automático do que conjuntos por compreensão (`{ff | ... = TRUE}`).
* Os requisitos de segurança (chamada pendente ou atribuída, nunca as duas; nenhuma
  chamada de subida no último andar nem de descida no térreo; porta aberta só com
  elevador parado) **não** são repetidos aqui: eles estão no `INVARIANT` da máquina
  abstrata e, com a ligação acima, valem também para o estado concreto. Repeti-los
  só geraria mais POs.

---

## Passo 4 -- Implementar a INITIALISATION

**Arquivo:** `ElevatorSystem_i.imp` -- cláusula `INITIALISATION`
**Status:** Concluído (rev. 2026-12-09)

O B0 aceita inicializar um array inteiro com `Domínio * {valor}`. Os laços `WHILE`
da versão anterior foram trocados por atribuições diretas, sequenciais (`;`, já que
`||` não é permitido em implementação):

```b
INITIALISATION
    current_floor_i    := (0..ELEVATOR_COUNT) * {0};
    travel_direction_i := (0..ELEVATOR_COUNT) * {idle};
    doors_open_i       := (0..ELEVATOR_COUNT) * {FALSE};
    pending_up_i       := (0..MAX_FLOOR) * {FALSE};
    pending_down_i     := (0..MAX_FLOOR) * {FALSE};
    assigned_up_i      := (0..MAX_FLOOR) * {0};
    assigned_down_i    := (0..MAX_FLOOR) * {0};
    cabin_req_i        := (0..ELEVATOR_COUNT) * (0..MAX_FLOOR) * {FALSE}
```

Sem laços, não há invariantes nem variantes de laço para provar; o tradutor C gera
os laços de preenchimento sozinho.

---

## Passo 5 -- Implementar Operações Simples (Acesso Direto O(1))

**Arquivo:** `ElevatorSystem_i.imp` -- `OPERATIONS`
**Status:** Concluído

### Regra do B0 que mais pesou

Condições de `IF` e expressões dentro de `bool(...)` só aceitam **termos simples**
(variáveis, constantes, literais). Acesso a array dentro delas é recusado
("array item is not a simple term"). Por isso, em toda operação que testa um array,
o valor é lido antes para uma variável local (`VAR ... IN`):

```b
is_valid <-- RequestHallUp_OK(requested_floor) =
    IF requested_floor >= 0 & requested_floor < MAX_FLOOR THEN
        VAR pending, assigned IN
            pending  := pending_up_i(requested_floor);
            assigned := assigned_up_i(requested_floor);
            is_valid := bool(pending = FALSE & assigned = 0)
        END
    ELSE
        is_valid := FALSE
    END;
```

### Quadro de rastreabilidade -- Passo 5

| Operação | Código B0 |
|---|---|
| `RequestHallUp(f)` / `RequestHallDown(f)` | `pending_up_i(f) := TRUE` / `pending_down_i(f) := TRUE` |
| `RequestCabin(e, f)` | `cabin_req_i(e, f) := TRUE` |
| `CloseDoors(e)` | `doors_open_i(e) := FALSE` |
| `GetElevatorState/Position/Direction/DoorsStatus(e)` | leitura direta de `current_floor_i(e)`, `travel_direction_i(e)`, `doors_open_i(e)` |
| `QueryCabinRequest(e, f)` | `cabin_req_i(e, f)` |
| `QueryPendingUp/Down(f)` | `pending_up_i(f)` / `pending_down_i(f)` |
| `QueryAssignedUp/Down(f)` | `assigned_up_i(f)` / `assigned_down_i(f)` (a sentinela 0 já é o "sem elevador" da especificação) |
| `RequestHallUp_OK(f)` | `f >= 0 & f < MAX_FLOOR` e depois `pending = FALSE & assigned = 0` |
| `RequestHallDown_OK(f)` | `f > 0 & f <= MAX_FLOOR` e depois `pending = FALSE & assigned = 0` |
| `AssignElevatorUp/Down_OK(f)` | `f` no intervalo e depois `pending_*_i(f)` |
| `RequestCabin_OK(e, f)` | `e`, `f` nos intervalos e depois `f /= current_floor_i(e) & cabin_req_i(e, f) = FALSE` |
| `MoveOneStep_OK(e)` | `e` no intervalo e depois `doors_open_i(e) = FALSE` |
| `OpenDoors_OK(e)` | `e` no intervalo e depois portas fechadas e andar atual é alvo (cabine ou chamada atribuída a `e`) |
| `CloseDoors_OK(e)` | `e` no intervalo e depois `doors_open_i(e)` |

As `_OK` são **totais** (pré-condição só de tipo, `INT`): testam primeiro se os
parâmetros estão nas faixas e só então leem os arrays, então podem ser chamadas
com qualquer inteiro.

---

## Passo 6 -- Implementar AssignElevatorUp e AssignElevatorDown

**Status:** Concluído

A especificação escolhe com `ANY chosen_elevator WHERE ... dispatch_cost mínimo`.
A implementação faz uma varredura `WHILE` de `1` a `ELEVATOR_COUNT` guardando o
menor custo visto (`best_cost` começa em `2 * MAX_FLOOR + 1`, acima de qualquer
custo possível). Em empate fica o elevador de menor índice, uma das escolhas
permitidas pelo `ANY`.

O custo de cada elevador é calculado sem `max`, `bool` nem `BOOL_TO_NAT` (que não são B0):

```b
floor_here := current_floor_i(elevator);
IF floor_here <= call_floor THEN cost := call_floor - floor_here
ELSE cost := floor_here - call_floor END;
dir_here := travel_direction_i(elevator);
IF not(dir_here = idle or (dir_here = up & call_floor >= floor_here)) THEN
    cost := cost + MAX_FLOOR
END;
```

Invariante do laço (para as POs de refinamento):

```b
elevator  : 1..(ELEVATOR_COUNT + 1) & chosen : 1..ELEVATOR_COUNT &
best_cost : 0..(2 * MAX_FLOOR + 1) &
(elevator = 1 => best_cost = 2 * MAX_FLOOR + 1) &
(elevator > 1 => best_cost = cost_i(chosen, call_floor, up)) &
!other.(other : 1..(elevator - 1) => best_cost <= cost_i(other, call_floor, up))
```

`cost_i` (em `DEFINITIONS` da implementação) é a mesma fórmula de `dispatch_cost`
da máquina abstrata, escrita sobre as variáveis concretas. Variante:
`ELEVATOR_COUNT + 1 - elevator`.

---

## Passo 7 -- Implementar MoveOneStep e OpenDoors

**Status:** Concluído

**MoveOneStep:** varredura `WHILE` de `0` a `MAX_FLOOR`; para cada andar que é alvo
do elevador (destino de cabine ou chamada atribuída a ele) calcula a distância e
guarda o alvo mais próximo (em empate, o andar mais baixo). Depois do laço, se achou
alvo, sobe ou desce um andar na direção dele. Se o elevador já está num alvo, a menor
distância é 0 e ele não se move, como na especificação
(`IF targets /= {} & current_floor(elevator) /: targets`).

O invariante do laço diz que, se nenhum alvo foi achado, nenhum andar já visitado é
alvo; e, se foi achado, `best` é alvo, `best_dist` é a distância até ele e nenhum alvo
já visitado está mais perto.

**OpenDoors:** acesso direto. Abre as portas, põe o elevador em `idle`, limpa
`cabin_req_i(e, andar)` e zera `assigned_up_i(andar)` / `assigned_down_i(andar)`
**só se** a chamada for deste elevador (mesmo efeito do `<<|` da especificação).

---

## Passo 8 -- Verificação de Tipo, B0 Check, Geração de POs e Prova

**Status:** Concluído (com prova automática; o enunciado não exige o provador interativo)

`make provar` roda, pelo `bbatch` do Atelier-B, o type check, a geração de POs e o
provador automático (força 2) nos quatro componentes, e grava o resumo em
`docs/provas.txt`.

| Componente | POs | Provadas automaticamente | Sem prova automática |
|---|---|---|---|
| `ElevatorContext` | 0 | 0 | 0 |
| `ElevatorContext_i` | 3 | 3 (100%) | 0 |
| `ElevatorSystem` | 151 | 151 (100%) | 0 |
| `ElevatorSystem_i` | 422 | 330 (78%) | 92 |

### Onde estão as 92 POs sem prova automática e por que valem

| Onde | POs | Por que valem |
|---|---|---|
| `AssignElevatorUp` / `AssignElevatorDown` | 18 + 18 | Invariante do laço: `cost` calculado no corpo é igual a `cost_i` (mesma fórmula, com `IF` no lugar de `max` e `BOOL_TO_NAT`); o mínimo acumulado continua mínimo ao incluir mais um elevador; ao sair do laço (`elevator = ELEVATOR_COUNT + 1`) o quantificador cobre todos os elevadores, que é exatamente a condição do `ANY` |
| `MoveOneStep` | 18 + 3 de boa definição | Invariante do laço do alvo mais próximo (mesmo raciocínio do mínimo acumulado); a distância absoluta preserva a ordem do `squared_distance` da especificação; `floor_here + 1 <= MAX_FLOOR` porque só sobe se existe alvo `best > floor_here` e `best <= MAX_FLOOR` |
| `OpenDoors` | 18 | Ligações com conjuntos: zerar `assigned_up_i(andar)` só quando vale `elevador` é o mesmo que `({andar} /\ assigned_up_calls~[{e}]) <<| assigned_up_calls`; o resto é atualização pontual de array |
| `Initialisation` | 3 | `ELEVATORS_I <| ((0..ELEVATOR_COUNT) * {v}) = ELEVATORS * {v}` |
| `_OK`, `Query*`, `RequestCabin`, `CloseDoors` | 14 | Leitura ou escrita de uma célula de array contra a pertinência no conjunto ligado a ela (ex.: `pending_up_i(f) = bool(f : pending_up_i~[{TRUE}])`) |

### Evidência extra: teste de refinamento

Como parte das POs ficou sem prova automática, `make testar` executa
`testes/teste_refinamento.py`: roda milhares de operações aleatórias no **código C
gerado** e, em paralelo, num modelo que segue a máquina abstrata ao pé da letra.
Depois de cada operação confere que o estado concreto é igual ao abstrato, que o
invariante abstrato vale, que todas as `_OK` concordam com a especificação (inclusive
com parâmetros fora da faixa) e que as escolhas de `AssignElevator*` e `MoveOneStep`
estão entre as permitidas pelo `ANY`. Resultado em 2026-12-09 (30 andares, 4 elevadores): 3 execuções de 20 000
passos, sem nenhuma divergência.

---

## Passo 9 -- Geração automática do código C

**Status:** Concluído

`make gerar` (script `scripts/atelierb.sh`) cria um projeto Atelier-B temporário em
`build/atelierb/`, roda type check e B0 Check e traduz com o tradutor C do Atelier-B
(`b2c`, perfil C9X) as duas implementações:

| Gerado | Conteúdo |
|---|---|
| `codigo/gerado/ElevatorContext.h` | enum `ElevatorContext__DIRECTION` e `#define` de `MAX_FLOOR` e `ELEVATOR_COUNT` |
| `codigo/gerado/ElevatorContext_i.c` | inicialização do contexto |
| `codigo/gerado/ElevatorSystem.h` | protótipos das operações (`ElevatorSystem__RequestHallUp`, ...) |
| `codigo/gerado/ElevatorSystem_i.c` | arrays e corpo das operações |

Foi usado `b2c` por componente, e não o `p2c` do projeto inteiro, porque o `p2c` exige
uma máquina raiz que **importe** `ElevatorContext` (hoje ela só é vista com `SEES`).

O código gerado fica versionado, para que a interface compile sem o Atelier-B.

---

## Passo 10 -- Interface de terminal

**Arquivo:** `codigo/interface/main.c`
**Status:** Concluído

Interface ncurses que desenha o prédio (andares de `0` a `MAX_FLOOR`), os elevadores
(andar, direção, portas), as chamadas de corredor (pendente `??` ou atribuída `E2`) e
os destinos de cabine (`**`). Inclui **só** os headers gerados (`ElevatorSystem.h`,
que inclui `ElevatorContext.h`) e bibliotecas padrão.

É "burra": para cada comando chama a `_OK` e, se ela devolver `TRUE`, a operação; se
devolver `FALSE`, só mostra a recusa no registro de operações. A simulação automática
(tecla `p` ou espaço) também não tem regra própria: em cada passo despacha as chamadas
e, para cada elevador, tenta fechar, abrir ou mover, nessa ordem, chamando as `_OK`.

`make rodar` compila e abre. Teclas: setas (andar/elevador), `s`/`d` (chamar para
subir/descer), `c` (destino na cabine), `a` (despachar), `m` (mover), `o`/`f`
(abrir/fechar), espaço (um passo), `p` (simulação automática), `q` (sair).

---

## Descrição dos problemas encontrados

Como a primeira etapa do trabalho (modelagem das máquinas abstratas `ElevatorContext.mch` e `ElevatorSystem.mch`) foi desenvolvida antes da aula sobre implementação em B0, várias construções puramente matemáticas precisaram ser refatoradas para que o verificador **B0 Check** do Atelier-B aprovasse os componentes indo diretamente da `MACHINE` para a `IMPLEMENTATION` (sem a criação de uma máquina `.ref` intermediária).

Abaixo estão documentados todos os problemas encontrados durante essa transição e as soluções aplicadas:

### 1. Decisão Arquitetural: Refinamento Direto (`MACHINE` $\rightarrow$ `IMPLEMENTATION`) vs. Máquina Intermediária (`.ref`)
* **Problema:** Ao tentar executar o B0 Check, surgiram erros nas máquinas abstratas (`.mch`), levantando a dúvida sobre a necessidade de criar uma máquina `.ref` intermediária.
* **Análise e Solução:** No Método B, mesmo sem `.ref`, o B0 Check verifica as `CONCRETE_CONSTANTS` e as assinaturas/pré-condições das `OPERATIONS` da máquina abstrata porque elas definem a interface pública traduzida para código C/Ada. Criar uma `.ref` não resolveria esses bloqueios (pois ela não pode redeclarar constantes do contexto nem alterar assinaturas) e ainda duplicaria o volume de Obrigações de Prova (POs). Optou-se por manter o refinamento direto e adequar a fronteira B0 nas `.mch`.

### 2. Erros de Sintaxe e Estrutura de Cláusulas
* **Caractere inválido no cabeçalho:** Presença de barra antes de `MACHINE` (`/MACHINE ElevatorSystem`), fazendo o parser do Atelier-B falhar logo na linha 1 e acusar falta de fechamento (`No "END" keyword matching component's MACHINE keyword`). **Solução:** Remoção da barra inicial e conferência do balanceamento dos blocos `END`.
* **Vírgula sobrando em listas:** Presença de vírgula após o último identificador em `CONCRETE_CONSTANTS` (`CABIN_SIZE,`), o que é rejeitado pela gramática B. **Solução:** Remoção da vírgula final.
* **Cláusula `VALUES` na máquina abstrata:** Tentativa de inserir `VALUES` dentro de `ElevatorContext.mch`. No Método B, `VALUES` é exclusiva de `IMPLEMENTATION` (`.imp`). **Solução:** Remoção da cláusula `VALUES` do `.mch` e manutenção apenas em `ElevatorContext_i.imp`.

### 3. Constantes Concretas vs. Abstratas (`BOOL_TO_NAT`)
* **Problema:** A constante `BOOL_TO_NAT : BOOL --> {0, 1}` estava declarada em `CONCRETE_CONSTANTS` (e anteriormente em `CONSTANTS`, que o Atelier-B trata como concreta por padrão). O B0 Check acusou dois erros (`Invalid destination set extensive set for a total function` e `Invalid typing expression relation for concrete constant BOOL_TO_NAT`), pois o B0 não permite conjuntos enumerados por extensão (`{0, 1}`) como contradomínio nem `BOOL` como domínio de indexação de arrays concretos.
* **Solução:** Como `BOOL_TO_NAT` é usada apenas em expressões matemáticas (`DEFINITIONS` / especificações de custo) e não precisa gerar código final, ela foi movida para `ABSTRACT_CONSTANTS` em `ElevatorContext.mch` (com tipagem explícita `BOOL --> {0, 1}` em `PROPERTIES`) e removida da cláusula `VALUES` de `ElevatorContext_i.imp`.

### 4. Conjuntos Infinitos (`INTEGER`) na Tipagem de Constantes e Operações
* **Problema:** O B0 Check rejeitou declarações como `MAX_FLOOR : INTEGER` em `ElevatorContext.mch` e `requested_floor : INTEGER` nas pré-condições (`PRE`) das operações em `ElevatorSystem.mch` (`Invalid range identifier... typing expression`), pois `INTEGER` e `NATURAL` são conjuntos infinitos não implementáveis.
* **Solução:**
  * Em `ElevatorContext.mch`, `INTEGER` foi substituído pelo intervalo concreto finito `1..MAXINT`.
  * Em `ElevatorSystem.mch`, os parâmetros das operações foram tipados com intervalos concretos (`0..MAX_FLOOR`, `1..ELEVATOR_COUNT`) ou tipos base B0 (`NAT`, `BOOL`, `DIRECTION`), mantendo as guardas lógicas de negócio (como `requested_floor < MAX_FLOOR` em `RequestHallUp` e `requested_floor > 0` em `RequestHallDown`).

### 5. Expressões Aritméticas Compostas em Arrays e Condições de `WHILE` (superado na revisão de 2026-12-09)
* **Problema:** Em `ElevatorSystem_i.imp`, tanto a tipagem do array linearizado `cabin_req_i : (1..(ELEVATOR_COUNT * (MAX_FLOOR + 1))) --> BOOL` quanto a condição do loop `WHILE ii <= ELEVATOR_COUNT * (MAX_FLOOR + 1) DO` geraram o erro `binary expression is not a simple term`. O B0 exige que limites de arrays e comparações em estruturas de controle utilizem apenas **termos simples** (literais, variáveis ou constantes escalares únicas).
* **Solução:** Criação da constante concreta `CABIN_SIZE` (`= 40`, equivalente a `ELEVATOR_COUNT * (MAX_FLOOR + 1)`) em `ElevatorContext`, substituindo a expressão composta tanto na tipagem do array no `INVARIANT` quanto na guarda do loop L3 na `INITIALISATION`.

### 6. Invariante de Ligação (*Linking Invariant*) e Construções Não-B0 (revisto: ver problema 8)
* **Problema:** Na primeira versão do `INVARIANT` de `ElevatorSystem_i.imp`, o uso de quantificadores universais (`!ff`), compreensões de conjuntos (`{ff | ...}`) e imagem inversa (`~`) para ligar os arrays concretos às variáveis abstratas foi rejeitado pelo B0 Check. Além disso, verificou-se a regra de que variáveis concretas não podem repetir o nome das variáveis abstratas (exigindo o sufixo `_i`).
* **Solução:** O `INVARIANT` foi refatorado para manter apenas a tipagem B0 das variáveis concretas (Bloco A), os predicados pontuais de fronteira (Bloco B) e as igualdades diretas permitidas com variáveis da máquina refinada `REFINES` (Bloco C), delegando a consistência dos mapeamentos de conjuntos/relações ao código determinístico das operações e à verificação via Model Check no ProB2-UI.

### 7. Remoção de Operações que Retornavam Conjuntos e Relações
* **Problema:** Operações originais de consulta como `GetElevatorCabinRequests`, `GetPendingCalls` e `GetAssignedCalls` retornavam conjuntos ou relações matemáticas, o que é proibido na interface de uma `IMPLEMENTATION` B0.
* **Solução:** Substituição dessas operações por consultas escalares pontuais `O(1)` (`QueryCabinRequest`, `QueryPendingUp`, `QueryPendingDown`, `QueryAssignedUp`, `QueryAssignedDown`) que retornam `BOOL` ou `0..ELEVATOR_COUNT`.

### 8. Ligações retiradas do invariante (revisão de 2026-12-09)
* **Problema:** a revisão anterior do Passo 3 retirou do `INVARIANT` da implementação as ligações de `pending_*`, `assigned_*` e `cabin_requests`, acreditando que o B0 Check recusava quantificadores, compreensões e imagem inversa ali. Sem essas ligações, as POs de refinamento das operações que usam essas variáveis não podem ser provadas.
* **Solução:** testado no Atelier-B: o B0 Check só verifica o código, não os predicados. As ligações foram recolocadas, escritas com imagem inversa, subtração de imagem e restrição de domínio.

### 9. Arrays que não começam em 0
* **Problema:** com o B0 Check passando, o tradutor C recusou `ElevatorSystem_i` com "The lower bound of array should be zero" para os arrays indexados por elevador (`1..ELEVATOR_COUNT`).
* **Solução:** os arrays passaram a ir de `0` a `ELEVATOR_COUNT`, com a posição 0 sem uso, e a ligação considera só `1..ELEVATOR_COUNT` (`ELEVATORS_I <| ...`).

### 10. Acesso a array em condições
* **Problema:** o B0 Check recusou condições como `IF assigned_up_i(f) = elevator THEN` e `bool(pending_up_i(f) = FALSE)` com "array item is not a simple term".
* **Solução:** o valor do array é lido antes para uma variável local e a condição usa a variável.

### 11. Tradução do projeto inteiro (`p2c`)
* **Problema:** o `p2c` (tradução do projeto) recusou o projeto porque `ElevatorContext` é visto (`SEES`) mas não importado por nenhuma máquina.
* **Solução:** tradução componente a componente com `b2c`, que gera os mesmos `.c`/`.h` sem precisar de uma máquina raiz.

### 12. Caminho com espaços no Atelier-B pela linha de comando
* **Problema:** o comando `crp` (criar projeto) do `bbatch` não aceita caminhos com espaços, e a pasta do projeto tem espaços.
* **Solução:** o script roda o `bbatch` de dentro da pasta de trabalho e passa caminhos relativos.
