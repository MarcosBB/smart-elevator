# Plano de Implementacao - Smart Elevator (B-Method / Atelier-B)

Este documento e a **fonte unica de documentacao** do refinamento da maquina
abstrata `ElevatorSystem` ate a implementation B0 verificavel pelo Atelier-B
e animavel no ProB2-UI. Registra, para cada passo, o que foi feito ou o que
devera ser feito, as decisoes de projeto e os quadros de rastreabilidade.

---

## Visao geral dos passos

| # | Passo | Arquivo principal | Status |
|---|---|---|---|
| 1 | Implementar o Contexto | `ElevatorContext_i.imp` | Concluido |
| 2 | Definir a Arquitetura de Estado Concreto | `ElevatorSystem_i.imp` | Concluido |
| 3 | Escrever o Invariante de Ligacao (Linking Invariant) | `ElevatorSystem_i.imp` | Pendente |
| 4 | Implementar a INITIALISATION com Loops Estruturados | `ElevatorSystem_i.imp` | Pendente |
| 5 | Implementar Operacoes Simples (Acesso Direto O(1)) | `ElevatorSystem_i.imp` | Pendente |
| 6 | Implementar AssignElevatorUp e AssignElevatorDown | `ElevatorSystem_i.imp` | Pendente |
| 7 | Implementar MoveOneStep e OpenDoors | `ElevatorSystem_i.imp` | Pendente |
| 8 | Verificacao de Tipo, Geracao de POs e Prova | Atelier-B / ProB2-UI | Pendente |

---

## Passo 1 - Implementar o Contexto

**Arquivo:** `ElevatorContext_i.imp`  
**Status:** Concluido

### Descricao

`ElevatorContext` e uma maquina de parametros pura: declara apenas `SETS`,
`CONSTANTS` e `PROPERTIES`, sem variaveis nem operacoes. Sua implementation
serve exclusivamente para fixar os valores das constantes em `VALUES`,
tornando o modelo fechado (ground) para o ProB e para o Atelier-B gerarem
e verificarem as obrigacoes de prova sem configuracao manual de constantes.

```b
IMPLEMENTATION ElevatorContext_i
REFINES        ElevatorContext
VALUES
    MAX_FLOOR      = 9;
    ELEVATOR_COUNT = 4;
    BOOL_TO_NAT    = {FALSE |-> 0, TRUE |-> 1}
END
```

### Quadro de rastreabilidade - Passo 1

| Item | Constante | Valor fixado | Restricao em PROPERTIES | Justificativa |
|---|---|---|---|---|
| 1 | `MAX_FLOOR` | `9` | `MAX_FLOOR : INTEGER & MAX_FLOOR >= 1` | 10 andares (0-9): porte comercial medio, suficiente para exercitar todas as operacoes |
| 2 | `ELEVATOR_COUNT` | `4` | `ELEVATOR_COUNT : INTEGER & ELEVATOR_COUNT >= 1` | Multiplos elevadores permitem testar despacho competitivo e casos de desempate |
| 3 | `BOOL_TO_NAT` | `{FALSE|->0, TRUE|->1}` | `BOOL_TO_NAT : BOOL --> {0,1}` | Usada nas DEFINITIONS de ElevatorSystem para calcular detour_penalty sem IF-expressao; fixada em VALUES porque PROPERTIES ja verifica o tipo |

### Decisoes de projeto

- `VALUES` aceita expressoes enumeradas diretamente; `PROPERTIES` ja garante o tipo `BOOL --> {0,1}` e a igualdade, entao o Atelier-B descarrega a PO de `BOOL_TO_NAT` automaticamente.
- Para alterar a configuracao basta editar este arquivo; nenhum outro arquivo precisa ser tocado, pois `ElevatorSystem` acessa as constantes via `SEES`.

---

## Passo 2 - Definir a Arquitetura de Estado Concreto

**Arquivo:** `ElevatorSystem_i.imp` - clausula `CONCRETE_VARIABLES`  
**Status:** Concluido

### Descricao

