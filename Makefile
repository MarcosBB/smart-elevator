# Smart Elevator
#
#   make gerar   -> Atelier B: type check, B0 Check e tradução para C (codigo/gerado/)
#   make provar  -> Atelier B: gera e prova as obrigações de prova (docs/provas.txt)
#   make         -> compila a interface com o código gerado (build/smart_elevator)
#   make rodar   -> compila e abre a interface
#   make testar  -> compara o C gerado com a especificação abstrata (testes/)

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2
GERADO  := codigo/gerado
FONTES  := codigo/interface/main.c $(wildcard $(GERADO)/*.c)
BINARIO := build/smart_elevator

.PHONY: all gerar provar rodar testar limpar

BIBLIOTECA := build/libelevator.so

all: $(BINARIO)

$(BINARIO): $(FONTES) $(wildcard $(GERADO)/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) -I$(GERADO) $(FONTES) -lncurses -o $@

gerar:
	scripts/atelierb.sh gerar

provar:
	scripts/atelierb.sh provar

rodar: $(BINARIO)
	./$(BINARIO)

$(BIBLIOTECA): $(wildcard $(GERADO)/*.c) $(wildcard $(GERADO)/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) -shared -fPIC -I$(GERADO) $(wildcard $(GERADO)/*.c) -o $@

testar: $(BIBLIOTECA)
	python3 -I testes/teste_refinamento.py $(BIBLIOTECA) 20000 1
	python3 -I testes/teste_refinamento.py $(BIBLIOTECA) 20000 2
	python3 -I testes/teste_refinamento.py $(BIBLIOTECA) 20000 3

limpar:
	rm -rf build
