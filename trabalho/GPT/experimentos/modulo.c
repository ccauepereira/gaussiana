#include "histograma.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/* Símbolos do f5.c, compilado com main renomeado apenas para ligação. */
int randn(void);
void preencherVetor(int *p, int pos_inicial, int t, int i, int q, int (*fg)(void));

enum { CLASSES = 10, TOTAL = 1000000 };

static int *origens;
static size_t capturadas;

static int capturar_randn(void)
{
    if (capturadas >= TOTAL) {
        fputs("O preenchimento excedeu o numero esperado de chamadas.\n", stderr);
        exit(EXIT_FAILURE);
    }
    int valor = randn();
    origens[capturadas++] = valor;
    return valor;
}

typedef enum { SEM_SATURACAO, SATURACAO_INFERIOR, SATURACAO_SUPERIOR } Saturacao;

static int randn_instrumentado(Saturacao *saturacao)
{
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
    *saturacao = SEM_SATURACAO;
    if (v < 0) {
        *saturacao = SATURACAO_INFERIOR;
        v = 0;
    }
    if (v > RAND_MAX) {
        *saturacao = SATURACAO_SUPERIOR;
        v = RAND_MAX;
    }
    return (int)v;
}

typedef struct {
    size_t zeros;
    size_t maximos;
    size_t saturados_baixo;
    size_t saturados_alto;
} Extremos;

/* P(Y < fronteira) para a normal ideal, após saturação e piso. */
static long double cdf_antes(uintmax_t fronteira)
{
    if (fronteira == 0)
        return 0.0L;
    if (fronteira > (uintmax_t)RAND_MAX)
        return 1.0L;
    long double z = 6.0L * (long double)fronteira / RAND_MAX - 3.0L;
    return erfcl(-z / sqrtl(2.0L)) / 2.0L;
}

static int registrar(FILE *csv, unsigned semente, const Histograma *h,
                     int apos, Extremos extremos)
{
    uintmax_t amplitude = (uintmax_t)h->intervalo.maximo + 1;
    uintmax_t base = amplitude / CLASSES;
    uintmax_t largas = amplitude % CLASSES;
    uintmax_t inferior = 0;
    long double referencias[CLASSES];
    uintmax_t limites[CLASSES + 1] = {0};
    long double tv = 0.0L;
    size_t soma = 0;
    for (size_t j = 0; j < CLASSES; ++j) {
        uintmax_t seguinte = inferior + base + (j < largas);
        limites[j + 1] = seguinte;
        referencias[j] = apos ? 1.0L / CLASSES : cdf_antes(seguinte) - cdf_antes(inferior);
        size_t f = h->frequencias[j];
        soma += f;
        tv += fabsl((long double)f / h->total - referencias[j]) / 2.0L;
        inferior = seguinte;
    }
    if (soma != h->total || inferior != amplitude)
        return 0;

    const char *etapa = apos ? "depois" : "antes";
    const char *transformacao = apos ? "modulo_10" : "identidade";
    const char *referencia = apos ? "uniforme_10" : "normal_saturada_discretizada";
    size_t classe_maximo = apos ? RAND_MAX % CLASSES : CLASSES - 1;

    for (size_t j = 0; j < CLASSES; ++j) {
        size_t f = h->frequencias[j];
        if (fprintf(csv, "%s,randn,%s,%u,%zu,%d,%d,%zu,%ju,%ju,%zu,%.18Lg,%s,%.18Lg,%.18Lg,%zu,%zu,%zu,%zu\n",
                    etapa, transformacao, semente, h->total, RAND_MAX, CLASSES,
                    j + 1, limites[j], limites[j + 1] - 1, f, (long double)f / h->total,
                    referencia, referencias[j], tv, j == 0 ? extremos.zeros : 0,
                    j == classe_maximo ? extremos.maximos : 0,
                    j == 0 ? extremos.saturados_baixo : 0,
                    j == classe_maximo ? extremos.saturados_alto : 0) < 0)
            return 0;
    }
    printf("\nEtapa: %s | Semente: %u | n: %zu | Transformacao: %s\n",
           etapa, semente, h->total, transformacao);
    if (histograma_imprimir(stdout, apos ? "Vetor de preencherVetor" : "Retornos de randn",
                            h) != HISTOGRAMA_OK)
        return 0;
    printf("TV vs. %s: %.8Lf%% | Y=0: %zu | Y=RAND_MAX: %zu | saturados abaixo: %zu | acima: %zu\n",
           referencia, 100.0L * tv, extremos.zeros, extremos.maximos,
           extremos.saturados_baixo, extremos.saturados_alto);
    return 1;
}

