#include "histograma.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int soma12(void)
{
    double s = 0.0;
    for (int k = 0; k < 12; ++k)
        s += rand() / (RAND_MAX + 1.0);
    return (int)(s / 12.0 * RAND_MAX);
}

static int randn(void)
{
    /* Mesmo valor double de M_PI na glibc, em uma constante válida em C11. */
    const double pi = 3.14159265358979323846;
    static int tem_reserva = 0;
    static double reserva;
    double z;

    if (tem_reserva) {
        tem_reserva = 0;
        z = reserva;
    } else {
        double u1, u2, r, ang;
        do {
            u1 = rand() / (RAND_MAX + 1.0);
        } while (u1 <= 0.0);
        u2 = rand() / (RAND_MAX + 1.0);

        r = sqrt(-2.0 * log(u1));
        ang = 2.0 * pi * u2;
        z = r * cos(ang);
        reserva = r * sin(ang);
        tem_reserva = 1;
    }

    double v = RAND_MAX / 2.0 + z * (RAND_MAX / 6.0);
    if (v < 0) v = 0;
    if (v > RAND_MAX) v = RAND_MAX;
    return (int) v;
}

/* As CDFs recebem o limite superior exclusivo da classe. */
static long double uniforme_cdf(uintmax_t limite)
{
    return (long double)limite / ((long double)RAND_MAX + 1.0L);
}

static long double soma12_cdf(uintmax_t limite)
{
    if (limite >= (uintmax_t)RAND_MAX)
        return 1.0L;
    long double x = 12.0L * (long double)limite / RAND_MAX;
    int refletir = x > 6.0L;
    if (refletir)
        x = 12.0L - x;

    /* Inclusão-exclusão para a soma de 12 uniformes contínuas (Irwin–Hall). */
    const int coeficientes[] = {1, -12, 66, -220, 495, -792, 924};
    long double soma = 0.0L;
    for (size_t j = 0; j < sizeof coeficientes / sizeof coeficientes[0]; ++j) {
        long double termo = x - (long double)j;
        if (termo > 0)
            soma += coeficientes[j] * powl(termo, 12.0L);
    }
    long double cdf = soma / 479001600.0L;
    return refletir ? 1.0L - cdf : cdf;
}

static long double randn_cdf(uintmax_t limite)
{
    if (limite == 0)
        return 0.0L;
    if (limite > (uintmax_t)RAND_MAX)
        return 1.0L;
    long double z = 6.0L * (long double)limite / RAND_MAX - 3.0L;
    return erfcl(-z / sqrtl(2.0L)) / 2.0L;
}

typedef struct {
    const char *nome;
    int (*gerar)(void);
    long double (*cdf)(uintmax_t limite);
} Gerador;

typedef struct {
    size_t n;
    int minimo;
    int maximo;
    size_t zeros;
    size_t ocorrencias_rand_max;
    long double media;
    long double m2;
} Estatisticas;

static void observar(Estatisticas *e, int valor)
{
    ++e->n;
    if (valor < e->minimo)
        e->minimo = valor;
    if (valor > e->maximo)
        e->maximo = valor;
    e->zeros += valor == 0;
    e->ocorrencias_rand_max += valor == RAND_MAX;

    /* Atualização de Welford para média e soma de desvios quadráticos. */
    long double diferenca = (long double)valor - e->media;
    e->media += diferenca / e->n;
    e->m2 += diferenca * ((long double)valor - e->media);
}

static int exportar_classes(FILE *csv, const Gerador *gerador, unsigned semente,
                            const Histograma *h, long double *distancia)
{
    /* Faixa fixa [0, RAND_MAX], com a mesma divisão inteira da Fase 2. */
    uintmax_t amplitude = (uintmax_t)RAND_MAX + 1;
    uintmax_t largura_base = amplitude / h->classes;
    uintmax_t classes_mais_largas = amplitude % h->classes;
    uintmax_t inferior = 0;
    long double cdf_anterior = 0.0L;
    size_t total = 0;
    *distancia = 0.0L;

    for (size_t j = 0; j < h->classes; ++j) {
        uintmax_t seguinte = inferior + largura_base + (j < classes_mais_largas);
        long double cdf = gerador->cdf(seguinte);
        long double esperada = cdf - cdf_anterior;
        size_t frequencia = h->frequencias[j];
        long double relativa = (long double)frequencia / h->total;
        *distancia += fabsl(relativa - esperada) / 2.0L;
        total += frequencia;
        if (fprintf(csv, "%s,%u,%zu,%zu,%zu,%ju,%ju,%zu,%.18Lg,%.18Lg,%d\n",
                    gerador->nome, semente, h->total, h->classes, j + 1, inferior,
                    seguinte - 1, frequencia, relativa, esperada, RAND_MAX) < 0)
            return 0;
        inferior = seguinte;
        cdf_anterior = cdf;
    }
    return total == h->total && inferior == amplitude;
}