Declaracao das 8 `CONCRETE_VARIABLES` que representam, em arrays totais B0,
cada uma das 8 variaveis abstratas de `ElevatorSystem`. O arquivo contem
apenas a declaracao das variaveis; `INVARIANT`, `INITIALISATION` e `OPERATIONS`
sao preenchidos nos passos seguintes com stubs minimos para manter a sintaxe
valida no Atelier-B.

B0 (o subconjunto implementavel da linguagem B aceito pelo Atelier-B) impoe que
toda variavel mutavel seja uma **funcao total** cujo codominio e um tipo escalar.
Isso obriga quatro padroes de codificacao distintos conforme a estrutura da
variavel abstrata correspondente.

### Quadro de rastreabilidade - Passo 2

| # | Variavel concreta | Tipo B0 | Variavel abstrata | Tipo abstrato | Padrao de codificacao |
|---|---|---|---|---|---|
| 1 | `current_floor_i` | `(1..ELEVATOR_COUNT) --> (0..MAX_FLOOR)` | `current_floor` | `ELEVATORS --> FLOORS` | Isomorfismo direto |
| 2 | `travel_direction_i` | `(1..ELEVATOR_COUNT) --> DIRECTION` | `travel_direction` | `ELEVATORS --> DIRECTION` | Isomorfismo direto |
| 3 | `doors_open_i` | `(1..ELEVATOR_COUNT) --> BOOL` | `doors_open` | `ELEVATORS --> BOOL` | Isomorfismo direto |
| 4 | `pending_up_i` | `(0..MAX_FLOOR) --> BOOL` | `pending_up_calls` | `FLOORS (subconjunto <:)` | Subconjunto -> flag BOOL |
| 5 | `pending_down_i` | `(0..MAX_FLOOR) --> BOOL` | `pending_down_calls` | `FLOORS (subconjunto <:)` | Subconjunto -> flag BOOL |
| 6 | `assigned_up_i` | `(0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)` | `assigned_up_calls` | `FLOORS +-> ELEVATORS` | Funcao parcial -> sentinela 0 |
| 7 | `assigned_down_i` | `(0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)` | `assigned_down_calls` | `FLOORS +-> ELEVATORS` | Funcao parcial -> sentinela 0 |
| 8 | `cabin_req_i` | `(1..(ELEVATOR_COUNT*(MAX_FLOOR+1))) --> BOOL` | `cabin_requests` | `ELEVATORS <-> FLOORS` | Relacao binaria -> linearizacao |

### Decisoes de projeto por padrao de codificacao

**Padrao A - Isomorfismo direto (variaveis 1, 2, 3):**
O tipo abstrato ja e uma funcao total sobre dominio finito. A relacao de ligacao
e igualdade direta (`x = x_i`), reduzindo as POs a reflexividade - descarregadas
automaticamente pelo Atelier-B.

**Padrao B - Subconjunto -> array de BOOL (variaveis 4, 5):**
B0 nao aceita variavel do tipo "subconjunto de FLOORS". Codificacao canonica:
`pending_up_i(f) = TRUE <=> f : pending_up_calls`.
Alternativa rejeitada: array de NAT com 0/1 - BOOL carrega o significado
semantico correto e evita conversoes nas POs.

**Padrao C - Funcao parcial -> sentinela 0 (variaveis 6, 7):**
`FLOORS +-> ELEVATORS` e funcao parcial; B0 requer total. O valor `0` serve
de sentinela de "sem atribuicao" porque `0 nao pertence a ELEVATORS = 1..ELEVATOR_COUNT`.
O codominio e ampliado para `0..ELEVATOR_COUNT`.
Alternativa rejeitada: dois arrays separados (flag + valor) - duplicaria variaveis
e POs sem ganho semantico.

**Padrao D - Relacao binaria -> array linearizado (variavel 8):**
`ELEVATORS <-> FLOORS` e uma relacao, nao funcao. B0 nao suporta array de conjuntos.
Formula de linearizacao: `idx(e, f) = (e - 1) * (MAX_FLOOR + 1) + f + 1`.
Prova de injetividade: a divisao euclidiana por `(MAX_FLOOR+1)` e unica, logo
`idx(e1,f1) = idx(e2,f2)` implica `e1 = e2` e `f1 = f2`.
Dominio resultante: `1..ELEVATOR_COUNT*(MAX_FLOOR+1)` - com MAX_FLOOR=9 e ELEVATOR_COUNT=4: 40 celulas.

