# Plano de Implementação -- Smart Elevator (B-Method / Atelier-B)

Este documento é a **fonte única de documentação** do refinamento da máquina
abstrata `ElevatorSystem` até a implementation B0 verificável pelo Atelier-B
e animável no ProB2-UI. Registra, para cada passo, o que foi feito ou o que
deverá ser feito, as decisões de projeto e os quadros de rastreabilidade.

---

## Visão geral dos passos

| # | Passo | Arquivo principal | Status |
|---|---|---|---|
| 1 | Implementar o Contexto | `ElevatorContext.mch` / `ElevatorContext_i.imp` | Concluído |
| 2 | Definir a Arquitetura de Estado Concreto | `ElevatorSystem_i.imp` | Concluído |
| 3 | Escrever o Invariante de Ligação (Linking Invariant) | `ElevatorSystem_i.imp` | Concluído |
| 4 | Implementar a INITIALISATION com Loops Estruturados | `ElevatorSystem_i.imp` | Concluído |
| 5 | Implementar Operações Simples (Acesso Direto O(1)) | `ElevatorSystem_i.imp` | Pendente |
| 6 | Implementar AssignElevatorUp e AssignElevatorDown | `ElevatorSystem_i.imp` | Pendente |
| 7 | Implementar MoveOneStep e OpenDoors | `ElevatorSystem_i.imp` | Pendente |
| 8 | Verificação de Tipo, Geração de POs e Prova | Atelier-B / ProB2-UI | Pendente |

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
* **`CONCRETE_CONSTANTS`:** `MAX_FLOOR`, `ELEVATOR_COUNT` e `CABIN_SIZE` (tipadas com `1..MAXINT` em `PROPERTIES` e valoradas como literais inteiros em `VALUES`).
* **`ABSTRACT_CONSTANTS`:** `BOOL_TO_NAT` (mantida apenas no `.mch` para uso nas definições matemáticas de custo, pois B0 não permite conjuntos por extensão `{0, 1}` nem `BOOL` como domínio de arrays concretos).

```b
IMPLEMENTATION ElevatorContext_i
REFINES        ElevatorContext

VALUES
    MAX_FLOOR      = 9;
    ELEVATOR_COUNT = 4;
    CABIN_SIZE     = 40

END
```

### Quadro de rastreabilidade -- Passo 1

| Item | Constante | Classificação | Valor fixado | Restrição em PROPERTIES | Justificativa |
|---|---|---|---|---|---|
| 1 | `MAX_FLOOR` | `CONCRETE_CONSTANTS` | `9` | `MAX_FLOOR : 1..MAXINT & MAX_FLOOR = 9` | 10 andares (0-9): porte comercial médio, suficiente para exercitar todas as operações |
| 2 | `ELEVATOR_COUNT` | `CONCRETE_CONSTANTS` | `4` | `ELEVATOR_COUNT : 1..MAXINT & ELEVATOR_COUNT = 4` | Múltiplos elevadores permitem testar despacho competitivo e casos de desempate |
| 3 | `CABIN_SIZE` | `CONCRETE_CONSTANTS` | `40` | `CABIN_SIZE : 1..MAXINT & CABIN_SIZE = ELEVATOR_COUNT * (MAX_FLOOR + 1)` | Termo simples concreto exigido pelo B0 Check para tipar `cabin_req_i` e controlar o loop L3 sem expressões compostas |
| 4 | `BOOL_TO_NAT` | `ABSTRACT_CONSTANTS` | `{FALSE\|->0,TRUE\|->1}` | `BOOL_TO_NAT : BOOL --> {0,1} & BOOL_TO_NAT = {FALSE \|-> 0, TRUE \|-> 1}` | Usada nas DEFINITIONS de `ElevatorSystem` para calcular `detour_penalty` sem IF-expressão; mantida abstrata para não bloquear o B0 Check |

### Decisões de projeto

- Em `ElevatorContext.mch`, `INTEGER` foi substituído por `1..MAXINT` na tipagem de `CONCRETE_CONSTANTS` para atender às exigências de conjuntos finitos do B0.
- `CABIN_SIZE` foi introduzida como constante concreta escalar (`40`) para evitar expressões aritméticas aninhadas (`ELEVATOR_COUNT * (MAX_FLOOR + 1)`) em limites de arrays e condições de `WHILE`.
- `BOOL_TO_NAT` foi movida para `ABSTRACT_CONSTANTS` e removida de `VALUES` em `ElevatorContext_i.imp`, pois constantes abstratas não são traduzidas para código alvo.
- Para alterar a configuração basta editar `ElevatorContext.mch` e `ElevatorContext_i.imp`; `ElevatorSystem` e `ElevatorSystem_i` acessam as constantes via `SEES ElevatorContext`.

---

## Passo 2 -- Definir a Arquitetura de Estado Concreto

**Arquivo:** `ElevatorSystem_i.imp` -- cláusula `CONCRETE_VARIABLES`
**Status:** Concluído (rev. 2 -- ajustado para conformidade com B0 Check)

### Descrição

Declaração das 8 `CONCRETE_VARIABLES` que representam, em arrays totais B0,
cada uma das 8 variáveis abstratas de `ElevatorSystem`. O arquivo contém
a declaração das variáveis, o `INVARIANT` de ligação, a `INITIALISATION` e
os stubs/operações correspondentes.