static int registrar_marco(FILE *frequencias, FILE *estatisticas, const Gerador *gerador,
                           unsigned semente, const int *amostras, const Estatisticas *e)
{
    const IntervaloHistograma intervalo = {0, RAND_MAX};
    const size_t resolucoes[] = {10, 20};
    long double variancia = e->m2 / (e->n - 1);
    long double desvio = sqrtl(variancia);
    long double distancias[2];
    printf("\nGerador: %s | Semente: %u | RAND_MAX: %d\n", gerador->nome, semente, RAND_MAX);
    printf("n=%zu | min=%d | max=%d | media=%.9Lf | variancia(n-1)=%.9Le | desvio=%.9Lf"
           " | zeros=%zu | ocorrencias_RAND_MAX=%zu\n",
           e->n, e->minimo, e->maximo, e->media, variancia, desvio,
           e->zeros, e->ocorrencias_rand_max);

    for (size_t j = 0; j < sizeof resolucoes / sizeof resolucoes[0]; ++j) {
        Histograma *h;
        if (histograma_contar(amostras, e->n, resolucoes[j], &intervalo, &h) != HISTOGRAMA_OK)
            return 0;
        int ok = exportar_classes(frequencias, gerador, semente, h, &distancias[j])
                 && histograma_imprimir(stdout, gerador->nome, h) == HISTOGRAMA_OK;
        free(h);
        if (!ok)
            return 0;
    }
    printf("Variacao total vs. modelo | 10 classes: %.6Lf%% | 20 classes: %.6Lf%%\n",
           100.0L * distancias[0], 100.0L * distancias[1]);
    return fprintf(estatisticas, "%s,%u,%zu,%d,%d,%d,%zu,%zu,%.18Lg,%.18Lg,%.18Lg,%.18Lg,%.18Lg\n",
                   gerador->nome, semente, e->n, RAND_MAX, e->minimo, e->maximo,
                   e->zeros, e->ocorrencias_rand_max, e->media, variancia, desvio,
                   distancias[0], distancias[1]) >= 0;
}

static int executar(const Gerador *gerador, unsigned semente, FILE *frequencias,
                    FILE *estatisticas)
{
    const size_t marcos[] = {100, 1000, 10000, 100000, 1000000};
    int *amostras = malloc(marcos[sizeof marcos / sizeof marcos[0] - 1] * sizeof *amostras);
    if (amostras == NULL)
        return 0;

    Estatisticas e = {.minimo = RAND_MAX, .maximo = 0};
    srand(semente);
    int ok = 1;
    for (size_t m = 0; m < sizeof marcos / sizeof marcos[0] && ok; ++m) {
        while (e.n < marcos[m]) {
            int valor = gerador->gerar();
            if (valor < 0 || valor > RAND_MAX) {
                fprintf(stderr, "%s retornou %d fora da faixa em n=%zu.\n",
                        gerador->nome, valor, e.n + 1);
                free(amostras);
                return 0;
            }
            amostras[e.n] = valor;
            observar(&e, valor);
        }
        ok = registrar_marco(frequencias, estatisticas, gerador, semente, amostras, &e);
    }
    free(amostras);
    return ok && fflush(stdout) == 0;
}

int main(int argc, char **argv)
{
    const Gerador geradores[] = {
        {"rand", rand, uniforme_cdf},
        {"soma12", soma12, soma12_cdf},
        {"randn", randn, randn_cdf}
    };
    if (argc != 5) {
        fprintf(stderr, "Uso: %s rand|soma12|randn semente frequencias.csv estatisticas.csv\n",
                argv[0]);
        return EXIT_FAILURE;
    }
    const Gerador *gerador = NULL;
    for (size_t j = 0; j < sizeof geradores / sizeof geradores[0]; ++j) {
        if (strcmp(geradores[j].nome, argv[1]) == 0)
            gerador = &geradores[j];
    }

    char *fim;
    errno = 0;
    unsigned long semente = strtoul(argv[2], &fim, 10);
    if (gerador == NULL || argv[2][0] < '0' || argv[2][0] > '9' ||
        *fim != '\0' || errno == ERANGE || semente > UINT_MAX) {
        fputs("Gerador ou semente invalida.\n", stderr);
        return EXIT_FAILURE;
    }

    FILE *frequencias = fopen(argv[3], "a");
    if (frequencias == NULL) {
        perror(argv[3]);
        return EXIT_FAILURE;
    }
    FILE *estatisticas = fopen(argv[4], "a");
    if (estatisticas == NULL) {
        perror(argv[4]);
        fclose(frequencias);
        return EXIT_FAILURE;
    }
    int ok = executar(gerador, (unsigned)semente, frequencias, estatisticas);
    int fechamento_frequencias = fclose(frequencias);
    int fechamento_estatisticas = fclose(estatisticas);
    if (!ok || fechamento_frequencias != 0 || fechamento_estatisticas != 0) {
        fputs("O experimento falhou na coleta ou na gravacao dos resultados.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