---

## Passo 3 - Escrever o Invariante de Ligacao (Linking Invariant)

**Arquivo:** `ElevatorSystem_i.imp` - clausula `INVARIANT`  
**Status:** Pendente

### Descricao

Acrescentar ao `INVARIANT` da IMPLEMENTATION a **relacao de ligacao** entre
cada variavel abstrata e sua representacao concreta. Esse invariante e o
contrato formal que permite ao Atelier-B gerar as obrigacoes de prova (POs)
de refinamento para cada operacao.

### Estrutura esperada

```b
INVARIANT
    /* tipagem das concretas */
    current_floor_i    : (1..ELEVATOR_COUNT) --> (0..MAX_FLOOR)       &
    travel_direction_i : (1..ELEVATOR_COUNT) --> DIRECTION            &
    doors_open_i       : (1..ELEVATOR_COUNT) --> BOOL                 &
    pending_up_i       : (0..MAX_FLOOR) --> BOOL                      &
    pending_down_i     : (0..MAX_FLOOR) --> BOOL                      &
    assigned_up_i      : (0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)       &
    assigned_down_i    : (0..MAX_FLOOR) --> (0..ELEVATOR_COUNT)       &
    cabin_req_i        : (1..(ELEVATOR_COUNT*(MAX_FLOOR+1))) --> BOOL &
    /* relacoes de ligacao */
    current_floor      = current_floor_i                              &
    travel_direction   = travel_direction_i                           &
    doors_open         = doors_open_i                                 &
    pending_up_calls   = {ff|ff:0..MAX_FLOOR & pending_up_i(ff)=TRUE} &
    pending_down_calls = {ff|ff:0..MAX_FLOOR & pending_down_i(ff)=TRUE} &
    assigned_up_calls  = {ff,ee|ff:0..MAX_FLOOR & ee:1..ELEVATOR_COUNT
                           & assigned_up_i(ff)/=0 & ee=assigned_up_i(ff)} &
    assigned_down_calls= {ff,ee|ff:0..MAX_FLOOR & ee:1..ELEVATOR_COUNT
                           & assigned_down_i(ff)/=0 & ee=assigned_down_i(ff)} &
    cabin_requests     = {ee,ff|ee:1..ELEVATOR_COUNT & ff:0..MAX_FLOOR
                           & cabin_req_i((ee-1)*(MAX_FLOOR+1)+ff+1)=TRUE}
```

### Quadro de rastreabilidade - Passo 3

| # | Variavel abstrata | Relacao de ligacao | Finitude garantida por | Invariante auxiliar necessario |
|---|---|---|---|---|
| 1 | `current_floor` | `current_floor = current_floor_i` | igualdade direta | -- |
| 2 | `travel_direction` | `travel_direction = travel_direction_i` | igualdade direta | -- |
| 3 | `doors_open` | `doors_open = doors_open_i` | igualdade direta | -- |
| 4 | `pending_up_calls` | `{ff|ff:0..MAX_FLOOR & pending_up_i(ff)=TRUE}` | `0..MAX_FLOOR` finito por PROPERTIES | -- |
| 5 | `pending_down_calls` | `{ff|ff:0..MAX_FLOOR & pending_down_i(ff)=TRUE}` | `0..MAX_FLOOR` finito por PROPERTIES | -- |
| 6 | `assigned_up_calls` | `{ff,ee|...& assigned_up_i(ff)/=0 & ee=assigned_up_i(ff)}` | `0..MAX_FLOOR` finito por PROPERTIES | `!ff.(ff:0..MAX_FLOOR => assigned_up_i(ff)=0 or assigned_up_i(ff):1..ELEVATOR_COUNT)` |
| 7 | `assigned_down_calls` | `{ff,ee|...& assigned_down_i(ff)/=0 & ee=assigned_down_i(ff)}` | `0..MAX_FLOOR` finito por PROPERTIES | `!ff.(ff:0..MAX_FLOOR => assigned_down_i(ff)=0 or assigned_down_i(ff):1..ELEVATOR_COUNT)` |
| 8 | `cabin_requests` | `{ee,ff|...& cabin_req_i((ee-1)*(MAX_FLOOR+1)+ff+1)=TRUE}` | ambos os intervalos finitos | WD: `1<=(ee-1)*(MAX_FLOOR+1)+ff+1<=ELEVATOR_COUNT*(MAX_FLOOR+1)` |

