#include "histograma.h"
#include "vetor.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Funções do original, com apenas main renomeado na compilação. */
int randn(void);
void preencherVetor(int *p, int pos_inicial, int t, int i, int q, int (*fg)(void));

enum { TOTAL = 1000000, K = CLASSES_GAUSSIANAS };
static const IntervaloHistograma dominio = {0, RAND_MAX};
static const IntervaloHistograma digitos = {0, K - 1};

static int *brutos;
static size_t posicao;
static int mesma_sequencia;

static int capturar_corrigido(void)
{
    int valor = randn_corrigido();
    brutos[posicao++] = valor;
    return valor;
}

static int conferir_original(void)
{
    int valor = randn();
    if (valor != brutos[posicao++])
        mesma_sequencia = 0;
    return valor;
}

/* Limites exclusivos por contagem acumulada, como oráculo independente. */
static void calcular_fronteiras(uintmax_t fronteiras[K + 1])
{
    uintmax_t amplitude = (uintmax_t)RAND_MAX + 1;
    uintmax_t extras = amplitude % K;
    for (uintmax_t j = 0; j <= K; ++j)
        fronteiras[j] = j * (amplitude / K) + (j < extras ? j : extras);
}

static int conferir_pares(const int *originais, const int *corrigidos)
{
    uintmax_t fronteiras[K + 1];
    calcular_fronteiras(fronteiras);
    for (size_t j = 0; j < TOTAL; ++j) {
        int classe = corrigidos[j];
        if (classe < 0 || classe >= K || originais[j] != brutos[j] % K ||
            (uintmax_t)brutos[j] < fronteiras[classe] ||
            (uintmax_t)brutos[j] >= fronteiras[classe + 1]) {
            fprintf(stderr, "Par divergente na posicao %zu | Y=%d | original=%d | corrigido=%d\n",
                    j, brutos[j], originais[j], classe);
            return 0;
        }
    }
    return 1;
}

static long double cdf(uintmax_t fronteira)
{
    if (fronteira == 0)
        return 0.0L;
    if (fronteira > (uintmax_t)RAND_MAX)
        return 1.0L;
    long double z = 6.0L * (long double)fronteira / RAND_MAX - 3.0L;
    return erfcl(-z / sqrtl(2.0L)) / 2.0L;
}

static int comparar(FILE *csv, unsigned semente, size_t n,
                    const int *originais, const int *corrigidos)
{
    Histograma *bruto = NULL, *original = NULL, *corrigido = NULL;
    int ok = histograma_contar(brutos, n, K, &dominio, &bruto) == HISTOGRAMA_OK
             && histograma_contar(originais, n, K, &digitos, &original) == HISTOGRAMA_OK
             && histograma_contar(corrigidos, n, K, &digitos, &corrigido) == HISTOGRAMA_OK;
    uintmax_t fronteiras[K + 1];
    calcular_fronteiras(fronteiras);
    long double tv_original = 0.0L, tv_corrigido = 0.0L, tv_uniforme = 0.0L;
    size_t total_original = 0, total_corrigido = 0;
    for (size_t j = 0; ok && j < K; ++j) {
        size_t a = original->frequencias[j], b = corrigido->frequencias[j];
        total_original += a;
        total_corrigido += b;
        long double p = cdf(fronteiras[j + 1]) - cdf(fronteiras[j]);
        long double pa = (long double)a / n, pb = (long double)b / n;
        tv_original += fabsl(pa - p) / 2.0L;
        tv_corrigido += fabsl(pb - p) / 2.0L;
        tv_uniforme += fabsl(pa - 1.0L / K) / 2.0L;
        ok = b == bruto->frequencias[j] &&
             fprintf(csv, "%u,%zu,%zu,%ju,%ju,%zu,%zu,%.18Lg,%.18Lg,%.18Lg,%d\n",
                     semente, n, j, fronteiras[j], fronteiras[j + 1] - 1,
                     a, b, pa, pb, p, RAND_MAX) >= 0;
    }
    ok = ok && total_original == n && total_corrigido == n;
    if (ok) {
        printf("n=%zu | contagens iguais ao histograma bruto | TV original/normal=%.6Lf%%"
               " | TV corrigido/normal=%.6Lf%% | TV original/uniforme=%.6Lf%%\n",
               n, 100.0L * tv_original, 100.0L * tv_corrigido, 100.0L * tv_uniforme);
    }
    free(bruto);
    free(original);
    free(corrigido);
    return ok;
}

static int experimentar(FILE *csv, unsigned semente)
{
    const size_t marcos[] = {10000, 100000, TOTAL};
    int *originais = malloc((size_t)TOTAL * sizeof *originais);
    int *corrigidos = malloc((size_t)TOTAL * sizeof *corrigidos);
    brutos = malloc((size_t)TOTAL * sizeof *brutos);
    int ok = originais != NULL && corrigidos != NULL && brutos != NULL;
    if (ok) {
        posicao = 0;
        iniciar_randn(semente);
        ok = preencher_vetor(corrigidos, TOTAL, capturar_corrigido) && posicao == TOTAL;
    }
    if (ok) {
        posicao = 0;
        mesma_sequencia = 1;
        srand(semente);
        /* TOTAL é par, então o randn original termina sem amostra de reserva. */
        preencherVetor(originais, 0, TOTAL, 0, K, conferir_original);
        ok = mesma_sequencia && posicao == TOTAL && conferir_pares(originais, corrigidos);
    }
    if (ok) {
        printf("Semente %u | %d retornos e classificacoes iguais elemento a elemento\n",
               semente, TOTAL);
        for (size_t j = 0; ok && j < sizeof marcos / sizeof marcos[0]; ++j)
            ok = comparar(csv, semente, marcos[j], originais, corrigidos);
    }
    free(originais);
    free(corrigidos);
    free(brutos);
    return ok;
}

static int mostrar_original(void)
{
    const int n = 100000;
    int *vetor = malloc((size_t)n * sizeof *vetor);
    if (vetor == NULL)
        return 0;
    srand(12345);
    preencherVetor(vetor, 0, n, 0, K, randn);
    int ok = histograma_exibir(stdout, "3. Saida original | semente 12345", vetor,
                              (size_t)n, K, &digitos) == HISTOGRAMA_OK;
    free(vetor);
    return ok && fflush(stdout) == 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--histograma-original") == 0)
        return mostrar_original() ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <arquivo.csv|--histograma-original>\n", argv[0]);
        return EXIT_FAILURE;
    }
    const unsigned sementes[] = {12345, 2026, 314159};
    FILE *csv = fopen(argv[1], "w");
    if (csv == NULL) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    int ok = fprintf(csv, "semente,n,classe,limite_inferior,limite_superior,original,corrigido,"
                          "proporcao_original,proporcao_corrigida,probabilidade_modelo,rand_max\n") >= 0;
    for (size_t j = 0; ok && j < sizeof sementes / sizeof sementes[0]; ++j)
        ok = experimentar(csv, sementes[j]);
    if (fclose(csv) != 0 || !ok || fflush(stdout) != 0) {
        fputs("Falha na regressao pareada ou na gravacao.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
