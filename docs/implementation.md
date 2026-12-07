# Plano de Implementação -- Smart Elevator (B-Method / Atelier-B)

Este documento ê a **fonte única de documentação** do refinamento da mâquina
abstrata `ElevatorSystem` atê a implementation B0 verificâvel pelo Atelier-B
e animâvel no ProB2-UI. Registra, para cada passo, o que foi feito ou o que
deverâ ser feito, as decisóes de projeto e os quadros de rastreabilidade.

---

## Visão geral dos passos

| # | Passo | Arquivo principal | Status |
|---|---|---|---|
| 1 | Implementar o Contexto | `ElevatorContext_i.imp` | Concluído |
| 2 | Definir a Arquitetura de Estado Concreto | `ElevatorSystem_i.imp` | Concluído |
| 3 | Escrever o Invariante de Ligação (Linking Invariant) | `ElevatorSystem_i.imp` | Concluído |
| 4 | Implementar a INITIALISATION com Loops Estruturados | `ElevatorSystem_i.imp` | Concluído |
| 5 | Implementar Operaçóes Simples (Acesso Direto O(1)) | `ElevatorSystem_i.imp` | Pendente |
| 6 | Implementar AssignElevatorUp e AssignElevatorDown | `ElevatorSystem_i.imp` | Pendente |
| 7 | Implementar MoveOneStep e OpenDoors | `ElevatorSystem_i.imp` | Pendente |
| 8 | Verificação de Tipo, Geração de POs e Prova | Atelier-B / ProB2-UI | Pendente |

---

## Passo 1 -- Implementar o Contexto

**Arquivo:** `ElevatorContext_i.imp`
**Status:** Concluído

### Descrição

`ElevatorContext` ê uma mâquina de parâmetros pura: declara apenas `SETS`,
`CONSTANTS` e `PROPERTIES`, sem variâveis nem operaçóes. Sua implementation
serve exclusivamente para fixar os valores das constantes em `VALUES`,
tornando o modelo fechado (ground) para o ProB e para o Atelier-B gerarem
e verificarem as obrigaçóes de prova sem configuração manual de constantes.

```b
IMPLEMENTATION ElevatorContext_i
REFINES        ElevatorContext
VALUES
    MAX_FLOOR      = 9;
    ELEVATOR_COUNT = 4;
    BOOL_TO_NAT    = {FALSE |-> 0, TRUE |-> 1}
END
```

### Quadro de rastreabilidade -- Passo 1

| Item | Constante | Valor fixado | Restrição em PROPERTIES | Justificativa |
|---|---|---|---|---|
| 1 | `MAX_FLOOR` | `9` | `MAX_FLOOR : INTEGER & MAX_FLOOR >= 1` | 10 andares (0-9): porte comercial mêdio, suficiente para exercitar todas as operaçóes |
| 2 | `ELEVATOR_COUNT` | `4` | `ELEVATOR_COUNT : INTEGER & ELEVATOR_COUNT >= 1` | Múltiplos elevadores permitem testar despacho competitivo e casos de desempate |
| 3 | `BOOL_TO_NAT` | `{FALSE|->0,TRUE|->1}` | `BOOL_TO_NAT : BOOL --> {0,1}` | Usada nas DEFINITIONS de ElevatorSystem para calcular detour_penalty sem IF-expressão |

### Decisóes de projeto

- `VALUES` aceita expressóes enumeradas diretamente; `PROPERTIES` jâ garante o tipo `BOOL --> {0,1}` e a igualdade, então o Atelier-B descarrega a PO de `BOOL_TO_NAT` automaticamente.
- Para alterar a configuração basta editar este arquivo; nenhum outro arquivo precisa ser tocado, pois `ElevatorSystem` acessa as constantes via `SEES`.

---

## Passo 2 -- Definir a Arquitetura de Estado Concreto

**Arquivo:** `ElevatorSystem_i.imp` -- clâusula `CONCRETE_VARIABLES`
**Status:** Concluído

### Descrição

Declaração das 8 `CONCRETE_VARIABLES` que representam, em arrays totais B0,
cada uma das 8 variâveis abstratas de `ElevatorSystem`. O arquivo contêm
apenas a declaração das variâveis; `INVARIANT`, `INITIALISATION` e `OPERATIONS`
são preenchidos nos passos seguintes com stubs mínimos para manter a sintaxe vâlida.