### Pontos de atencao

- O invariante auxiliar das variaveis 6 e 7 e necessario para o provador mostrar que `assigned_*_calls` e funcao parcial `FLOORS +-> ELEVATORS`.
- O invariante abstrato `pending_up_calls /\ dom(assigned_up_calls) = {}` se traduz na condicao concreta: nao pode ser que `pending_up_i(ff) = TRUE` e `assigned_up_i(ff) /= 0` ao mesmo tempo para nenhum andar `ff`.

---

## Passo 4 - Implementar a INITIALISATION com Loops Estruturados

**Arquivo:** `ElevatorSystem_i.imp` - clausula `INITIALISATION`  
**Status:** Pendente

### Descricao

A notacao `(1..N) * {v}` e aceita na maquina abstrata mas **nao** em B0.
Cada array deve ser inicializado por um loop `WHILE` com invariante e variante
explicitos, exigidos pelo Atelier-B para gerar POs de terminacao e preservacao.
Substituicao paralela (`||`) e aceita dentro do `WHILE` quando as variaveis
modificadas sao distintas.

### Quadro de rastreabilidade - Passo 4

| # | Loop | Variaveis inicializadas | Dominio percorrido | Valor inicial | Invariante do loop | Variante do loop |
|---|---|---|---|---|---|---|
| L1 | Loop de elevadores | `current_floor_i`, `travel_direction_i`, `doors_open_i` | `1..ELEVATOR_COUNT` | `0`, `idle`, `FALSE` | `ii : 1..(ELEVATOR_COUNT+1)` | `ELEVATOR_COUNT + 1 - ii` |
| L2 | Loop de andares | `pending_up_i`, `pending_down_i`, `assigned_up_i`, `assigned_down_i` | `0..MAX_FLOOR` | `FALSE`, `FALSE`, `0`, `0` | `ii : 0..(MAX_FLOOR+1)` | `MAX_FLOOR + 1 - ii` |
| L3 | Loop de cabines | `cabin_req_i` | `1..ELEVATOR_COUNT*(MAX_FLOOR+1)` | `FALSE` | `ii : 1..(ELEVATOR_COUNT*(MAX_FLOOR+1)+1)` | `ELEVATOR_COUNT*(MAX_FLOOR+1) + 1 - ii` |

### POs geradas por loop

| Loop | PO gerada | Descricao |
|---|---|---|
| L1, L2, L3 | INV-INIT | Invariante da IMPLEMENTATION estabelecido apos os 3 loops |
| L1, L2, L3 | LOOP-INV-EST | Invariante do loop estabelecido antes da primeira iteracao |
| L1, L2, L3 | LOOP-INV-PRES | Invariante do loop preservado a cada iteracao |
| L1, L2, L3 | LOOP-VAR-POS | Variante e positivo enquanto a guarda e verdadeira |
| L1, L2, L3 | LOOP-VAR-DEC | Variante decresce estritamente a cada iteracao |

---

## Passo 5 - Implementar Operacoes Simples (Acesso Direto O(1))

**Arquivo:** `ElevatorSystem_i.imp` - `OPERATIONS` (grupo A)  
**Status:** Pendente

### Descricao

Operacoes que nao requerem iteracao: acesso e escrita direta em celulas dos
arrays concretos. O Atelier-B rejeita `IF x : a..b THEN` como guarda em B0;
todos os testes de pertinencia a intervalo devem ser reescritos como
desigualdades aritmeticas: `IF x >= a & x <= b THEN`.

### Quadro de rastreabilidade - Passo 5

