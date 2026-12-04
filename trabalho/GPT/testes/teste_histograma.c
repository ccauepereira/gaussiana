#include "histograma.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define QTD(vetor) (sizeof(vetor) / sizeof((vetor)[0]))
#define VERIFICAR(condicao) verificar((condicao), #condicao, __LINE__)

static void verificar(int passou, const char *condicao, int linha)
{
    if (!passou) {
        fprintf(stderr, "FALHOU na linha %d: %s\n", linha, condicao);
        exit(EXIT_FAILURE);
    }
}

static void verificar_contagens(const char *nome, const int *vetor, size_t total,
                               const IntervaloHistograma *intervalo,
                               const size_t *esperadas, size_t classes)
{
    int *copia = malloc(total * sizeof *vetor);
    VERIFICAR(copia != NULL);
    memcpy(copia, vetor, total * sizeof *vetor);

    Histograma *histograma = NULL;
    VERIFICAR(histograma_contar(vetor, total, classes, intervalo, &histograma)
              == HISTOGRAMA_OK);
    VERIFICAR(histograma != NULL);
    VERIFICAR(histograma->total == total && histograma->classes == classes);
    if (intervalo != NULL) {
        VERIFICAR(histograma->intervalo.minimo == intervalo->minimo);
        VERIFICAR(histograma->intervalo.maximo == intervalo->maximo);
    }

    size_t soma = 0;
    for (size_t j = 0; j < classes; ++j) {
        VERIFICAR(histograma->frequencias[j] == esperadas[j]);
        soma += histograma->frequencias[j];
    }
    VERIFICAR(soma == total);
    VERIFICAR(memcmp(copia, vetor, total * sizeof *vetor) == 0);

    printf("OK %s | frequencias:", nome);
    for (size_t j = 0; j < classes; ++j)
        printf(" %zu", histograma->frequencias[j]);
    printf(" | total: %zu\n", soma);
    free(copia);
    free(histograma);
}

static void testar_contagens(void)
{
    int uniforme[] = {0, 1, 2, 3, 4, 5, 6, 7};
    const size_t esperado_uniforme[] = {2, 2, 2, 2};
    const size_t esperado_duas_classes[] = {4, 4};
    verificar_contagens("uniforme deterministico", uniforme, QTD(uniforme), NULL,
                        esperado_uniforme, QTD(esperado_uniforme));
    verificar_contagens("mesmo vetor com duas classes", uniforme, QTD(uniforme),
                        NULL, esperado_duas_classes, QTD(esperado_duas_classes));

    int concentrado[] = {-7, -7, -7, -7, -7};
    const size_t esperado_concentrado[] = {5, 0, 0, 0};
    const IntervaloHistograma faixa_concentrado = {-9, -4};
    const size_t esperado_faixa_explicita[] = {0, 5, 0};
    verificar_contagens("concentrado", concentrado, QTD(concentrado), NULL,
                        esperado_concentrado, QTD(esperado_concentrado));
    verificar_contagens("concentrado no interior do intervalo explicito", concentrado,
                        QTD(concentrado), &faixa_concentrado, esperado_faixa_explicita,
                        QTD(esperado_faixa_explicita));

    int assimetrico[] = {0, 1, 1, 3, 3, 3, 3};
    const size_t esperado_assimetrico[] = {1, 2, 0, 4};
    verificar_contagens("assimetrico com classe desocupada", assimetrico,
                        QTD(assimetrico), NULL, esperado_assimetrico,
                        QTD(esperado_assimetrico));

    int negativos[] = {-5, -3, -2, 0, 1, 2};
    const IntervaloHistograma faixa_negativos = {-5, 2};
    const size_t esperado_negativos[] = {2, 2, 2};
    verificar_contagens("negativos e amplitude indivisivel", negativos,
                        QTD(negativos), &faixa_negativos, esperado_negativos,
                        QTD(esperado_negativos));

    int poucos[] = {-1, 1};
    const size_t esperado_poucos[] = {1, 0, 1, 0, 0};
    verificar_contagens("mais classes que inteiros no intervalo", poucos, QTD(poucos),
                        NULL, esperado_poucos, QTD(esperado_poucos));

    int extremos[] = {INT_MIN, -1, 1, INT_MAX};
    const size_t esperado_extremos[] = {2, 2};
    const size_t esperado_uma_classe[] = {4};
    verificar_contagens("INT_MIN e INT_MAX", extremos, QTD(extremos), NULL,
                        esperado_extremos, QTD(esperado_extremos));
    verificar_contagens("INT_MIN e INT_MAX em classe unica", extremos, QTD(extremos),
                        NULL, esperado_uma_classe, QTD(esperado_uma_classe));
}