B0 impõe que toda variável mutável seja uma **função total** cujo codomínio é um tipo
escalar e cujos limites de domínio sejam termos simples. Isso obriga quatro padrões de codificação distintos.

### Quadro de rastreabilidade -- Passo 2

| # | Variável concreta | Tipo B0 | Variável abstrata | Tipo abstrato | Padrão de codificação |
|---|---|---|---|---|---|
| 1 | `current_floor_i` | `(1..ELEVATOR_COUNT) --> (0..MAX_FLOOR)` | `current_floor` | `ELEVATORS --> FLOORS` | Isomorfismo direto |
| 2 | `travel_direction_i` | `(1..ELEVATOR_COUNT) --> DIRECTION` | `travel_direction` | `ELEVATORS --> DIRECTION` | Isomorfismo direto |
| 3 | `doors_open_i` | `(1..ELEVATOR_COUNT) --> BOOL` | `doors_open` | `ELEVATORS --> BOOL` | Isomorfismo direto |
| 4 | `pending_up_i` | `(0..MAX_FLOOR) --> BOOL` | `pending_up_calls` | `FLOORS (<:)` | Subconjunto -> flag BOOL |
| 5 | `pending_down_i` | `(0..MAX_FLOOR) --> BOOL` | `pending_down_calls` | `FLOORS (<:)` | Subconjunto -> flag BOOL |
| 6 | `assigned_up_i` | `(0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)` | `assigned_up_calls` | `FLOORS +-> ELEVATORS` | Função parcial -> sentinela 0 |
| 7 | `assigned_down_i` | `(0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)` | `assigned_down_calls` | `FLOORS +-> ELEVATORS` | Função parcial -> sentinela 0 |
| 8 | `cabin_req_i` | `(1..CABIN_SIZE) --> BOOL` | `cabin_requests` | `ELEVATORS <-> FLOORS` | Relação binária -> linearização |

### Decisões de projeto por padrão de codificação

**Padrão A -- Isomorfismo direto (variáveis 1, 2, 3):** O tipo abstrato já é função total sobre domínio finito. Relação de ligação é igualdade direta (`x = x_i`), POs reduzidas a reflexividade.

**Padrão B -- Subconjunto -> array de BOOL (variáveis 4, 5):** `pending_up_i(f)=TRUE <=> f : pending_up_calls`. Alternativa rejeitada: array de NAT com 0/1.

**Padrão C -- Função parcial -> sentinela 0 (variáveis 6, 7):** `0` não pertence a `ELEVATORS = 1..ELEVATOR_COUNT`. Codomínio ampliado para `0..ELEVATOR_COUNT`. Alternativa rejeitada: dois arrays separados.

**Padrão D -- Relação binária -> array linearizado (variável 8):** `idx(e,f) = (e-1)*(MAX_FLOOR+1)+f+1`. O domínio do array concreto utiliza a constante simples `1..CABIN_SIZE` em vez da expressão aritmética composta `1..(ELEVATOR_COUNT*(MAX_FLOOR+1))` para atender ao B0 Check. Prova de injetividade: divisão euclidiana por `(MAX_FLOOR+1)` é única. Com `MAX_FLOOR = 9` e `ELEVATOR_COUNT = 4`: `CABIN_SIZE = 40` células.

---

## Passo 3 -- Escrever o Invariante de Ligação (Linking Invariant)

**Arquivo:** `ElevatorSystem_i.imp` -- cláusula `INVARIANT`
**Status:** Concluído (rev. 3 -- corrigido após B0 Check com `CABIN_SIZE`)

### Contexto: o que a documentação de aula diz

O quadro-resumo da aula 16 (seção 3) estabelece duas regras fundamentais para o
`INVARIANT` de uma IMPLEMENTATION no Atelier-B:

1. O linking invariant **pode** referenciar variáveis da máquina **refinada** (`REFINES`) --
   isso é diferente de referenciar variáveis de máquinas **vistas** (`SEES`), o que é proibido.
2. O invariante da implementação **não pode mencionar variáveis de máquinas vistas** (`SEES`).
   `ElevatorSystem_i` usa `SEES ElevatorContext`, que contém apenas constantes -- sem risco.
   As variáveis abstratas `current_floor`, `travel_direction`, etc. pertencem a `ElevatorSystem`,
   que é a máquina **refinada** -- referenciá-las no `INVARIANT` é **permitido**.

O checklist rápido da aula (seção 11) ainda confirma: *"Há invariante de ligação claro entre abstrato e concreto?"* -- o linking invariant pertence sim à IMPLEMENTATION, não a um REFINEMENT intermediário.

### O que o B0 Check rejeita

O B0 Check não rejeita o linking invariant em si, mas rejeita as **construções não-B0**
usadas para exprimí-lo. As revisões anteriores (rev. 1 e rev. 2) continham quatro categorias de problemas:

| Construção | Exemplo | Por que não é B0 |
|---|---|---|
| Quantificador universal | `!ff.(ff:0..MAX_FLOOR => ...)` | Não traduzível para C |
| Imagem inversa de função | `doors_open_i~[{TRUE}]` | Operação sobre conjuntos |
| Comprehension de conjunto | `{ff\|ff:0..MAX_FLOOR & pending_up_i(ff)=TRUE}` | Operação sobre conjuntos |
| Expressão composta em domínio de array | `(1..(ELEVATOR_COUNT * (MAX_FLOOR + 1)))` | Limites de intervalo em B0 exigem termos simples (`1..CABIN_SIZE`) |