| # | Operacao abstrata | Substituicao concreta B0 | Arrays acessados | Complexidade | PO principal |
|---|---|---|---|---|---|
| 1 | `RequestHallUp(f)` | `pending_up_i(f) := TRUE` | `pending_up_i` | O(1) | INV: preserva ligacao |
| 2 | `RequestHallDown(f)` | `pending_down_i(f) := TRUE` | `pending_down_i` | O(1) | INV: analoga |
| 3 | `RequestCabin(e,f)` | `cabin_req_i((e-1)*(MAX_FLOOR+1)+f+1) := TRUE` | `cabin_req_i` | O(1) | WD: indice em dominio valido |
| 4 | `CloseDoors(e)` | `doors_open_i(e) := FALSE` | `doors_open_i` | O(1) | INV: preserva seguranca |
| 5 | `GetElevatorPosition(e)` | `position := current_floor_i(e)` | `current_floor_i` | O(1) | REF: leitura pura |
| 6 | `GetElevatorDirection(e)` | `direction := travel_direction_i(e)` | `travel_direction_i` | O(1) | REF: leitura pura |
| 7 | `GetElevatorDoorsStatus(e)` | `doors_status := doors_open_i(e)` | `doors_open_i` | O(1) | REF: leitura pura |
| 8 | `GetElevatorState(e)` | leitura de `current_floor_i(e)`, `travel_direction_i(e)`, `doors_open_i(e)` em paralelo | tres arrays | O(1) | REF: leitura pura |
| 9 | `RequestHallUp_OK(f)` | `IF f>=0 & f<=MAX_FLOOR THEN bool(pending_up_i(f)=FALSE & assigned_up_i(f)=0) ELSE FALSE` | `pending_up_i`, `assigned_up_i` | O(1) | REF: guarda concreta implica guarda abstrata |
| 10 | `RequestHallDown_OK(f)` | analoga com `pending_down_i`, `assigned_down_i` e `f>0` | dois arrays | O(1) | REF: analoga |
| 11 | `RequestCabin_OK(e,f)` | `IF e>=1 & e<=EC & f>=0 & f<=MF THEN bool(f/=current_floor_i(e) & cabin_req_i(idx)=FALSE) ELSE FALSE` | `current_floor_i`, `cabin_req_i` | O(1) | WD + REF |
| 12 | `MoveOneStep_OK(e)` | `IF e>=1 & e<=EC THEN bool(doors_open_i(e)=FALSE) ELSE FALSE` | `doors_open_i` | O(1) | REF |
| 13 | `OpenDoors_OK(e)` | `IF e>=1 & e<=EC THEN bool(doors_open_i(e)=FALSE & (cabin_req_i(idx)=TRUE or assigned_up_i(cf)=e or assigned_down_i(cf)=e)) ELSE FALSE` | tres arrays | O(1) | WD + REF |
| 14 | `CloseDoors_OK(e)` | `IF e>=1 & e<=EC THEN bool(doors_open_i(e)=TRUE) ELSE FALSE` | `doors_open_i` | O(1) | REF |

> **Legenda:** EC = `ELEVATOR_COUNT`, MF = `MAX_FLOOR`, cf = `current_floor_i(e)`, idx = `(e-1)*(MAX_FLOOR+1)+current_floor_i(e)+1`

---

## Passo 6 - Implementar AssignElevatorUp e AssignElevatorDown

**Arquivo:** `ElevatorSystem_i.imp` - `OPERATIONS` (grupo B)  
**Status:** Pendente

### Descricao

Busca linear deterministica do elevador de menor custo. A versao abstrata usa
`ANY chosen_elevator WHERE ... THEN ...` com quantificador universal -- B0 nao
aceita `ANY`; requer loop `WHILE` de varredura com minimo acumulado.
Em caso de empate no custo, o elevador de menor indice e escolhido.

### Quadro de rastreabilidade - Passo 6

