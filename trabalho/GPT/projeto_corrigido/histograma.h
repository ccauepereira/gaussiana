#ifndef HISTOGRAMA_H
#define HISTOGRAMA_H

#include <stddef.h>
#include <stdio.h>

enum { HISTOGRAMA_LIMITE_BARRA = 60 };

typedef struct {
    int minimo;
    int maximo;
} IntervaloHistograma;

typedef struct {
    IntervaloHistograma intervalo;
    size_t total;
    size_t classes;
    size_t frequencias[];
} Histograma;

typedef enum {
    HISTOGRAMA_OK,
    HISTOGRAMA_ARGUMENTO_INVALIDO,
    HISTOGRAMA_FORA_DO_INTERVALO,
    HISTOGRAMA_SEM_MEMORIA,
    HISTOGRAMA_ERRO_DE_ESCRITA
} EstadoHistograma;

/* Classifica um valor em uma faixa inclusiva; o índice começa em zero. */
EstadoHistograma histograma_classificar(IntervaloHistograma intervalo, size_t classes,
                                        int valor, size_t *indice);

/*
 * Intervalo inclusivo. NULL usa o mínimo e o máximo observados.
 * Um valor fora do intervalo explícito rejeita o conjunto inteiro.
 * O vetor precisa ter total elementos e permanecer legível durante a chamada.
 * Em sucesso, libere *resultado com free(). Em erro, *resultado fica NULL,
 * caso resultado seja fornecido. Passe uma variável sem resultado pendente.
 */
EstadoHistograma histograma_contar(const int *vetor, size_t total, size_t classes,
                                  const IntervaloHistograma *intervalo,
                                  Histograma **resultado);

/*
 * Recebe um resultado válido de histograma_contar, sem alterações.
 * A saída precisa estar aberta para escrita. O chamador controla o flush
 * e o fechamento, incluindo a verificação de erros nessas operações.
 */
EstadoHistograma histograma_imprimir(FILE *saida, const char *nome,
                                    const Histograma *histograma);

/* Conta e imprime em uma chamada, liberando as frequências ao final. */
EstadoHistograma histograma_exibir(FILE *saida, const char *nome, const int *vetor,
                                  size_t total, size_t classes,
                                  const IntervaloHistograma *intervalo);

#endif