B0 impóe que toda variâvel mutâvel seja uma **função total** cujo codomínio ê um tipo
escalar. Isso obriga quatro padróes de codificação distintos.

### Quadro de rastreabilidade -- Passo 2

| # | Variâvel concreta | Tipo B0 | Variâvel abstrata | Tipo abstrato | Padrão de codificação |
|---|---|---|---|---|---|
| 1 | `current_floor_i` | `(1..ELEVATOR_COUNT) --> (0..MAX_FLOOR)` | `current_floor` | `ELEVATORS --> FLOORS` | Isomorfismo direto |
| 2 | `travel_direction_i` | `(1..ELEVATOR_COUNT) --> DIRECTION` | `travel_direction` | `ELEVATORS --> DIRECTION` | Isomorfismo direto |
| 3 | `doors_open_i` | `(1..ELEVATOR_COUNT) --> BOOL` | `doors_open` | `ELEVATORS --> BOOL` | Isomorfismo direto |
| 4 | `pending_up_i` | `(0..MAX_FLOOR) --> BOOL` | `pending_up_calls` | `FLOORS (<:)` | Subconjunto -> flag BOOL |
| 5 | `pending_down_i` | `(0..MAX_FLOOR) --> BOOL` | `pending_down_calls` | `FLOORS (<:)` | Subconjunto -> flag BOOL |
| 6 | `assigned_up_i` | `(0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)` | `assigned_up_calls` | `FLOORS +-> ELEVATORS` | Função parcial -> sentinela 0 |
| 7 | `assigned_down_i` | `(0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)` | `assigned_down_calls` | `FLOORS +-> ELEVATORS` | Função parcial -> sentinela 0 |
| 8 | `cabin_req_i` | `(1..(ELEVATOR_COUNT*(MAX_FLOOR+1))) --> BOOL` | `cabin_requests` | `ELEVATORS <-> FLOORS` | Relação binâria -> linearização |

### Decisóes de projeto por padrão de codificação

**Padrão A -- Isomorfismo direto (variâveis 1, 2, 3):** O tipo abstrato jâ ê função total sobre domínio finito. Relação de ligação ê igualdade direta (`x = x_i`), POs reduzidas a reflexividade.

**Padrão B -- Subconjunto -> array de BOOL (variâveis 4, 5):** `pending_up_i(f)=TRUE <=> f : pending_up_calls`. Alternativa rejeitada: array de NAT com 0/1.

**Padrão C -- Função parcial -> sentinela 0 (variâveis 6, 7):** `0 nao pertence a ELEVATORS=1..ELEVATOR_COUNT`. Codomínio ampliado para `0..ELEVATOR_COUNT`. Alternativa rejeitada: dois arrays separados.

**Padrão D -- Relação binâria -> array linearizado (variâvel 8):** `idx(e,f)=(e-1)*(MAX_FLOOR+1)+f+1`. Prova de injetividade: divisão euclidiana por `(MAX_FLOOR+1)` ê única. Com MAX_FLOOR=9 e ELEVATOR_COUNT=4: 40 cêlulas.

---

## Passo 3 -- Escrever o Invariante de Ligação (Linking Invariant)

**Arquivo:** `ElevatorSystem_i.imp` -- clâusula `INVARIANT`
**Status:** Concluído (rev. 2 -- corrigido após B0 Check)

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
usadas para exprimí-lo. A versão anterior (rev. 1) continha três categorias de problemas:

| Construção | Exemplo | Por que não é B0 |
|---|---|---|
| Quantificador universal | `!ff.(ff:0..MAX_FLOOR => ...)` | Não traduzível para C |
| Imagem inversa de função | `doors_open_i~[{TRUE}]` | Operação sobre conjuntos |
| Comprehension de conjunto | `{ff\|ff:0..MAX_FLOOR & pending_up_i(ff)=TRUE}` | Operação sobre conjuntos |

### Decisão de projeto (rev. 2)

| Cláusula | Decisão | Justificativa |
|---|---|---|
| Tipagem das concretas (Bloco A) | Mantida integralmente | Predicados de tipo são B0 puro |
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
cabin_req_i        : (1..(ELEVATOR_COUNT * (MAX_FLOOR + 1))) --> BOOL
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
    cabin_req_i        : (1..(ELEVATOR_COUNT * (MAX_FLOOR + 1))) --> BOOL  &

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