| # | Elemento | Abstrato (ElevatorSystem.mch) | Concreto B0 (ElevatorSystem_i.imp) | Justificativa |
|---|---|---|---|---|
| 1 | Escolha do elevador | `ANY chosen WHERE !other.(cost(chosen)<=cost(other))` | Loop WHILE `ii=1` a `ELEVATOR_COUNT` com minimo acumulado em `chosen` | B0 nao aceita `ANY`; varredura linear satisfaz o quantificador universal da PO |
| 2 | Distancia | `distance(e,f) = max({e-f, f-e})` | `IF current_floor_i(ii)<=call_floor THEN dist:=call_floor-current_floor_i(ii) ELSE dist:=current_floor_i(ii)-call_floor END` | `max` de conjunto nao e B0; valor absoluto via IF-ELSE e a forma canonica |
| 3 | Penalidade de desvio | `detour_penalty = MAX_FLOOR * BOOL_TO_NAT(bool(...))` | `IF travel_direction_i(ii)=idle THEN penalty:=0 ELSIF ... THEN penalty:=0 ELSE penalty:=MAX_FLOOR END` | `bool()` e `BOOL_TO_NAT` nao sao B0; IF-ELSIF e equivalente sem conjuntos |
| 4 | Atualizacao do estado | `pending_up_calls := ... - {f}` e `assigned_up_calls := ... \/ {f|->chosen}` | `pending_up_i(call_floor):=FALSE \|\| assigned_up_i(call_floor):=chosen` | Relacao de ligacao do Passo 3 garante equivalencia |
| 5 | Invariante do loop | -- | `ii : 2..(ELEVATOR_COUNT+1) & chosen : 1..ELEVATOR_COUNT` | Prova que `chosen : 1..ELEVATOR_COUNT` para satisfazer PO de refinamento |
| 6 | Variante do loop | -- | `ELEVATOR_COUNT + 1 - ii` | Decresce a cada iteracao; termina quando `ii=ELEVATOR_COUNT+1` |

---

## Passo 7 - Implementar MoveOneStep e OpenDoors

**Arquivo:** `ElevatorSystem_i.imp` - `OPERATIONS` (grupo C)  
**Status:** Pendente

### Descricao

**MoveOneStep:** a versao abstrata usa `LET targets BE ... IN ANY nearest WHERE ...`
com conjuntos. Em B0 a busca pelo alvo mais proximo e uma varredura linear sobre
os tres arrays, mantendo o indice do alvo com menor distancia encontrado ate o momento.

**OpenDoors:** acesso direto O(1). Limpa apenas o par `(e, current_floor_i(e))`
em `cabin_req_i` -- nao outros andares atribuidos ao mesmo elevador.

### Quadro de rastreabilidade - Passo 7

| # | Operacao | Elemento abstrato | Elemento concreto B0 | Justificativa |
|---|---|---|---|---|
| 1 | `MoveOneStep` | `LET targets = cabin_requests[{e}] \/ assigned_up_calls~[{e}] \/ assigned_down_calls~[{e}]` | Varredura `ii=0..MAX_FLOOR`: testa `cabin_req_i`, `assigned_up_i(ii)=e`, `assigned_down_i(ii)=e` | Reconstrucao implicita do conjunto `targets` durante a varredura |
| 2 | `MoveOneStep` | `ANY nearest WHERE squared_distance(current_floor, nearest) <= ...` | Minimo acumulado: `IF dist < min_dist THEN nearest:=ii END` | Distancia absoluta preserva a ordem de minimo |
| 3 | `MoveOneStep` | `IF nearest > current_floor THEN +1, up ELSIF nearest < current_floor THEN -1, down` | Identico sobre `current_floor_i(e)` e `travel_direction_i(e)` | Bounds: `+1 <= MAX_FLOOR` e `-1 >= 0` garantidos pelas condicoes do IF |
| 4 | `MoveOneStep` | Preservacao de `current_floor_i(e) : 0..MAX_FLOOR` | `+1` so se `nearest > current_floor_i(e)` e `nearest <= MAX_FLOOR` | Descarregavel automaticamente |
| 5 | `OpenDoors` | `cabin_requests := cabin_requests - {e|->current_floor}` | `cabin_req_i((e-1)*(MAX_FLOOR+1)+current_floor_i(e)+1) := FALSE` | Escrita direta na celula do par `(e, current_floor_i(e))` |
| 6 | `OpenDoors` | `assigned_up_calls := {current_floor} <<| assigned_up_calls` | `assigned_up_i(current_floor_i(e)) := 0` | Zera sentinela apenas do andar atual |
| 7 | `OpenDoors` | `assigned_down_calls := {current_floor} <<| assigned_down_calls` | `assigned_down_i(current_floor_i(e)) := 0` | Analoga a linha anterior |
| 8 | `OpenDoors` | `doors_open(e) := TRUE \|\| travel_direction(e) := idle` | `doors_open_i(e) := TRUE \|\| travel_direction_i(e) := idle` | Isomorfismo direto; atribuicao paralela em B0 |

