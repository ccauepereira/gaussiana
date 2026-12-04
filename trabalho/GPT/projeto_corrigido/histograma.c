#include "histograma.h"

#include <stdint.h>
#include <stdlib.h>

typedef struct {
    uintmax_t largura_base;
    uintmax_t classes_mais_largas;
    uintmax_t limite_classes_mais_largas;
} Particao;

static uintmax_t distancia(int menor, int maior)
{
    return (uintmax_t)maior - (uintmax_t)menor;
}

static Particao particionar(IntervaloHistograma intervalo, size_t classes)
{
    Particao particao = {0, 0, 0};
    if (classes == 1)
        return particao;

    uintmax_t amplitude = distancia(intervalo.minimo, intervalo.maximo);
    particao.largura_base = amplitude / classes;
    particao.classes_mais_largas = amplitude % classes + 1;

    /* Divide amplitude + 1 sem precisar representar essa soma. */
    if (particao.classes_mais_largas == classes) {
        ++particao.largura_base;
        particao.classes_mais_largas = 0;
    }
    if (particao.classes_mais_largas != 0) {
        particao.limite_classes_mais_largas =
            particao.classes_mais_largas * (particao.largura_base + 1);
    }
    return particao;
}

static size_t classe_do_valor(Particao particao, uintmax_t deslocamento)
{
    if (deslocamento < particao.limite_classes_mais_largas)
        return (size_t)(deslocamento / (particao.largura_base + 1));

    /* Se a largura base é zero, todo valor válido cai no ramo anterior. */
    return (size_t)(particao.classes_mais_largas +
                    (deslocamento - particao.limite_classes_mais_largas) /
                        particao.largura_base);
}

EstadoHistograma histograma_classificar(IntervaloHistograma intervalo, size_t classes,
                                        int valor, size_t *indice)
{
    if (indice == NULL || classes == 0 || intervalo.minimo > intervalo.maximo)
        return HISTOGRAMA_ARGUMENTO_INVALIDO;
    if (valor < intervalo.minimo || valor > intervalo.maximo)
        return HISTOGRAMA_FORA_DO_INTERVALO;

    *indice = classes == 1 ? 0 : classe_do_valor(particionar(intervalo, classes),
                                                distancia(intervalo.minimo, valor));
    return HISTOGRAMA_OK;
}

static IntervaloHistograma intervalo_observado(const int *vetor, size_t total)
{
    IntervaloHistograma intervalo = {vetor[0], vetor[0]};
    for (size_t i = 1; i < total; ++i) {
        if (vetor[i] < intervalo.minimo)
            intervalo.minimo = vetor[i];
        if (vetor[i] > intervalo.maximo)
            intervalo.maximo = vetor[i];
    }
    return intervalo;
}

EstadoHistograma histograma_contar(const int *vetor, size_t total, size_t classes,
                                  const IntervaloHistograma *intervalo,
                                  Histograma **resultado)
{
    if (resultado == NULL)
        return HISTOGRAMA_ARGUMENTO_INVALIDO;
    *resultado = NULL;
    if (vetor == NULL || total == 0 || classes == 0 ||
        total > SIZE_MAX / sizeof *vetor)
        return HISTOGRAMA_ARGUMENTO_INVALIDO;
    if (classes > (SIZE_MAX - sizeof(Histograma)) / sizeof(size_t))
        return HISTOGRAMA_SEM_MEMORIA;

    IntervaloHistograma faixa = intervalo == NULL
                                    ? intervalo_observado(vetor, total) : *intervalo;
    if (faixa.minimo > faixa.maximo)
        return HISTOGRAMA_ARGUMENTO_INVALIDO;

    Histograma *histograma = calloc(1, sizeof *histograma + classes * sizeof(size_t));
    if (histograma == NULL)
        return HISTOGRAMA_SEM_MEMORIA;

    histograma->intervalo = faixa;
    histograma->total = total;
    histograma->classes = classes;
    Particao particao = particionar(faixa, classes);
    for (size_t i = 0; i < total; ++i) {
        int valor = vetor[i];
        if (valor < faixa.minimo || valor > faixa.maximo) {
            free(histograma);
            return HISTOGRAMA_FORA_DO_INTERVALO;
        }
        size_t classe = classes == 1 ? 0 :
            classe_do_valor(particao, distancia(faixa.minimo, valor));
        ++histograma->frequencias[classe];
    }
    *resultado = histograma;
    return HISTOGRAMA_OK;
}