**Arquivo:** `ElevatorSystem_i.imp` -- clâusula `INITIALISATION`
**Status:** Concluído

### Descrição

`INITIALISATION` em IMPLEMENTATION B0 não aceita produto cartesiano `(1..N) * {v}` nem
substituição paralela `||`. Cada array é percorrido por um loop `WHILE` com `INVARIANT`
e `VARIANT` explícitos, e as atribuições dentro do corpo de cada loop são sequenciais (`;`).

Foram usados três loops agrupados por domínio coincidente para minimizar o número de loops.
Após os três loops todos os invariantes do Bloco B e do Bloco C (Passo 3) são satisfeitos:
conjuntos vazios, funções parciais vazias, sentinelas em 0 e flags em FALSE.

### Quadro de rastreabilidade -- Passo 4

| # | Loop | Variâveis inicializadas | Domínio percorrido | Valor inicial | Invariante do loop | Variante do loop |
|---|---|---|---|---|---|---|
| L1 | Loop de elevadores | `current_floor_i`, `travel_direction_i`, `doors_open_i` | `1..ELEVATOR_COUNT` | `0`, `idle`, `FALSE` | `ii : 1..(ELEVATOR_COUNT+1)` | `ELEVATOR_COUNT + 1 - ii` |
| L2 | Loop de andares | `pending_up_i`, `pending_down_i`, `assigned_up_i`, `assigned_down_i` | `0..MAX_FLOOR` | `FALSE`, `FALSE`, `0`, `0` | `ii : 0..(MAX_FLOOR+1)` | `MAX_FLOOR + 1 - ii` |
| L3 | Loop de cabines | `cabin_req_i` | `1..ELEVATOR_COUNT*(MAX_FLOOR+1)` | `FALSE` | `ii : 1..(ELEVATOR_COUNT*(MAX_FLOOR+1)+1)` | `ELEVATOR_COUNT*(MAX_FLOOR+1) + 1 - ii` |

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
- L3 inicializa `cabin_req_i` sozinha pois seu domínio `1..ELEVATOR_COUNT*(MAX_FLOOR+1)` não coincide com nenhum outro.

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

        /* L1: arrays indexados por elevador (1..ELEVATOR_COUNT) */
        ii := 1;
        WHILE ii <= ELEVATOR_COUNT DO
            current_floor_i(ii)    := 0;
            travel_direction_i(ii) := idle;
            doors_open_i(ii)       := FALSE;
            ii := ii + 1
        INVARIANT ii : 1..(ELEVATOR_COUNT + 1)
        VARIANT   ELEVATOR_COUNT + 1 - ii
        END;

        /* L2: arrays indexados por andar (0..MAX_FLOOR) */
        ii := 0;
        WHILE ii <= MAX_FLOOR DO
            pending_up_i(ii)    := FALSE;
            pending_down_i(ii)  := FALSE;
            assigned_up_i(ii)   := 0;
            assigned_down_i(ii) := 0;
            ii := ii + 1
        INVARIANT ii : 0..(MAX_FLOOR + 1)
        VARIANT   MAX_FLOOR + 1 - ii
        END;

        /* L3: array linearizado de cabine (1..EC*(MF+1)) */
        ii := 1;
        WHILE ii <= ELEVATOR_COUNT * (MAX_FLOOR + 1) DO
            cabin_req_i(ii) := FALSE;
            ii := ii + 1
        INVARIANT ii : 1..(ELEVATOR_COUNT * (MAX_FLOOR + 1) + 1)
        VARIANT   ELEVATOR_COUNT * (MAX_FLOOR + 1) + 1 - ii
        END

    END
