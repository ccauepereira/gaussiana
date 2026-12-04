#include "histograma.h"
#include "vetor.h"

#include <stdlib.h>

/* Símbolo do f5.c, ligado com o main original renomeado. */
int randn(void);

enum { SEMENTE = 12345, TOTAL = 100000, K = CLASSES_GAUSSIANAS };

typedef struct {
    size_t posicao;
    int valor;
    int resto;
    size_t classe;
} Exemplo;

static int exportar_prefixo(size_t n)
{
    /* Registra mais estados durante o início do experimento. */
    if (n <= 100)
        return n >= 20 && n % 10 == 0;
    if (n <= 1000)
        return n % 25 == 0;
    if (n <= 10000)
        return n % 100 == 0;
    return n % 1000 == 0;
}

static int escrever_contagens(FILE *csv, size_t n, const size_t original[K],
                              const size_t corrigido[K])
{
    size_t soma_original = 0, soma_corrigida = 0;
    for (size_t j = 0; j < K; ++j) {
        soma_original += original[j];
        soma_corrigida += corrigido[j];
    }
    if (soma_original != n || soma_corrigida != n)
        return 0;

    for (size_t j = 0; j < K; ++j) {
        if (fprintf(csv, "%u,%zu,%zu,%zu,%zu,%.12f,%.12f,%d\n",
                    (unsigned int)SEMENTE, n, j, original[j], corrigido[j],
                    (double)original[j] / (double)n,
                    (double)corrigido[j] / (double)n, RAND_MAX) < 0)
            return 0;
    }
    return 1;
}

static int gerar_csvs(FILE *contagens, FILE *exemplos)
{
    const IntervaloHistograma dominio = {0, RAND_MAX};
    size_t original[K] = {0}, corrigido[K] = {0};
    Exemplo primeiros[K] = {0};

    if (fputs("semente,n,classe,original,corrigido,proporcao_original,"
              "proporcao_corrigida,rand_max\n", contagens) == EOF ||
        fputs("semente,posicao,y,resto,classe_corrigida,rand_max\n", exemplos) == EOF)
        return 0;

    srand(SEMENTE);
    for (size_t n = 1; n <= TOTAL; ++n) {
        int valor = randn();
        size_t classe;
        if (histograma_classificar(dominio, K, valor, &classe) != HISTOGRAMA_OK)
            return 0;

        int resto = valor % K;
        ++original[resto];
        ++corrigido[classe];
        if (primeiros[classe].posicao == 0)
            primeiros[classe] = (Exemplo){n, valor, resto, classe};

        if (exportar_prefixo(n) && !escrever_contagens(contagens, n, original, corrigido))
            return 0;
    }

    for (size_t j = 0; j < K; ++j) {
        Exemplo e = primeiros[j];
        if (e.posicao == 0 ||
            fprintf(exemplos, "%u,%zu,%d,%d,%zu,%d\n", (unsigned int)SEMENTE,
                    e.posicao, e.valor, e.resto, e.classe, RAND_MAX) < 0)
            return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <contagens.csv> <exemplos.csv>\n", argv[0]);
        return EXIT_FAILURE;
    }
    FILE *contagens = fopen(argv[1], "w");
    if (contagens == NULL) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    FILE *exemplos = fopen(argv[2], "w");
    if (exemplos == NULL) {
        perror(argv[2]);
        fclose(contagens);
        return EXIT_FAILURE;
    }

    int ok = gerar_csvs(contagens, exemplos);
    int fechar_contagens = fclose(contagens);
    int fechar_exemplos = fclose(exemplos);
    if (!ok || fechar_contagens == EOF || fechar_exemplos == EOF) {
        fputs("Falha na geração ou na gravação dos dados.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