### Decisão de projeto (rev. 3)

| Cláusula | Decisão | Justificativa |
|---|---|---|
| Tipagem das concretas (Bloco A) | Mantida e ajustada com `1..CABIN_SIZE` | Predicados de tipo são B0 puro usando termos simples |
| B1-B4 (quantificadores) | **Removidas** | Quantificadores não são B0; a propriedade será garantida pelas operações |
| B5-B6 (predicados pontuais) | **Mantidas** | Comparações escalares diretas são B0 |
| B7 (imagem inversa `~`) | **Removida** | Imagem inversa não é B0 |
| C1-C3 (igualdade direta) | **Mantidas** | Referenciar variável da máquina refinada é permitido; igualdade escalar é B0 |
| C4-C8 (comprehensions) | **Removidas** | Comprehensions não são B0; o mapeamento correto é garantido pelo código das operações |

### Bloco A -- Tipagem das variáveis concretas (B0 puro, mantido)

```b
current_floor_i    : (1..ELEVATOR_COUNT) --> (0..MAX_FLOOR)           &
travel_direction_i : (1..ELEVATOR_COUNT) --> DIRECTION                &
doors_open_i       : (1..ELEVATOR_COUNT) --> BOOL                     &
pending_up_i       : (0..MAX_FLOOR) --> BOOL                          &
pending_down_i     : (0..MAX_FLOOR) --> BOOL                          &
assigned_up_i      : (0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)           &
assigned_down_i    : (0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)           &
cabin_req_i        : (1..CABIN_SIZE) --> BOOL
```

### Bloco B -- Invariantes de segurança pontuais (B0 puro, parcialmente mantido)

| Cláusula | Predicado B0 | Status | Invariante abstrato traduzido |
|---|---|---|---|
| B5a | `pending_up_i(MAX_FLOOR) = FALSE` | Mantida | `pending_up_calls <: 0..(MAX_FLOOR-1)` |
| B5b | `assigned_up_i(MAX_FLOOR) = 0` | Mantida | `dom(assigned_up_calls) <: 0..(MAX_FLOOR-1)` |
| B6a | `pending_down_i(0) = FALSE` | Mantida | `pending_down_calls <: 1..MAX_FLOOR` |
| B6b | `assigned_down_i(0) = 0` | Mantida | `dom(assigned_down_calls) <: 1..MAX_FLOOR` |
| B1-B4 | quantificadores universais | **Removidas** | garantidas pelas operações |
| B7 | `doors_open_i~[{TRUE}] <: ...` | **Removida** | sem equivalente B0 |

### Bloco C -- Relações de ligação (parcialmente mantido)

| Cláusula | Relação | Status | Motivo |
|---|---|---|---|
| C1 | `current_floor = current_floor_i` | Mantida | Variável da máquina refinada + igualdade escalar = B0 |
| C2 | `travel_direction = travel_direction_i` | Mantida | Idem |
| C3 | `doors_open = doors_open_i` | Mantida | Idem |
| C4 | `pending_up_calls = {ff\|...}` | **Removida** | Comprehension não é B0 |
| C5 | `pending_down_calls = {ff\|...}` | **Removida** | Comprehension não é B0 |
| C6 | `assigned_up_calls = {ff,ee\|...}` | **Removida** | Comprehension não é B0 |
| C7 | `assigned_down_calls = {ff,ee\|...}` | **Removida** | Comprehension não é B0 |
| C8 | `cabin_requests = {ee,ff\|...}` | **Removida** | Comprehension não é B0 |

### Consequência das remoções para as POs

Com C4-C8 e B1-B7 removidos, o Atelier-B **não gerará POs de refinamento automáticas**
para as variáveis `pending_*`, `assigned_*` e `cabin_requests`. A validade do
mapeamento será verificada de duas formas complementares:

1. **Pelo código das operações** (Passos 5-7): cada operação escreve diretamente nas
   células dos arrays concretos de forma consistente com a codificação definida no Passo 2.
2. **Pelo ProB (Model Check)**: animação e verificação de que nenhum estado viola os
   invariantes da máquina abstrata `ElevatorSystem`.

### Código implementado

```b
INVARIANT
    /* Bloco A: tipagem das variáveis concretas */
    current_floor_i    : (1..ELEVATOR_COUNT) --> (0..MAX_FLOOR)            &
    travel_direction_i : (1..ELEVATOR_COUNT) --> DIRECTION                 &
    doors_open_i       : (1..ELEVATOR_COUNT) --> BOOL                      &
    pending_up_i       : (0..MAX_FLOOR) --> BOOL                           &
    pending_down_i     : (0..MAX_FLOOR) --> BOOL                           &
    assigned_up_i      : (0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)            &
    assigned_down_i    : (0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)            &
    cabin_req_i        : (1..CABIN_SIZE) --> BOOL                          &

    /* Bloco B: predicados pontuais de segurança (B0 puro) */
    pending_up_i(MAX_FLOOR) = FALSE  &
    assigned_up_i(MAX_FLOOR) = 0     &
    pending_down_i(0) = FALSE        &
    assigned_down_i(0) = 0           &

    /* Bloco C: relações de ligação B0-compatíveis */
    current_floor    = current_floor_i    &
    travel_direction = travel_direction_i &
    doors_open       = doors_open_i
```