static void testar_fronteiras(void)
{
    const IntervaloHistograma faixa = {-5, 2};
    const size_t classes_esperadas[] = {0, 0, 0, 1, 1, 1, 2, 2};
    for (int valor = -5; valor <= 2; ++valor) {
        Histograma *histograma = NULL;
        VERIFICAR(histograma_contar(&valor, 1, 3, &faixa, &histograma)
                  == HISTOGRAMA_OK);
        for (size_t j = 0; j < 3; ++j) {
            size_t esperado = (j == classes_esperadas[valor + 5]);
            VERIFICAR(histograma->frequencias[j] == esperado);
        }
        free(histograma);
    }
    puts("OK fronteiras | 8 valores testados isoladamente, uma classe por valor");
}

static void testar_entradas_invalidas(void)
{
    int valido[] = {0, 1};
    const IntervaloHistograma invertido = {2, 1};
    const IntervaloHistograma estreito = {0, 0};
    int abaixo = -1;
    Histograma *h = NULL;

    VERIFICAR(histograma_contar(NULL, 2, 1, NULL, &h) == HISTOGRAMA_ARGUMENTO_INVALIDO);
    VERIFICAR(h == NULL);
    VERIFICAR(histograma_contar(valido, 0, 1, NULL, &h) == HISTOGRAMA_ARGUMENTO_INVALIDO);
    VERIFICAR(h == NULL);
    VERIFICAR(histograma_contar(valido, 2, 0, NULL, &h) == HISTOGRAMA_ARGUMENTO_INVALIDO);
    VERIFICAR(h == NULL);
    VERIFICAR(histograma_contar(valido, 2, 1, NULL, NULL) == HISTOGRAMA_ARGUMENTO_INVALIDO);
    VERIFICAR(histograma_contar(valido, 2, 1, &invertido, &h)
              == HISTOGRAMA_ARGUMENTO_INVALIDO);
    VERIFICAR(h == NULL);
    VERIFICAR(histograma_contar(valido, 2, 1, &estreito, &h) == HISTOGRAMA_FORA_DO_INTERVALO);
    VERIFICAR(h == NULL);
    VERIFICAR(histograma_contar(&abaixo, 1, 1, &estreito, &h)
              == HISTOGRAMA_FORA_DO_INTERVALO);
    VERIFICAR(h == NULL);
    VERIFICAR(histograma_contar(valido, 2, SIZE_MAX, NULL, &h) == HISTOGRAMA_SEM_MEMORIA);
    VERIFICAR(h == NULL);
    VERIFICAR(histograma_imprimir(stdout, "invalido", NULL) == HISTOGRAMA_ARGUMENTO_INVALIDO);
    VERIFICAR(histograma_exibir(NULL, "invalido", valido, 2, 1, NULL)
              == HISTOGRAMA_ARGUMENTO_INVALIDO);
    VERIFICAR(histograma_exibir(stdout, NULL, valido, 2, 1, NULL)
              == HISTOGRAMA_ARGUMENTO_INVALIDO);
    puts("OK entradas invalidas | 11 rejeicoes com estado definido");
}