static int valor_no_deslocamento(int minimo, uintmax_t deslocamento)
{
    if (minimo >= 0)
        return minimo + (int)deslocamento;

    uintmax_t ate_zero = distancia(minimo, 0);
    if (deslocamento < ate_zero)
        return minimo + (int)deslocamento;
    return (int)(deslocamento - ate_zero);
}

static int comprimento_barra(size_t frequencia, size_t maior)
{
    size_t resto = 0;
    int comprimento = 0;
    size_t ate_maior = maior - frequencia;
    for (int i = 0; i < HISTOGRAMA_LIMITE_BARRA; ++i) {
        /* Acumula frequencia/maior sem multiplicar a frequência por 60. */
        if (resto >= ate_maior) {
            resto -= ate_maior;
            ++comprimento;
        } else {
            resto += frequencia;
        }
    }
    return comprimento;
}

EstadoHistograma histograma_imprimir(FILE *saida, const char *nome,
                                    const Histograma *histograma)
{
    if (saida == NULL || nome == NULL || histograma == NULL)
        return HISTOGRAMA_ARGUMENTO_INVALIDO;

    size_t maior = 0;
    for (size_t j = 0; j < histograma->classes; ++j) {
        if (histograma->frequencias[j] > maior)
            maior = histograma->frequencias[j];
    }
    if (fprintf(saida, "%s\nAmostras: %zu | Classes: %zu | Intervalo: [%d, %d]\n"
                      "Classe  Limites inclusivos          Frequencia   Relativa | Barra\n",
                nome, histograma->total, histograma->classes,
                histograma->intervalo.minimo, histograma->intervalo.maximo) < 0)
        return HISTOGRAMA_ERRO_DE_ESCRITA;

    static const char estrelas[] =
        "******************************"
        "******************************";
    _Static_assert(sizeof estrelas - 1 == HISTOGRAMA_LIMITE_BARRA,
                   "A barra precisa ter o limite declarado de asteriscos");

    Particao particao = particionar(histograma->intervalo, histograma->classes);
    uintmax_t inicio = 0;
    for (size_t j = 0; j < histograma->classes; ++j) {
        uintmax_t largura = particao.largura_base + (j < particao.classes_mais_largas);
        int escritos;
        if (histograma->classes == 1) {
            escritos = fprintf(saida, "%6zu  [%11d, %11d]", j + 1,
                               histograma->intervalo.minimo, histograma->intervalo.maximo);
        } else if (largura == 0) {
            escritos = fprintf(saida, "%6zu  %-26s", j + 1, "vazia");
        } else {
            uintmax_t fim = inicio + (largura - 1);
            escritos = fprintf(saida, "%6zu  [%11d, %11d]", j + 1,
                               valor_no_deslocamento(histograma->intervalo.minimo, inicio),
                               valor_no_deslocamento(histograma->intervalo.minimo, fim));
            if (j + 1 < histograma->classes)
                inicio = fim + 1;
        }

        size_t frequencia = histograma->frequencias[j];
        long double percentual = 100.0L * ((long double)frequencia / histograma->total);
        int barra = comprimento_barra(frequencia, maior);
        if (escritos < 0 ||
            fprintf(saida, "  %10zu   %6.2Lf%% | %.*s\n", frequencia,
                    percentual, barra, estrelas) < 0)
            return HISTOGRAMA_ERRO_DE_ESCRITA;
    }
    return HISTOGRAMA_OK;
}

EstadoHistograma histograma_exibir(FILE *saida, const char *nome, const int *vetor,
                                  size_t total, size_t classes,
                                  const IntervaloHistograma *intervalo)
{
    if (saida == NULL || nome == NULL)
        return HISTOGRAMA_ARGUMENTO_INVALIDO;

    Histograma *histograma;
    EstadoHistograma estado = histograma_contar(vetor, total, classes, intervalo,
                                               &histograma);
    if (estado == HISTOGRAMA_OK) {
        estado = histograma_imprimir(saida, nome, histograma);
        free(histograma);
    }
    return estado;
}
