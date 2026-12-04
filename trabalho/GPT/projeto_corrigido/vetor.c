#include "vetor.h"
#include "histograma.h"

#include <math.h>
#include <stdlib.h>

static int tem_reserva;
static double reserva;

void iniciar_randn(unsigned semente)
{
    srand(semente);
    tem_reserva = 0;
}

int randn_corrigido(void)
{
    const double pi = 3.14159265358979323846;
    double z;
    if (tem_reserva) {
        tem_reserva = 0;
        z = reserva;
    } else {
        double u1;
        do {
            u1 = rand() / (RAND_MAX + 1.0);
        } while (u1 <= 0.0);
        double u2 = rand() / (RAND_MAX + 1.0);
        double raio = sqrt(-2.0 * log(u1));
        double angulo = 2.0 * pi * u2;
        z = raio * cos(angulo);
        reserva = raio * sin(angulo);
        tem_reserva = 1;
    }

    double valor = RAND_MAX / 2.0 + z * (RAND_MAX / 6.0);
    if (valor < 0.0)
        valor = 0.0;
    if (valor > RAND_MAX)
        valor = RAND_MAX;
    return (int)valor;
}

int preencher_vetor(int *vetor, size_t total, GeradorInteiro gerar)
{
    if (vetor == NULL || total == 0 || gerar == NULL)
        return 0;
    const IntervaloHistograma origem = {0, RAND_MAX};
    for (size_t j = 0; j < total; ++j) {
        int valor = gerar();
        size_t classe;
        if (histograma_classificar(origem, CLASSES_GAUSSIANAS, valor, &classe) != HISTOGRAMA_OK)
            return 0;
        vetor[j] = (int)classe;
    }
    return 1;
}

int maior_valor(const int *vetor, size_t total)
{
    int maior = vetor[0];
    for (size_t j = 1; j < total; ++j) {
        if (vetor[j] > maior)
            maior = vetor[j];
    }
    return maior;
}

int menor_valor(const int *vetor, size_t total)
{
    int menor = vetor[0];
    for (size_t j = 1; j < total; ++j) {
        if (vetor[j] < menor)
            menor = vetor[j];
    }
    return menor;
}