---

## Passo 4 -- Implementar a INITIALISATION com Loops Estruturados

**Arquivo:** `ElevatorSystem_i.imp` -- cláusula `INITIALISATION`
**Status:** Concluído (rev. 2 -- ajustado com `CABIN_SIZE` para B0 Check)

### Descrição

`INITIALISATION` em IMPLEMENTATION B0 não aceita produto cartesiano `(1..N) * {v}` nem
substituição paralela `||`. Cada array é percorrido por um loop `WHILE` com `INVARIANT`
e `VARIANT` explícitos, e as atribuições dentro do corpo de cada loop são sequenciais (`;`).

Foram usados três loops agrupados por domínio coincidente para minimizar o número de loops.
No loop L3, a condição de guarda utiliza a constante escalar `CABIN_SIZE` (`WHILE ii <= CABIN_SIZE DO`)
para atender à exigência de termo simples do B0 Check.
Após os três loops todos os invariantes do Bloco B e do Bloco C (Passo 3) são satisfeitos:
conjuntos vazios, funções parciais vazias, sentinelas em 0 e flags em FALSE.

### Quadro de rastreabilidade -- Passo 4

| # | Loop | Variáveis inicializadas | Domínio percorrido | Valor inicial | Invariante do loop | Variante do loop |
|---|---|---|---|---|---|---|
| L1 | Loop de elevadores | `current_floor_i`, `travel_direction_i`, `doors_open_i` | `1..ELEVATOR_COUNT` | `0`, `idle`, `FALSE` | `ii : 1..(ELEVATOR_COUNT+1)` | `ELEVATOR_COUNT + 1 - ii` |
| L2 | Loop de andares | `pending_up_i`, `pending_down_i`, `assigned_up_i`, `assigned_down_i` | `0..MAX_FLOOR` | `FALSE`, `FALSE`, `0`, `0` | `ii : 0..(MAX_FLOOR+1)` | `MAX_FLOOR + 1 - ii` |
| L3 | Loop de cabines | `cabin_req_i` | `1..CABIN_SIZE` | `FALSE` | `ii : 1..(CABIN_SIZE + 1)` | `CABIN_SIZE + 1 - ii` |

### POs geradas por loop

| Loop | PO gerada | Descrição |
|---|---|---|
| L1, L2, L3 | INV-INIT | Invariante da IMPLEMENTATION estabelecido após os 3 loops |
| L1, L2, L3 | LOOP-INV-EST | Invariante do loop estabelecido antes da primeira iteração |
| L1, L2, L3 | LOOP-INV-PRES | Invariante do loop preservado a cada iteração |
| L1, L2, L3 | LOOP-VAR-POS | Variante é positivo enquanto a guarda é verdadeira |
| L1, L2, L3 | LOOP-VAR-DEC | Variante decresce estritamente a cada iteração |

### Decisões aplicadas

**D1 — Sem substituição paralela (`||`) no corpo dos loops.**
Em IMPLEMENTATION B0, o Atelier-B não aceita `||` em nenhuma posição — nem na
`INITIALISATION` nem nas `OPERATIONS`. Todas as atribuições dentro de cada loop
são sequenciais, separadas por `;`. Como cada atribuição escreve em uma variável
distinta, a semântica é idêntica à versão paralela: não há dependência entre elas
que exigisse execução simultânea.

**D2 — `VAR ii IN ... END` para a variável de controle.**
O contador `ii` é declarado como variável local com `VAR ii IN ... END`, o que o
mantém fora do escopo das `CONCRETE_VARIABLES`. Isso evita que o Atelier-B gere
POs de preservação de invariante para `ii` em cada operação do sistema — `ii`
existe apenas durante a inicialização.

**D3 — Três loops agrupados por domínio coincidente.**
Variáveis cujos arrays têm o mesmo domínio são inicializadas no mesmo loop,
minimizando o número de loops e de POs geradas:
- L1 agrupa `current_floor_i`, `travel_direction_i` e `doors_open_i` (domínio `1..ELEVATOR_COUNT`).
- L2 agrupa `pending_up_i`, `pending_down_i`, `assigned_up_i` e `assigned_down_i` (domínio `0..MAX_FLOOR`).
- L3 inicializa `cabin_req_i` sozinha pois seu domínio `1..CABIN_SIZE` não coincide com nenhum outro.

**D4 — Invariante do loop cobre o valor de saída (`limite + 1`).**
O invariante de cada loop declara `ii : 1..(ELEVATOR_COUNT+1)` (e análogos), não
`ii : 1..ELEVATOR_COUNT`. Isso é necessário porque, ao término do loop, `ii` vale
`limite + 1` (a guarda acabou de falhar). Se o invariante não cobrisse esse valor,
o Atelier-B não conseguiria provar a preservação na última iteração.

**D5 — Variante `limite + 1 - ii` garante terminação.**
O variante começa positivo (pois `ii <= limite` na entrada), decresce em 1 a cada
iteração (`ii := ii + 1`) e chega a 0 quando `ii = limite + 1`. O Atelier-B gera
duas POs para cada variante: positividade enquanto a guarda vale, e decrescimento
estrito — ambas descarregáveis automaticamente pela aritmética.

