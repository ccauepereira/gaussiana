# O Sino que Desaparece

Investigação de um programa em C que pretende produzir valores com distribuição aproximadamente normal. O problema aparece no preenchimento do vetor: o gerador preserva um perfil em sino, mas a operação `% 10` transforma os valores em restos quase uniformes.

O repositório reúne o [código fornecido na atividade](trabalho/daniel/f5.c), uma [versão corrigida](trabalho/GPT/projeto_corrigido/corrigido.c), experimentos reproduzíveis e os quatro histogramas solicitados no [enunciado](trabalho/daniel/analiseAP01.pdf).

## O problema em uma figura

```mermaid
flowchart TD
    A["randn() gera Y entre 0 e RAND_MAX"] --> B{"Como o valor é armazenado?"}
    B -->|Original| C["Y % 10"]
    B -->|Corrigido| D["classe(Y) — índice de 0 a 9"]
    C --> E["Mistura valores de regiões distantes"]
    D --> F["Mantém a ordem das dez faixas"]
    E --> G["Histograma quase uniforme"]
    F --> H["Histograma com concentração central"]
```

O operador `%` está correto: o problema é **usá-lo para representar a posição do número na distribuição**. Valores como `13`, `103` e `1003` têm o mesmo resto, embora estejam em regiões distintas da escala.

Na correção, o intervalo inteiro `[0, RAND_MAX]` é dividido em dez faixas contíguas, com tamanhos tão próximos quanto possível. Cada valor passa a ser armazenado pelo **índice de sua faixa**, mantendo a ordem e a concentração central observadas no gerador.

## Resultados experimentais

Os gráficos abaixo foram construídos a partir das **contagens registradas nas execuções em C**, utilizando a semente `12345`. O eixo vertical está em porcentagem para permitir a comparação mesmo quando o total de amostras muda.

### 1. Validação dos geradores

| `rand()` — 10.000 amostras | `soma12()` — 10.000 amostras |
|:---:|:---:|
| ![Histograma de rand, aproximadamente uniforme](trabalho/GPT/resultados/graficos/histograma_rand.png) | ![Histograma de soma12, com concentração central](trabalho/GPT/resultados/graficos/histograma_soma12.png) |

`rand()` produziu contagens próximas entre as dez classes. `soma12()`, que calcula a média de doze valores pseudoaleatórios uniformes, apresentou maior concentração no centro.

### 2. Programa original × programa corrigido

**Comparação pareada:** os dois histogramas usam os mesmos 100.000 retornos de `randn()`. Muda apenas a forma de armazenar cada número no vetor.

| Original — `randn() % 10` | Corrigido — índice da classe |
|:---:|:---:|
| ![Histograma do programa original quase uniforme](trabalho/GPT/resultados/graficos/histograma_original.png) | ![Histograma da versão corrigida, com perfil em sino](trabalho/GPT/resultados/graficos/histograma_corrigido.png) |

| Medida — 100.000 valores | Original | Corrigido |
|---|---:|---:|
| Frequência nas classes centrais 4 e 5 | 19,834% | **45,021%** |
| Distância à referência normal agrupada¹ | 37,1591% | **0,4547%** |
| Faixa dos valores armazenados | 0–9 | 0–9 |

¹ Distância de variação total das dez frequências observadas para as probabilidades de referência das dez **faixas ordenadas**. A referência é a mesma para as duas versões.

O resultado corrigido não é apenas visual: nas verificações pareadas relatadas, **3 milhões de retornos** foram comparados e as contagens corrigidas coincidiram com as classes calculadas diretamente sobre os números completos.

## Como executar

**Requisitos:** GCC com suporte a C11, GNU Make, Bash e Python 3. A compilação em C utiliza `libm`.

Na raiz do repositório:

```bash
make
make histogramas
```

`make histogramas` executa os quatro casos: `rand()` e `soma12()` com 10.000 amostras; vetor original e vetor corrigido com 100.000 amostras. Todos utilizam dez classes e os valores apresentados são calculados pelo código C no terminal.

Outros comandos úteis:

```bash
make original                               # Executa o código fornecido
make corrigido                              # Executa a versão corrigida
make corrigido N=10000 OP=1 SEMENTE=12345   # 10.000 valores, mínimo, semente fixa
make teste                                 # Testes de implementação e da CLI
make experimentos                          # Comparação pareada e exportação de CSV
make limpar                                # Remove apenas arquivos compilados
```

Na execução direta de `build/corrigido`, os argumentos são `tamanho`, `operação` (`0` = máximo; `1` = mínimo) e `semente` opcional. Os comandos `make` acima dependem das regras definidas no Makefile da raiz.

### O que é verificado

Os testes cobrem contagem e limites das classes, máximo e mínimo, classificação dos valores, reinicialização do gerador, argumentos inválidos e conservação das frequências. O histograma ASCII limita a maior barra a **60 asteriscos**. Os experimentos com sementes fixas permitem comparar contagens sem depender do relógio.

## Organização do repositório

```text
trabalho/
├── daniel/                # Código e enunciado fornecidos
│   ├── f5.c
│   └── analiseAP01.pdf
└── GPT/
    ├── projeto_corrigido/ # Código C da solução final
    ├── experimentos/      # Geradores, módulo e comparações
    ├── testes/            # Testes executados pelo terminal
    ├── resultados/        # CSVs, gráficos e evidências
    │   └── graficos/      # Imagens exibidas neste README
    └── visualizacao/      # Scripts de visualização, quando disponíveis
```

O ponto de entrada da solução é [`corrigido.c`](trabalho/GPT/projeto_corrigido/corrigido.c). O arquivo `trabalho/daniel/f5.c` permanece inalterado para comparação.

Os dados agregados estão em [`frequencias_fase3.csv`](trabalho/GPT/resultados/frequencias_fase3.csv), [`frequencias_fase4.csv`](trabalho/GPT/resultados/frequencias_fase4.csv) e [`frequencias_fase5.csv`](trabalho/GPT/resultados/frequencias_fase5.csv). Os registros completos de terminal ficam em [`resultados/evidencias/`](trabalho/GPT/resultados/evidencias/).

### Dados para visualização — Fase 7A

~~~bash
make dados-animacao
~~~

O exportador liga a função `randn()` do código original e aplica, a cada retorno, `Y % 10` e a classificação usada pela solução corrigida. Ele usa a semente `12345` e 100.000 amostras. O alvo grava os CSVs em `trabalho/GPT/resultados/` depois de validar cada estado e conferir os marcos com as Fases 4 e 5.

- [`dados_animacao.csv`](trabalho/GPT/resultados/dados_animacao.csv) tem 225 estados cumulativos de dez linhas. Os prefixos vão de 20 a 100 de dez em dez, até 1.000 de 25 em 25, até 10.000 de 100 em 100 e até 100.000 de 1.000 em 1.000. As proporções estão em frações de 0 a 1.
- [`exemplos_transformacao.csv`](trabalho/GPT/resultados/exemplos_transformacao.csv) reúne o primeiro valor observado em cada faixa corrigida, em ordem de classe. A posição começa em 1 e identifica o retorno na mesma sequência.

As contagens são observações acumuladas e podem alimentar a etapa de animação diretamente.

## Observações técnicas

- O perfil em sino é **aproximado**, não uma distribuição normal contínua perfeita: `randn()` aplica Box–Muller, escala, saturação em `[0, RAND_MAX]` e conversão para inteiro.
- As sequências geradas por `rand()` podem variar entre implementações da biblioteca C, mesmo com sementes idênticas. As contagens apresentadas foram obtidas em Ubuntu 24.04.5, GCC 13.3.0 e glibc 2.39.
- Os gráficos usam as contagens registradas nos experimentos; as imagens são representações dessas contagens, não capturas da interface do programa.

## Referências

- [Enunciado da atividade](trabalho/daniel/analiseAP01.pdf).
- Box, G. E. P.; Muller, M. E. (1958). [*A Note on the Generation of Random Normal Deviates*](https://doi.org/10.1214/aoms/1177706645).