static void testar_saida(void)
{
    const int vetor[] = {0, 1, 1, 3, 3, 3, 3};
    const size_t frequencias[] = {1, 2, 0, 4};
    const size_t barras[] = {15, 30, 0, 60};
    const long double percentuais[] = {14.29L, 28.57L, 0.00L, 57.14L};
    FILE *arquivo = tmpfile();
    VERIFICAR(arquivo != NULL);
    VERIFICAR(histograma_exibir(arquivo, "Amostra assimetrica", vetor, QTD(vetor),
                              QTD(frequencias), NULL) == HISTOGRAMA_OK);
    VERIFICAR(fflush(arquivo) == 0);
    rewind(arquivo);

    char linha[256];
    VERIFICAR(fgets(linha, sizeof linha, arquivo) != NULL);
    VERIFICAR(strcmp(linha, "Amostra assimetrica\n") == 0);
    VERIFICAR(fgets(linha, sizeof linha, arquivo) != NULL);
    VERIFICAR(strcmp(linha, "Amostras: 7 | Classes: 4 | Intervalo: [0, 3]\n") == 0);
    VERIFICAR(fgets(linha, sizeof linha, arquivo) != NULL);

    long double soma_percentuais = 0;
    for (size_t j = 0; j < QTD(frequencias); ++j) {
        size_t classe, frequencia;
        int inferior, superior, inicio_barra = 0;
        long double percentual;
        VERIFICAR(fgets(linha, sizeof linha, arquivo) != NULL);
        VERIFICAR(sscanf(linha, "%zu [%d, %d] %zu %Lf%% | %n", &classe, &inferior,
                        &superior, &frequencia, &percentual, &inicio_barra) == 5);
        VERIFICAR(inicio_barra > 0);
        VERIFICAR(classe == j + 1 && inferior == (int)j && superior == (int)j);
        VERIFICAR(frequencia == frequencias[j]);
        VERIFICAR(percentual == percentuais[j]);
        const char *barra = linha + inicio_barra;
        size_t asteriscos = strspn(barra, "*");
        VERIFICAR(asteriscos == barras[j] && asteriscos <= HISTOGRAMA_LIMITE_BARRA);
        VERIFICAR(strcmp(barra + asteriscos, asteriscos == 0 ? "" : "\n") == 0);
        soma_percentuais += percentual;
    }
    VERIFICAR(soma_percentuais >= 99.98L && soma_percentuais <= 100.02L);
    VERIFICAR(fgets(linha, sizeof linha, arquivo) == NULL && feof(arquivo));
    VERIFICAR(fclose(arquivo) == 0);
    printf("OK saida ASCII | barras: 15 30 0 60 | soma exibida: %.2Lf%%\n",
           soma_percentuais);

    putchar('\n');
    VERIFICAR(histograma_exibir(stdout, "Amostra assimetrica", vetor, QTD(vetor),
                              QTD(frequencias), NULL) == HISTOGRAMA_OK);
    VERIFICAR(fflush(stdout) == 0);
}

static void testar_arredondamento_e_classes_excedentes(void)
{
    const int uniforme[] = {0, 1, 2};
    int desbalanceado[62] = {0};
    desbalanceado[61] = 1;

    FILE *arquivo = tmpfile();
    VERIFICAR(arquivo != NULL);
    VERIFICAR(histograma_exibir(arquivo, "Uniforme", uniforme, QTD(uniforme), 5, NULL)
              == HISTOGRAMA_OK);
    VERIFICAR(histograma_exibir(arquivo, "Desbalanceado", desbalanceado,
                              QTD(desbalanceado), 2, NULL) == HISTOGRAMA_OK);
    VERIFICAR(fflush(arquivo) == 0);
    rewind(arquivo);

    char linha[256];
    size_t um_terco = 0, classes_vazias = 0, barra_suprimida = 0;
    while (fgets(linha, sizeof linha, arquivo) != NULL) {
        if (strstr(linha, "33.33% | ") != NULL)
            ++um_terco;
        if (strstr(linha, "vazia") != NULL && strstr(linha, "0     0.00% | \n") != NULL)
            ++classes_vazias;
        if (strstr(linha, "1     1.61% | \n") != NULL)
            ++barra_suprimida;
    }
    VERIFICAR(feof(arquivo));
    VERIFICAR(um_terco == 3 && classes_vazias == 2 && barra_suprimida == 1);
    VERIFICAR(fclose(arquivo) == 0);
    puts("OK arredondamento | soma exibida: 99.99% | 2 classes vazias | 1 barra de 0 com frequencia positiva");
}

int main(void)
{
    testar_contagens();
    testar_fronteiras();
    testar_entradas_invalidas();
    testar_saida();
    testar_arredondamento_e_classes_excedentes();
    puts("\nTodos os grupos de testes passaram.");
    return EXIT_SUCCESS;
}