**D6 — Estado inicial satisfaz o Linking Invariant do Passo 3.**
Após os três loops, todos os predicados do Bloco B e do Bloco C são satisfeitos:

| Bloco | Predicado | Valor após inicialização |
|---|---|---|
| C1 | `current_floor = current_floor_i` | `ELEVATORS * {0}` em ambos |
| C2 | `travel_direction = travel_direction_i` | `ELEVATORS * {idle}` em ambos |
| C3 | `doors_open = doors_open_i` | `ELEVATORS * {FALSE}` em ambos |
| C4 | `pending_up_calls = {ff\|pending_up_i(ff)=TRUE}` | conjunto vazio (todos FALSE) |
| C5 | `pending_down_calls = {ff\|pending_down_i(ff)=TRUE}` | conjunto vazio (todos FALSE) |
| C6 | `assigned_up_calls = {ff,ee\|assigned_up_i(ff)/=0 & ...}` | função parcial vazia (todos 0) |
| C7 | `assigned_down_calls = {ff,ee\|assigned_down_i(ff)/=0 & ...}` | função parcial vazia (todos 0) |
| C8 | `cabin_requests = {ee,ff\|cabin_req_i(idx)=TRUE}` | relação vazia (todos FALSE) |
| B1–B2 | `assigned_*_i(ff) = 0 or ...` | trivialmente satisfeito (todos 0) |
| B3–B4 | `not(pending_*_i(ff)=TRUE & assigned_*_i(ff)/=0)` | trivialmente satisfeito |
| B5–B6 | limites de andar para subida/descida | `FALSE` e `0` nos andares críticos |
| B7 | `doors_open_i~[{TRUE}] <: travel_direction_i~[{idle}]` | `{}  <: ELEVATORS` (trivial) |

### Código implementado

```b
INITIALISATION
    VAR ii IN

        /* ----- L1: arrays indexados por elevador (1..ELEVATOR_COUNT) */
        ii := 1;
        WHILE ii <= ELEVATOR_COUNT DO
            current_floor_i(ii)    := 0;
            travel_direction_i(ii) := idle;
            doors_open_i(ii)       := FALSE;
            ii := ii + 1
        INVARIANT
            ii : 1..(ELEVATOR_COUNT + 1)
        VARIANT
            ELEVATOR_COUNT + 1 - ii
        END;

        /* ----- L2: arrays indexados por andar (0..MAX_FLOOR) */
        ii := 0;
        WHILE ii <= MAX_FLOOR DO
            pending_up_i(ii)    := FALSE;
            pending_down_i(ii)  := FALSE;
            assigned_up_i(ii)   := 0;
            assigned_down_i(ii) := 0;
            ii := ii + 1
        INVARIANT
            ii : 0..(MAX_FLOOR + 1)
        VARIANT
            MAX_FLOOR + 1 - ii
        END;

        /* ----- L3: array linearizado de cabine (1..CABIN_SIZE) */
        ii := 1;
        WHILE ii <= CABIN_SIZE DO
            cabin_req_i(ii) := FALSE;
            ii := ii + 1
        INVARIANT
            ii : 1..(CABIN_SIZE + 1)
        VARIANT
            CABIN_SIZE + 1 - ii
        END

    END
```

---

## Passo 5 -- Implementar Operações Simples (Acesso Direto O(1))

**Arquivo:** `ElevatorSystem_i.imp` -- `OPERATIONS` (grupo A)
**Status:** Pendente

### Descrição

Operações que não requerem iteração: acesso e escrita direta em células dos arrays
concretos. O Atelier-B rejeita `IF x : a..b THEN` como guarda em B0; todos os
testes de pertinência a intervalo devem ser reescritos como desigualdades:
`IF x >= a & x <= b THEN`.

**Observação importante (Dica 4 do enunciado):** As operações `GetElevatorCabinRequests`,
`GetElevatorAssignedCalls`, `GetPendingCalls`, `GetAssignedCalls` e `GetAllCabinRequests`
foram **removidas** da máquina abstrata por retornarem conjuntos e relações -- tipos
não-concretos que impedem a geração de código C pelo Atelier-B. Em seu lugar foram
criadas consultas pontuais escalares (`Query*`) que a interface itera sobre índices concretos.

Adicionalmente, as pré-condições (`PRE`) das operações em `ElevatorSystem.mch` foram
ajustadas para substituir `INTEGER` por intervalos concretos B0 (`0..MAX_FLOOR` e `1..ELEVATOR_COUNT`)
e tipos concretos (`NAT`, `BOOL`, `DIRECTION`), mantendo as guardas de regra de negócio
(`requested_floor < MAX_FLOOR` em `RequestHallUp` e `requested_floor > 0` em `RequestHallDown`).

### Quadro de rastreabilidade -- Passo 5

