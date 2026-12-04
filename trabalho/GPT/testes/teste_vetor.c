#include "histograma.h"
#include "vetor.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define QTD(vetor) (sizeof(vetor) / sizeof((vetor)[0]))

static size_t chamadas;

static int gerar_fronteiras(void)
{
    const int valores[] = {0, RAND_MAX / 2, RAND_MAX};
    return valores[chamadas++];
}

static int gerar_invalido(void)
{
    return -1;
}

static void testar_extremos(void)
{
    const int valores[] = {-5, -9, -2, -7};
    const int unico[] = {-3};
    assert(maior_valor(valores, QTD(valores)) == -2);
    assert(menor_valor(valores, QTD(valores)) == -9);
    assert(maior_valor(unico, QTD(unico)) == -3);
    assert(menor_valor(unico, QTD(unico)) == -3);
    puts("OK maximo e minimo em vetores negativos e unitarios");
}

static void testar_classes(void)
{
    const IntervaloHistograma intervalo = {0, RAND_MAX};
    uintmax_t amplitude = (uintmax_t)RAND_MAX + 1;
    uintmax_t extras = amplitude % CLASSES_GAUSSIANAS;
    uintmax_t limite = 0;
    for (size_t j = 0; j < CLASSES_GAUSSIANAS; ++j) {
        uintmax_t largura = amplitude / CLASSES_GAUSSIANAS + (j < extras);
        const int pares[] = {(int)limite, (int)(limite + largura - 1)};
        for (size_t k = 0; k < QTD(pares); ++k) {
            size_t indice;
            assert(histograma_classificar(intervalo, CLASSES_GAUSSIANAS, pares[k], &indice)
                   == HISTOGRAMA_OK && indice == j);
            Histograma *h = NULL;
            assert(histograma_contar(&pares[k], 1, CLASSES_GAUSSIANAS, &intervalo, &h)
                   == HISTOGRAMA_OK);
            assert(h->frequencias[j] == 1);
            free(h);
        }
        limite += largura;
    }
    assert(limite == amplitude);
    size_t indice = SIZE_MAX;
    assert(histograma_classificar(intervalo, 10, -1, &indice) == HISTOGRAMA_FORA_DO_INTERVALO);
    assert(histograma_classificar(intervalo, 0, 0, &indice) == HISTOGRAMA_ARGUMENTO_INVALIDO);
    assert(histograma_classificar(intervalo, 10, 0, NULL) == HISTOGRAMA_ARGUMENTO_INVALIDO);
    assert(indice == SIZE_MAX);
    puts("OK 20 extremos inclusivos: ordem, cobertura, indices e acordo com histograma");
}

static void testar_preenchimento(void)
{
    const int esperados[] = {0, 4, 9};
    int vetor[] = {-1, -1, -1};
    assert(preencher_vetor(vetor, QTD(vetor), gerar_fronteiras));
    assert(chamadas == QTD(vetor) && memcmp(vetor, esperados, sizeof vetor) == 0);
    assert(!preencher_vetor(NULL, QTD(vetor), gerar_fronteiras));
    assert(!preencher_vetor(vetor, 0, gerar_fronteiras));
    assert(!preencher_vetor(vetor, QTD(vetor), NULL));
    assert(!preencher_vetor(vetor, QTD(vetor), gerar_invalido));
    assert(memcmp(vetor, esperados, sizeof vetor) == 0);
    puts("OK preenchimento deterministico e rejeicao de argumentos invalidos");
}

static void testar_semente(void)
{
    int referencia[3];
    iniciar_randn(12345);
    for (size_t j = 0; j < QTD(referencia); ++j)
        referencia[j] = randn_corrigido();
    iniciar_randn(12345);
    for (size_t j = 0; j < QTD(referencia); ++j)
        assert(referencia[j] == randn_corrigido());
    puts("OK reinicio da reserva apos numero impar de chamadas");
}

int main(void)
{
    testar_extremos();
    testar_classes();
    testar_preenchimento();
    testar_semente();
    return EXIT_SUCCESS;
}
