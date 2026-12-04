SHELL := /bin/bash
CC = gcc
AVISOS = -Wall -Wextra -Wpedantic -Wconversion -Werror
CFLAGS ?= -O2
LDLIBS += -lm
BUILD ?= build

GPT := trabalho/GPT
DANIEL := trabalho/daniel
PROJETO := $(GPT)/projeto_corrigido
EXPERIMENTOS := $(GPT)/experimentos
NUCLEO := $(BUILD)/vetor.o $(BUILD)/histograma.o
BINARIOS := original corrigido experimentos experimento_geradores teste_histograma teste_vetor quadros_animacao
OBJETOS := histograma.o vetor.o f5_funcoes.o

N ?= 100000
OP ?= 0
SEMENTE ?= 12345
CSV ?= $(BUILD)/frequencias_fase5.csv

.PHONY: all teste original corrigido histogramas experimentos dados-animacao fase3 fase4 limpar
all: $(addprefix $(BUILD)/,$(BINARIOS))

$(BUILD):
	mkdir -p "$@"

# O legado usa GNU11 para M_PI. A implementação corrigida usa C11 estrito.
$(BUILD)/original: $(DANIEL)/f5.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 $< $(LDFLAGS) $(LDLIBS) -o "$@"

$(BUILD)/f5_funcoes.o: $(DANIEL)/f5.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Dmain=main_f5 -c $< -o "$@"

$(BUILD)/histograma.o: $(PROJETO)/histograma.c $(PROJETO)/histograma.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(AVISOS) -c $< -o "$@"

$(BUILD)/vetor.o: $(PROJETO)/vetor.c $(PROJETO)/vetor.h $(PROJETO)/histograma.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(AVISOS) -c $< -o "$@"

$(BUILD)/corrigido: $(PROJETO)/corrigido.c $(NUCLEO)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(AVISOS) $^ $(LDFLAGS) $(LDLIBS) -o "$@"

$(BUILD)/experimentos: $(EXPERIMENTOS)/comparacao.c $(NUCLEO) $(BUILD)/f5_funcoes.o
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(AVISOS) -I$(PROJETO) $^ $(LDFLAGS) $(LDLIBS) -o "$@"

$(BUILD)/experimento_geradores: $(EXPERIMENTOS)/geradores.c $(BUILD)/histograma.o
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(AVISOS) -I$(PROJETO) $^ $(LDFLAGS) $(LDLIBS) -o "$@"

$(BUILD)/quadros_animacao: $(EXPERIMENTOS)/quadros_animacao.c $(BUILD)/histograma.o $(BUILD)/f5_funcoes.o $(PROJETO)/vetor.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(AVISOS) -I$(PROJETO) $(filter %.c %.o,$^) $(LDFLAGS) $(LDLIBS) -o "$@"

$(BUILD)/teste_histograma: $(GPT)/testes/teste_histograma.c $(BUILD)/histograma.o
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(AVISOS) -I$(PROJETO) $^ $(LDFLAGS) $(LDLIBS) -o "$@"

$(BUILD)/teste_vetor: $(GPT)/testes/teste_vetor.c $(NUCLEO)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(AVISOS) -I$(PROJETO) $^ $(LDFLAGS) $(LDLIBS) -o "$@"

teste: $(BUILD)/teste_histograma $(BUILD)/teste_vetor $(BUILD)/corrigido
	"$(BUILD)/teste_histograma"
	"$(BUILD)/teste_vetor"
	python3 -E $(GPT)/testes/teste_cli.py "$(BUILD)/corrigido"

original: $(BUILD)/original
	"$(BUILD)/original" 12 0

corrigido: $(BUILD)/corrigido
	"$(BUILD)/corrigido" "$(N)" "$(OP)" $(if $(SEMENTE),"$(SEMENTE)")

histogramas: $(BUILD)/experimento_geradores $(BUILD)/experimentos $(BUILD)/corrigido
	@set -e -o pipefail; for gerador in rand soma12; do \
	    LC_ALL=C "$(BUILD)/experimento_geradores" "$$gerador" 12345 /dev/null /dev/null | \
	    awk '/^n=10000 / { for (i = 0; i < 13 && getline > 0; i++) print }'; \
	done
	@LC_ALL=C "$(BUILD)/experimentos" --histograma-original
	@LC_ALL=C "$(BUILD)/corrigido" 100000 0 12345

experimentos: $(BUILD)/experimentos
	LC_ALL=C "$(BUILD)/experimentos" "$(CSV)"

dados-animacao: $(BUILD)/quadros_animacao
	LC_ALL=C "$(BUILD)/quadros_animacao" "$(BUILD)/dados_animacao.csv" "$(BUILD)/exemplos_transformacao.csv"
	python3 -E $(GPT)/testes/validar_dados_animacao.py "$(BUILD)"
	cp -- "$(BUILD)/dados_animacao.csv" "$(BUILD)/exemplos_transformacao.csv" "$(GPT)/resultados/"

fase3:
	bash $(EXPERIMENTOS)/executar_fase3.sh "$(abspath $(BUILD)/fase3)"

fase4:
	bash $(EXPERIMENTOS)/executar_fase4.sh "$(abspath $(BUILD)/fase4)"

# Lista fechada de produtos do compilador. Os resultados são preservados.
limpar:
	@for arquivo in $(BINARIOS) $(OBJETOS); do \
	    if [[ -f "$(BUILD)/$$arquivo" ]]; then rm -- "$(BUILD)/$$arquivo"; fi; \
	done