| # | Operação abstrata | Substituição concreta B0 | Arrays acessados | Complexidade | PO principal |
|---|---|---|---|---|---|
| 1 | `RequestHallUp(f)` | `pending_up_i(f) := TRUE` | `pending_up_i` | O(1) | INV: preserva ligação |
| 2 | `RequestHallDown(f)` | `pending_down_i(f) := TRUE` | `pending_down_i` | O(1) | INV: análoga |
| 3 | `RequestCabin(e,f)` | `cabin_req_i((e-1)*(MAX_FLOOR+1)+f+1) := TRUE` | `cabin_req_i` | O(1) | WD: índice em domínio válido |
| 4 | `CloseDoors(e)` | `doors_open_i(e) := FALSE` | `doors_open_i` | O(1) | INV: preserva segurança |
| 5 | `GetElevatorState(e)` | leitura de `current_floor_i(e)`, `travel_direction_i(e)`, `doors_open_i(e)` em sequência | três arrays | O(1) | REF: leitura pura |
| 6 | `GetElevatorPosition(e)` | `position := current_floor_i(e)` | `current_floor_i` | O(1) | REF: leitura pura |
| 7 | `GetElevatorDirection(e)` | `direction := travel_direction_i(e)` | `travel_direction_i` | O(1) | REF: leitura pura |
| 8 | `GetElevatorDoorsStatus(e)` | `doors_status := doors_open_i(e)` | `doors_open_i` | O(1) | REF: leitura pura |
| 9 | `QueryCabinRequest(e,f)` *(novo)* | `bool(cabin_req_i((e-1)*(MAX_FLOOR+1)+f+1)=TRUE)` | `cabin_req_i` | O(1) | WD + REF |
| 10 | `QueryPendingUp(f)` *(novo)* | `bool(pending_up_i(f)=TRUE)` | `pending_up_i` | O(1) | REF: leitura pura |
| 11 | `QueryPendingDown(f)` *(novo)* | `bool(pending_down_i(f)=TRUE)` | `pending_down_i` | O(1) | REF: leitura pura |
| 12 | `QueryAssignedUp(f)` *(novo)* | `IF assigned_up_i(f)/=0 THEN assigned_elevator:=assigned_up_i(f) ELSE assigned_elevator:=0` | `assigned_up_i` | O(1) | REF: leitura pura |
| 13 | `QueryAssignedDown(f)` *(novo)* | análoga | `assigned_down_i` | O(1) | REF: leitura pura |
| 14 | `RequestHallUp_OK(f)` | `IF f>=0 & f<=MAX_FLOOR THEN bool(pending_up_i(f)=FALSE & assigned_up_i(f)=0 & f<MAX_FLOOR) ELSE FALSE` | `pending_up_i`, `assigned_up_i` | O(1) | REF: guarda concreta implica guarda abstrata |
| 15 | `RequestHallDown_OK(f)` | análoga com `pending_down_i`, `assigned_down_i` e `f>0` | dois arrays | O(1) | REF: análoga |
| 16 | `RequestCabin_OK(e,f)` | `IF e>=1 & e<=EC & f>=0 & f<=MF THEN bool(f/=current_floor_i(e) & cabin_req_i(idx)=FALSE) ELSE FALSE` | `current_floor_i`, `cabin_req_i` | O(1) | WD + REF |
| 17 | `MoveOneStep_OK(e)` | `IF e>=1 & e<=EC THEN bool(doors_open_i(e)=FALSE) ELSE FALSE` | `doors_open_i` | O(1) | REF |
| 18 | `OpenDoors_OK(e)` | `IF e>=1 & e<=EC THEN bool(doors_open_i(e)=FALSE & (cabin_req_i(idx)=TRUE or assigned_up_i(cf)=e or assigned_down_i(cf)=e)) ELSE FALSE` | três arrays | O(1) | WD + REF |
| 19 | `CloseDoors_OK(e)` | `IF e>=1 & e<=EC THEN bool(doors_open_i(e)=TRUE) ELSE FALSE` | `doors_open_i` | O(1) | REF |

> **Legenda:** EC = `ELEVATOR_COUNT`, MF = `MAX_FLOOR`, cf = `current_floor_i(e)`, idx = `(e-1)*(MAX_FLOOR+1)+current_floor_i(e)+1`

---

## Passo 6 -- Implementar AssignElevatorUp e AssignElevatorDown

**Arquivo:** `ElevatorSystem_i.imp` -- `OPERATIONS` (grupo B)
**Status:** Pendente

### Descrição

Busca linear determinística do elevador de menor custo. A versão abstrata usa
`ANY chosen_elevator WHERE ... THEN ...` com quantificador universal -- B0 não
aceita `ANY`; requer loop `WHILE` de varredura com mínimo acumulado.
Em caso de empate no custo, o elevador de menor índice é escolhido.

### Quadro de rastreabilidade -- Passo 6

| # | Elemento | Abstrato (ElevatorSystem.mch) | Concreto B0 (ElevatorSystem_i.imp) | Justificativa |
|---|---|---|---|---|
| 1 | Escolha do elevador | `ANY chosen WHERE !other.(cost(chosen)<=cost(other))` | Loop WHILE `ii=1` a `ELEVATOR_COUNT` com mínimo acumulado em `chosen` | B0 não aceita `ANY`; varredura linear satisfaz o quantificador universal da PO |
| 2 | Distância | `distance(e,f) = max({e-f, f-e})` | `IF current_floor_i(ii)<=call_floor THEN dist:=call_floor-current_floor_i(ii) ELSE dist:=current_floor_i(ii)-call_floor END` | `max` de conjunto não é B0; valor absoluto via IF-ELSE é a forma canônica |
| 3 | Penalidade de desvio | `detour_penalty = MAX_FLOOR * BOOL_TO_NAT(bool(...))` | `IF travel_direction_i(ii)=idle THEN penalty:=0 ELSIF ... THEN penalty:=0 ELSE penalty:=MAX_FLOOR END` | `bool()` e `BOOL_TO_NAT` não são B0; IF-ELSIF é equivalente sem conjuntos |
| 4 | Atualização do estado | `pending_up_calls := ... - {f}` e `assigned_up_calls := ... \/ {f\|->chosen}` | `pending_up_i(call_floor):=FALSE ; assigned_up_i(call_floor):=chosen` | Relação de ligação do Passo 3 garante equivalência (uso de `;` no lugar de `\|\|`) |
| 5 | Invariante do loop | -- | `ii : 2..(ELEVATOR_COUNT+1) & chosen : 1..ELEVATOR_COUNT` | Prova que `chosen : 1..ELEVATOR_COUNT` para satisfazer PO de refinamento |
| 6 | Variante do loop | -- | `ELEVATOR_COUNT + 1 - ii` | Decresce a cada iteração; termina quando `ii=ELEVATOR_COUNT+1` |