---

## Passo 8 - Verificacao de Tipo, Geracao de POs e Prova

**Ferramenta:** Atelier-B (Type Checker + Proof Obligations) e ProB2-UI  
**Status:** Pendente

### 8.1 - Erros de tipo esperados e correcoes

| # | Erro provavel | Causa | Correcao |
|---|---|---|---|
| 1 | `IF x : a..b THEN` | Pertinencia a intervalo nao aceita como guarda B0 | Reescrever como `x >= a & x <= b` |
| 2 | `bool(...)` em contexto de expressao | Nem todos os contextos B0 aceitam `bool(...)` | Substituir por `IF ... THEN r := TRUE ELSE r := FALSE END` |
| 3 | `(1..N) * {v}` na inicializacao | Produto cartesiano nao e B0 | Substituido por loop `WHILE` no Passo 4 |
| 4 | `max({a, b})` em expressao | `max` de conjunto nao e B0 | Substituido por IF-ELSE de valor absoluto no Passo 6 |
| 5 | `ANY ... WHERE ...` | Nao e B0 | Substituido por loop WHILE nos Passos 6 e 7 |

### 8.2 - Categorias de POs esperadas

| Categoria | Operacoes envolvidas | Descarga esperada |
|---|---|---|
| WD - indice de `cabin_req_i` | `RequestCabin`, `OpenDoors`, `MoveOneStep`, `OpenDoors_OK`, `RequestCabin_OK` | Automatica (tipos garantem bounds) |
| INV - preservacao do invariante de ligacao | Todas as operacoes de escrita | Automatica para O(1); interativa para loops |
| REF - refinamento da substituicao abstrata | Todas as operacoes | Automatica para isomorfismos; interativa para `Assign*` e `MoveOneStep` |
| LOOP-INV - invariante de loop | `INITIALISATION`, `AssignElevatorUp`, `AssignElevatorDown`, `MoveOneStep` | Interativa |
| LOOP-VAR - variante de loop | Idem | Automatica apos invariante provado |
| INV-INIT - estabelecimento do invariante | `INITIALISATION` | Interativa (depende do Passo 4) |

### 8.3 - Estrategia de prova

| Etapa | Acao | Ferramenta |
|---|---|---|
| 1 | Executar Type Checker em `ElevatorSystem_i.imp` | Atelier-B |
| 2 | Corrigir todos os erros de tipo antes de prosseguir | Editor + Atelier-B |
| 3 | Gerar todas as POs com Auto Prover | Atelier-B |
| 4 | Verificar quais POs foram descarregadas automaticamente | Atelier-B |
| 5 | Para POs de invariante de loop: usar tatica `pp(rp)` seguida de `mp` | Provador interativo |
| 6 | Para POs de refinamento de `Assign*`: introduzir lema `chosen : 1..ELEVATOR_COUNT` via `assert` | Provador interativo |
| 7 | Para POs de WD do indice linearizado: aplicar aritmetica com `lp` | Provador interativo |

### 8.4 - Verificacao no ProB2-UI

| Etapa | Acao | O que verificar |
|---|---|---|
| 1 | Carregar `ElevatorSystem_i.imp` no ProB2-UI | Sem erros de parsing/tipagem |
| 2 | Executar Model Check com verificacao de invariante ativada | Nenhuma violacao de invariante |
| 3 | Animar: `RequestHallUp` -> `AssignElevatorUp` -> `MoveOneStep` (xN) -> `OpenDoors` -> `CloseDoors` | Fluxo completo sem deadlock |
| 4 | Animar: `RequestCabin` -> `MoveOneStep` (xN) -> `OpenDoors` -> `CloseDoors` | Requisicao de cabine atendida |
| 5 | Verificar invariante de seguranca: `doors_open~[{TRUE}] <: travel_direction~[{idle}]` | Nunca violado em nenhum estado alcancavel |
| 6 | Verificar disjuncao pendente/atribuido: `pending_up_calls /\ dom(assigned_up_calls) = {}` | Nunca violado |