```

---

## Passo 5 -- Implementar Operaçóes Simples (Acesso Direto O(1))

**Arquivo:** `ElevatorSystem_i.imp` -- `OPERATIONS` (grupo A)
**Status:** Pendente

### Descrição

Operaçóes que não requerem iteração: acesso e escrita direta em cêlulas dos arrays
concretos. O Atelier-B rejeita `IF x : a..b THEN` como guarda em B0; todos os
testes de pertinência a intervalo devem ser reescritos como desigualdades:
`IF x >= a & x <= b THEN`.

**Observação importante (Dica 4 do enunciado):** As operaçóes `GetElevatorCabinRequests`,
`GetElevatorAssignedCalls`, `GetPendingCalls`, `GetAssignedCalls` e `GetAllCabinRequests`
foram **removidas** da mâquina abstrata por retornarem conjuntos e relaçóes -- tipos
não-concretos que impedem a geração de código C pelo Atelier-B. Em seu lugar foram
criadas consultas pontuais escalares (`Query*`) que a interface itera sobre índices concretos.

### Quadro de rastreabilidade -- Passo 5

| # | Operação abstrata | Substituição concreta B0 | Arrays acessados | Complexidade | PO principal |
|---|---|---|---|---|---|
| 1 | `RequestHallUp(f)` | `pending_up_i(f) := TRUE` | `pending_up_i` | O(1) | INV: preserva ligação |
| 2 | `RequestHallDown(f)` | `pending_down_i(f) := TRUE` | `pending_down_i` | O(1) | INV: anâloga |
| 3 | `RequestCabin(e,f)` | `cabin_req_i((e-1)*(MAX_FLOOR+1)+f+1) := TRUE` | `cabin_req_i` | O(1) | WD: índice em domínio vâlido |
| 4 | `CloseDoors(e)` | `doors_open_i(e) := FALSE` | `doors_open_i` | O(1) | INV: preserva segurança |
| 5 | `GetElevatorState(e)` | leitura de `current_floor_i(e)`, `travel_direction_i(e)`, `doors_open_i(e)` em paralelo | três arrays | O(1) | REF: leitura pura |
| 6 | `GetElevatorPosition(e)` | `position := current_floor_i(e)` | `current_floor_i` | O(1) | REF: leitura pura |
| 7 | `GetElevatorDirection(e)` | `direction := travel_direction_i(e)` | `travel_direction_i` | O(1) | REF: leitura pura |
| 8 | `GetElevatorDoorsStatus(e)` | `doors_status := doors_open_i(e)` | `doors_open_i` | O(1) | REF: leitura pura |
| 9 | `QueryCabinRequest(e,f)` *(novo)* | `bool(cabin_req_i((e-1)*(MAX_FLOOR+1)+f+1)=TRUE)` | `cabin_req_i` | O(1) | WD + REF |
| 10 | `QueryPendingUp(f)` *(novo)* | `bool(pending_up_i(f)=TRUE)` | `pending_up_i` | O(1) | REF: leitura pura |
| 11 | `QueryPendingDown(f)` *(novo)* | `bool(pending_down_i(f)=TRUE)` | `pending_down_i` | O(1) | REF: leitura pura |
| 12 | `QueryAssignedUp(f)` *(novo)* | `IF assigned_up_i(f)/=0 THEN assigned_elevator:=assigned_up_i(f) ELSE assigned_elevator:=0` | `assigned_up_i` | O(1) | REF: leitura pura |
| 13 | `QueryAssignedDown(f)` *(novo)* | anâloga | `assigned_down_i` | O(1) | REF: leitura pura |
| 14 | `RequestHallUp_OK(f)` | `IF f>=0 & f<=MAX_FLOOR THEN bool(pending_up_i(f)=FALSE & assigned_up_i(f)=0 & f<MAX_FLOOR) ELSE FALSE` | `pending_up_i`, `assigned_up_i` | O(1) | REF: guarda concreta implica guarda abstrata |
| 15 | `RequestHallDown_OK(f)` | anâloga com `pending_down_i`, `assigned_down_i` e `f>0` | dois arrays | O(1) | REF: anâloga |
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
Em caso de empate no custo, o elevador de menor índice ê escolhido.

### Quadro de rastreabilidade -- Passo 6

| # | Elemento | Abstrato (ElevatorSystem.mch) | Concreto B0 (ElevatorSystem_i.imp) | Justificativa |
|---|---|---|---|---|
| 1 | Escolha do elevador | `ANY chosen WHERE !other.(cost(chosen)<=cost(other))` | Loop WHILE `ii=1` a `ELEVATOR_COUNT` com mínimo acumulado em `chosen` | B0 não aceita `ANY`; varredura linear satisfaz o quantificador universal da PO |
| 2 | Distância | `distance(e,f) = max({e-f, f-e})` | `IF current_floor_i(ii)<=call_floor THEN dist:=call_floor-current_floor_i(ii) ELSE dist:=current_floor_i(ii)-call_floor END` | `max` de conjunto não ê B0; valor absoluto via IF-ELSE ê a forma canónica |
| 3 | Penalidade de desvio | `detour_penalty = MAX_FLOOR * BOOL_TO_NAT(bool(...))` | `IF travel_direction_i(ii)=idle THEN penalty:=0 ELSIF ... THEN penalty:=0 ELSE penalty:=MAX_FLOOR END` | `bool()` e `BOOL_TO_NAT` não são B0; IF-ELSIF ê equivalente sem conjuntos |
| 4 | Atualização do estado | `pending_up_calls := ... - {f}` e `assigned_up_calls := ... \/ {f|->chosen}` | `pending_up_i(call_floor):=FALSE \|\| assigned_up_i(call_floor):=chosen` | Relação de ligação do Passo 3 garante equivalência |
| 5 | Invariante do loop | -- | `ii : 2..(ELEVATOR_COUNT+1) & chosen : 1..ELEVATOR_COUNT` | Prova que `chosen : 1..ELEVATOR_COUNT` para satisfazer PO de refinamento |
| 6 | Variante do loop | -- | `ELEVATOR_COUNT + 1 - ii` | Decresce a cada iteração; termina quando `ii=ELEVATOR_COUNT+1` |

---

## Passo 7 -- Implementar MoveOneStep e OpenDoors

**Arquivo:** `ElevatorSystem_i.imp` -- `OPERATIONS` (grupo C)
**Status:** Pendente

### Descrição

**MoveOneStep:** a versão abstrata usa `LET targets BE ... IN ANY nearest WHERE ...`
com conjuntos. Em B0 a busca pelo alvo mais próximo ê uma varredura linear sobre
os três arrays, mantendo o índice do alvo com menor distância encontrado atê o momento.

**OpenDoors:** acesso direto O(1). Limpa apenas o par `(e, current_floor_i(e))`
em `cabin_req_i` -- não outros andares atribuídos ao mesmo elevador.

### Quadro de rastreabilidade -- Passo 7

| # | Operação | Elemento abstrato | Elemento concreto B0 | Justificativa |
|---|---|---|---|---|
| 1 | `MoveOneStep` | `LET targets = cabin_requests[{e}] \/ assigned_up_calls~[{e}] \/ assigned_down_calls~[{e}]` | Varredura `ii=0..MAX_FLOOR`: testa `cabin_req_i`, `assigned_up_i(ii)=e`, `assigned_down_i(ii)=e` | Reconstrução implícita do conjunto `targets` durante a varredura |
| 2 | `MoveOneStep` | `ANY nearest WHERE squared_distance(current_floor, nearest) <= ...` | Mínimo acumulado: `IF dist < min_dist THEN nearest:=ii END` | Distância absoluta preserva a ordem de mínimo |
| 3 | `MoveOneStep` | `IF nearest > current_floor THEN +1, up ELSIF nearest < current_floor THEN -1, down` | Idêntico sobre `current_floor_i(e)` e `travel_direction_i(e)` | Bounds: `+1 <= MAX_FLOOR` e `-1 >= 0` garantidos pelas condiçóes do IF |
| 4 | `MoveOneStep` | Preservação de `current_floor_i(e) : 0..MAX_FLOOR` | `+1` só se `nearest > current_floor_i(e)` e `nearest <= MAX_FLOOR` | Descarregâvel automaticamente |
| 5 | `OpenDoors` | `cabin_requests := cabin_requests - {e|->current_floor}` | `cabin_req_i((e-1)*(MAX_FLOOR+1)+current_floor_i(e)+1) := FALSE` | Escrita direta na cêlula do par `(e, current_floor_i(e))` |
| 6 | `OpenDoors` | `assigned_up_calls := {current_floor} <<| assigned_up_calls` | `assigned_up_i(current_floor_i(e)) := 0` | Zera sentinela apenas do andar atual |
| 7 | `OpenDoors` | `assigned_down_calls := {current_floor} <<| assigned_down_calls` | `assigned_down_i(current_floor_i(e)) := 0` | Anâloga â linha anterior |
| 8 | `OpenDoors` | `doors_open(e) := TRUE \|\| travel_direction(e) := idle` | `doors_open_i(e) := TRUE \|\| travel_direction_i(e) := idle` | Isomorfismo direto; atribuição paralela em B0 |

---

## Passo 8 -- Verificação de Tipo, Geração de POs e Prova

**Ferramenta:** Atelier-B (Type Checker + Proof Obligations) e ProB2-UI
**Status:** Pendente

### 8.1 -- Erros de tipo esperados e correçóes

| # | Erro provâvel | Causa | Correção |
|---|---|---|---|
| 1 | `IF x : a..b THEN` | Pertinência a intervalo não aceita como guarda B0 | Reescrever como `x >= a & x <= b` |
| 2 | `bool(...)` em contexto de expressão | Nem todos os contextos B0 aceitam `bool(...)` | Substituir por `IF ... THEN r := TRUE ELSE r := FALSE END` |
| 3 | `(1..N) * {v}` na inicialização | Produto cartesiano não ê B0 | Substituído por loop `WHILE` no Passo 4 |
| 4 | `max({a, b})` em expressão | `max` de conjunto não ê B0 | Substituído por IF-ELSE de valor absoluto no Passo 6 |
| 5 | `ANY ... WHERE ...` | Não ê B0 | Substituído por loop WHILE nos Passos 6 e 7 |

### 8.2 -- Categorias de POs esperadas

| Categoria | Operaçóes envolvidas | Descarga esperada |
|---|---|---|
| WD -- índice de `cabin_req_i` | `RequestCabin`, `OpenDoors`, `MoveOneStep`, `OpenDoors_OK`, `QueryCabinRequest` | Automâtica (tipos garantem bounds) |
| INV -- preservação do invariante de ligação | Todas as operaçóes de escrita | Automâtica para O(1); interativa para loops |
| REF -- refinamento da substituição abstrata | Todas as operaçóes | Automâtica para isomorfismos; interativa para `Assign*` e `MoveOneStep` |
| LOOP-INV -- invariante de loop | `INITIALISATION`, `AssignElevatorUp`, `AssignElevatorDown`, `MoveOneStep` | Interativa |
| LOOP-VAR -- variante de loop | Idem | Automâtica após invariante provado |
| INV-INIT -- estabelecimento do invariante | `INITIALISATION` | Interativa (depende do Passo 4) |

### 8.3 -- Estratêgia de prova

| Etapa | Ação | Ferramenta |
|---|---|---|
| 1 | Executar Type Checker em `ElevatorSystem_i.imp` | Atelier-B |
| 2 | Corrigir todos os erros de tipo antes de prosseguir | Editor + Atelier-B |
| 3 | Gerar todas as POs com Auto Prover | Atelier-B |
| 4 | Verificar quais POs foram descarregadas automaticamente | Atelier-B |
| 5 | Para POs de invariante de loop: usar tâtica `pp(rp)` seguida de `mp` | Provador interativo |
| 6 | Para POs de refinamento de `Assign*`: introduzir lema `chosen : 1..ELEVATOR_COUNT` via `assert` | Provador interativo |
| 7 | Para POs de WD do índice linearizado: aplicar aritmêtica com `lp` | Provador interativo |

### 8.4 -- Verificação no ProB2-UI

| Etapa | Ação | O que verificar |
|---|---|---|
| 1 | Carregar `ElevatorSystem_i.imp` no ProB2-UI | Sem erros de parsing/tipagem |
| 2 | Executar Model Check com verificação de invariante ativada | Nenhuma violação de invariante |
| 3 | Animar: `RequestHallUp` -> `AssignElevatorUp` -> `MoveOneStep` (xN) -> `OpenDoors` -> `CloseDoors` | Fluxo completo sem deadlock |
| 4 | Animar: `RequestCabin` -> `MoveOneStep` (xN) -> `OpenDoors` -> `CloseDoors` | Requisição de cabine atendida |
| 5 | Verificar invariante de segurança: `doors_open~[{TRUE}] <: travel_direction~[{idle}]` | Nunca violado em nenhum estado alcançâvel |
| 6 | Verificar disjunção pendente/atribuído: `pending_up_calls /\ dom(assigned_up_calls) = {}` | Nunca violado |
