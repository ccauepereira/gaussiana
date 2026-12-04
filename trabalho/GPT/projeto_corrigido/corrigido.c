#include "histograma.h"
#include "vetor.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int ler_decimal(const char *texto, uintmax_t maximo, uintmax_t *valor)
{
    if (*texto == '\0' || texto[strspn(texto, "0123456789")] != '\0')
        return 0;
    char *fim;
    errno = 0;
    uintmax_t numero = strtoumax(texto, &fim, 10);
    if (errno == ERANGE || *fim != '\0' || numero > maximo)
        return 0;
    *valor = numero;
    return 1;
}

static int mostrar_resultado(const int *vetor, size_t total, unsigned semente, size_t op)
{
    int (*const operacoes[])(const int *, size_t) = {maior_valor, menor_valor};
    const IntervaloHistograma faixa = {0, CLASSES_GAUSSIANAS - 1};
    if (printf("Semente: %u | RAND_MAX: %d\n", semente, RAND_MAX) < 0 ||
        histograma_exibir(stdout, "Saida corrigida", vetor, total,
                          CLASSES_GAUSSIANAS, &faixa) != HISTOGRAMA_OK)
        return 0;
    return printf("Valor: %d (%s)\n", operacoes[op](vetor, total),
                  op == 0 ? "maximo" : "minimo") >= 0 && fflush(stdout) == 0;
}

int main(int argc, char **argv)
{
    uintmax_t tamanho, op, semente;
    if (argc != 3 && argc != 4) {
        fprintf(stderr, "Uso: %s <tamanho positivo> <0:maximo|1:minimo> [semente]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (!ler_decimal(argv[1], SIZE_MAX / sizeof(int), &tamanho) || tamanho == 0) {
        fputs("Tamanho invalido ou fora da faixa.\n", stderr);
        return EXIT_FAILURE;
    }
    if (!ler_decimal(argv[2], 1, &op)) {
        fputs("Operacao invalida. Use 0 para maximo ou 1 para minimo.\n", stderr);
        return EXIT_FAILURE;
    }
    if (argc == 4) {
        if (!ler_decimal(argv[3], UINT_MAX, &semente)) {
            fputs("Semente invalida ou fora da faixa.\n", stderr);
            return EXIT_FAILURE;
        }
    } else {
        time_t agora = time(NULL);
        if (agora == (time_t)-1) {
            fputs("Falha ao obter a semente do relogio.\n", stderr);
            return EXIT_FAILURE;
        }
        semente = (unsigned)agora;
    }

    size_t total = (size_t)tamanho;
    int *vetor = malloc(total * sizeof *vetor);
    if (vetor == NULL) {
        fputs("Falha ao alocar o vetor.\n", stderr);
        return EXIT_FAILURE;
    }
    iniciar_randn((unsigned)semente);
    int ok = preencher_vetor(vetor, total, randn_corrigido)
             && mostrar_resultado(vetor, total, (unsigned)semente, (size_t)op);
    free(vetor);
    if (!ok) {
        fputs("Falha no preenchimento ou na apresentacao.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