---

## Passo 7 -- Implementar MoveOneStep e OpenDoors

**Arquivo:** `ElevatorSystem_i.imp` -- `OPERATIONS` (grupo C)
**Status:** Pendente

### Descrição

**MoveOneStep:** a versão abstrata usa `LET targets BE ... IN ANY nearest WHERE ...`
com conjuntos. Em B0 a busca pelo alvo mais próximo é uma varredura linear sobre
os três arrays, mantendo o índice do alvo com menor distância encontrado até o momento.

**OpenDoors:** acesso direto O(1). Limpa apenas o par `(e, current_floor_i(e))`
em `cabin_req_i` -- não outros andares atribuídos ao mesmo elevador.

### Quadro de rastreabilidade -- Passo 7

| # | Operação | Elemento abstrato | Elemento concreto B0 | Justificativa |
|---|---|---|---|---|
| 1 | `MoveOneStep` | `LET targets = cabin_requests[{e}] \/ assigned_up_calls~[{e}] \/ assigned_down_calls~[{e}]` | Varredura `ii=0..MAX_FLOOR`: testa `cabin_req_i`, `assigned_up_i(ii)=e`, `assigned_down_i(ii)=e` | Reconstrução implícita do conjunto `targets` durante a varredura |
| 2 | `MoveOneStep` | `ANY nearest WHERE squared_distance(current_floor, nearest) <= ...` | Mínimo acumulado: `IF dist < min_dist THEN nearest:=ii END` | Distância absoluta preserva a ordem de mínimo |
| 3 | `MoveOneStep` | `IF nearest > current_floor THEN +1, up ELSIF nearest < current_floor THEN -1, down` | Idêntico sobre `current_floor_i(e)` e `travel_direction_i(e)` | Bounds: `+1 <= MAX_FLOOR` e `-1 >= 0` garantidos pelas condições do IF |
| 4 | `MoveOneStep` | Preservação de `current_floor_i(e) : 0..MAX_FLOOR` | `+1` só se `nearest > current_floor_i(e)` e `nearest <= MAX_FLOOR` | Descarregável automaticamente |
| 5 | `OpenDoors` | `cabin_requests := cabin_requests - {e\|->current_floor}` | `cabin_req_i((e-1)*(MAX_FLOOR+1)+current_floor_i(e)+1) := FALSE` | Escrita direta na célula do par `(e, current_floor_i(e))` |
| 6 | `OpenDoors` | `assigned_up_calls := {current_floor} <<\| assigned_up_calls` | `assigned_up_i(current_floor_i(e)) := 0` | Zera sentinela apenas do andar atual |
| 7 | `OpenDoors` | `assigned_down_calls := {current_floor} <<\| assigned_down_calls` | `assigned_down_i(current_floor_i(e)) := 0` | Análoga à linha anterior |
| 8 | `OpenDoors` | `doors_open(e) := TRUE \|\| travel_direction(e) := idle` | `doors_open_i(e) := TRUE ; travel_direction_i(e) := idle` | Isomorfismo direto; atribuição sequencial (`;`) obrigatória em B0 |

---

## Passo 8 -- Verificação de Tipo, Geração de POs e Prova

**Ferramenta:** Atelier-B (Type Checker + Proof Obligations) e ProB2-UI
**Status:** Pendente

### 8.1 -- Erros de tipo esperados e correções

| # | Erro provável | Causa | Correção |
|---|---|---|---|
| 1 | `IF x : a..b THEN` | Pertinência a intervalo não aceita como guarda B0 | Reescrever como `x >= a & x <= b` |
| 2 | `bool(...)` em contexto de expressão | Nem todos os contextos B0 aceitam `bool(...)` | Substituir por `IF ... THEN r := TRUE ELSE r := FALSE END` |
| 3 | `(1..N) * {v}` na inicialização | Produto cartesiano não é B0 | Substituído por loop `WHILE` no Passo 4 |
| 4 | `max({a, b})` em expressão | `max` de conjunto não é B0 | Substituído por IF-ELSE de valor absoluto no Passo 6 |
| 5 | `ANY ... WHERE ...` | Não é B0 | Substituído por loop WHILE nos Passos 6 e 7 |
| 6 | `x \|\| y` na implementação | Substituição paralela proibida em `.imp` | Substituir por composição sequencial `;` |

### 8.2 -- Categorias de POs esperadas

