#ifndef VETOR_H
#define VETOR_H

#include <stddef.h>

enum { CLASSES_GAUSSIANAS = 10 };
typedef int (*GeradorInteiro)(void);

/* Reinicia a sequência de rand() e a reserva de Box–Muller. */
void iniciar_randn(unsigned semente);
int randn_corrigido(void);

/* O gerador deve retornar inteiros de 0 a RAND_MAX. Retorna 1 se preencher tudo. */
int preencher_vetor(int *vetor, size_t total, GeradorInteiro gerar);

/* Estas funções recebem um vetor válido com pelo menos um elemento. */
int maior_valor(const int *vetor, size_t total);
int menor_valor(const int *vetor, size_t total);

#endif