static int analisar_marco(FILE *csv, unsigned semente, size_t n, const int *restos,
                          Extremos extremos)
{
    const IntervaloHistograma antes = {0, RAND_MAX};
    const IntervaloHistograma depois = {0, CLASSES - 1};
    Histograma *h_antes;
    if (histograma_contar(origens, n, CLASSES, &antes, &h_antes) != HISTOGRAMA_OK)
        return 0;
    Histograma *h_depois;
    if (histograma_contar(restos, n, CLASSES, &depois, &h_depois) != HISTOGRAMA_OK) {
        free(h_antes);
        return 0;
    }
    int ok = registrar(csv, semente, h_antes, 0, extremos)
             && registrar(csv, semente, h_depois, 1, extremos);
    free(h_antes);
    free(h_depois);
    return ok;
}

static int executar(FILE *csv, unsigned semente)
{
    const size_t marcos[] = {100, 1000, 10000, 100000, TOTAL};
    origens = malloc((size_t)TOTAL * sizeof *origens);
    int *restos = malloc((size_t)TOTAL * sizeof *restos);
    int ok = origens != NULL && restos != NULL;
    if (ok) {
        srand(semente);
        preencherVetor(restos, 0, TOTAL, 0, CLASSES, capturar_randn);
        ok = capturadas == TOTAL;
    }
    if (ok) {
        srand(semente);
        Extremos extremos = {0};
        size_t marco = 0;
        for (size_t j = 0; j < capturadas && ok; ++j) {
            int y = origens[j];
            int d = restos[j];
            Saturacao saturacao;
            int teste = randn_instrumentado(&saturacao);
            if (y < 0 || y > RAND_MAX || d < 0 || d >= CLASSES || d != y % CLASSES || teste != y) {
                fprintf(stderr, "Divergencia em semente %u, amostra %zu: Y=%d D=%d instrumento=%d\n",
                        semente, j + 1, y, d, teste);
                ok = 0;
                break;
            }
            extremos.zeros += y == 0;
            extremos.maximos += y == RAND_MAX;
            extremos.saturados_baixo += saturacao == SATURACAO_INFERIOR;
            extremos.saturados_alto += saturacao == SATURACAO_SUPERIOR;
            if (j + 1 == marcos[marco]) {
                ok = analisar_marco(csv, semente, j + 1, restos, extremos);
                ++marco;
            }
        }
    }
    free(restos);
    free(origens);
    if (ok)
        printf("Semente %u | %d pares verificados pela identidade | %d retornos conferidos com instrumento de saturacao\n",
               semente, TOTAL, TOTAL);
    return ok && fflush(stdout) == 0;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Uso: %s semente frequencias.csv\n", argv[0]);
        return EXIT_FAILURE;
    }
    errno = 0;
    char *fim;
    unsigned long semente = strtoul(argv[1], &fim, 10);
    if (argv[1][0] < '0' || argv[1][0] > '9' || *fim || errno == ERANGE || semente > UINT_MAX) {
        fputs("Semente invalida.\n", stderr);
        return EXIT_FAILURE;
    }
    FILE *csv = fopen(argv[2], "a");
    if (csv == NULL) {
        perror(argv[2]);
        return EXIT_FAILURE;
    }
    int ok = executar(csv, (unsigned)semente);
    if (fclose(csv) != 0 || !ok) {
        fputs("Falha na auditoria ou na gravacao dos resultados.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