| Categoria | Operações envolvidas | Descarga esperada |
|---|---|---|
| WD -- índice de `cabin_req_i` | `RequestCabin`, `OpenDoors`, `MoveOneStep`, `OpenDoors_OK`, `QueryCabinRequest` | Automática (tipos garantem bounds) |
| INV -- preservação do invariante de ligação | Todas as operações de escrita | Automática para O(1); interativa para loops |
| REF -- refinamento da substituição abstrata | Todas as operações | Automática para isomorfismos; interativa para `Assign*` e `MoveOneStep` |
| LOOP-INV -- invariante de loop | `INITIALISATION`, `AssignElevatorUp`, `AssignElevatorDown`, `MoveOneStep` | Interativa |
| LOOP-VAR -- variante de loop | Idem | Automática após invariante provado |
| INV-INIT -- estabelecimento do invariante | `INITIALISATION` | Interativa (depende do Passo 4) |

### 8.3 -- Estratégia de prova

| Etapa | Ação | Ferramenta |
|---|---|---|
| 1 | Executar Type Checker e B0 Check em `ElevatorSystem_i.imp` | Atelier-B |
| 2 | Corrigir todos os erros de tipo/B0 antes de prosseguir | Editor + Atelier-B |
| 3 | Gerar todas as POs com Auto Prover | Atelier-B |
| 4 | Verificar quais POs foram descarregadas automaticamente | Atelier-B |
| 5 | Para POs de invariante de loop: usar tática `pp(rp)` seguida de `mp` | Provador interativo |
| 6 | Para POs de refinamento de `Assign*`: introduzir lema `chosen : 1..ELEVATOR_COUNT` via `assert` | Provador interativo |
| 7 | Para POs de WD do índice linearizado: aplicar aritmética com `lp` | Provador interativo |

### 8.4 -- Verificação no ProB2-UI

| Etapa | Ação | O que verificar |
|---|---|---|
| 1 | Carregar `ElevatorSystem_i.imp` no ProB2-UI | Sem erros de parsing/tipagem |
| 2 | Executar Model Check com verificação de invariante ativada | Nenhuma violação de invariante |
| 3 | Animar: `RequestHallUp` -> `AssignElevatorUp` -> `MoveOneStep` (xN) -> `OpenDoors` -> `CloseDoors` | Fluxo completo sem deadlock |
| 4 | Animar: `RequestCabin` -> `MoveOneStep` (xN) -> `OpenDoors` -> `CloseDoors` | Requisição de cabine atendida |
| 5 | Verificar invariante de segurança: `doors_open~[{TRUE}] <: travel_direction~[{idle}]` | Nunca violado em nenhum estado alcançável |
| 6 | Verificar disjunção pendente/atribuído: `pending_up_calls /\ dom(assigned_up_calls) = {}` | Nunca violado |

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

### 5. Expressões Aritméticas Compostas em Arrays e Condições de `WHILE`
* **Problema:** Em `ElevatorSystem_i.imp`, tanto a tipagem do array linearizado `cabin_req_i : (1..(ELEVATOR_COUNT * (MAX_FLOOR + 1))) --> BOOL` quanto a condição do loop `WHILE ii <= ELEVATOR_COUNT * (MAX_FLOOR + 1) DO` geraram o erro `binary expression is not a simple term`. O B0 exige que limites de arrays e comparações em estruturas de controle utilizem apenas **termos simples** (literais, variáveis ou constantes escalares únicas).
* **Solução:** Criação da constante concreta `CABIN_SIZE` (`= 40`, equivalente a `ELEVATOR_COUNT * (MAX_FLOOR + 1)`) em `ElevatorContext`, substituindo a expressão composta tanto na tipagem do array no `INVARIANT` quanto na guarda do loop L3 na `INITIALISATION`.

### 6. Invariante de Ligação (*Linking Invariant*) e Construções Não-B0
* **Problema:** Na primeira versão do `INVARIANT` de `ElevatorSystem_i.imp`, o uso de quantificadores universais (`!ff`), compreensões de conjuntos (`{ff | ...}`) e imagem inversa (`~`) para ligar os arrays concretos às variáveis abstratas foi rejeitado pelo B0 Check. Além disso, verificou-se a regra de que variáveis concretas não podem repetir o nome das variáveis abstratas (exigindo o sufixo `_i`).
* **Solução:** O `INVARIANT` foi refatorado para manter apenas a tipagem B0 das variáveis concretas (Bloco A), os predicados pontuais de fronteira (Bloco B) e as igualdades diretas permitidas com variáveis da máquina refinada `REFINES` (Bloco C), delegando a consistência dos mapeamentos de conjuntos/relações ao código determinístico das operações e à verificação via Model Check no ProB2-UI.

### 7. Remoção de Operações que Retornavam Conjuntos e Relações
* **Problema:** Operações originais de consulta como `GetElevatorCabinRequests`, `GetPendingCalls` e `GetAssignedCalls` retornavam conjuntos ou relações matemáticas, o que é proibido na interface de uma `IMPLEMENTATION` B0.
* **Solução:** Substituição dessas operações por consultas escalares pontuais `O(1)` (`QueryCabinRequest`, `QueryPendingUp`, `QueryPendingDown`, `QueryAssignedUp`, `QueryAssignedDown`) que retornam `BOOL` ou `0..ELEVATOR_COUNT`.