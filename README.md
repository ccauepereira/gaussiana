[README.md](https://github.com/user-attachments/files/35873446/README.md)
# O Sino que Desaparece

**Auditoria experimental de um programa em C com gerador gaussiano.**

O programa fornecido em aula utiliza `randn()` para gerar números com distribuição aproximadamente normal, mas o vetor preenchido não apresenta o sino esperado. A investigação identifica a causa na transformação `Y % 10` e demonstra uma correção baseada em dez faixas ordenadas, com histogramas, testes e comparações pareadas.

![Evolução dos histogramas original e corrigido, utilizando os mesmos valores gerados em C](trabalho/GPT/resultados/animacoes/sino_desaparece.gif)

*Comparação cumulativa com semente `12345`: 225 estados observados, de 20 a 100.000 amostras. As barras mostram frequências reais; as linhas são referências teóricas. Nenhuma contagem foi interpolada.*

[Enunciado](trabalho/daniel/analiseAP01.pdf) · [Código original](trabalho/daniel/f5.c) · [Programa corrigido](trabalho/GPT/projeto_corrigido/corrigido.c) · [Dados experimentais](trabalho/GPT/resultados/) · [Painel vetorial dos quatro histogramas](trabalho/GPT/resultados/graficos/painel_quatro_histogramas.pdf)

## O problema

A atividade de Laboratório de Programação propõe verificar a saída de um programa que recebe um gerador por **ponteiro de função**. O `main` chama:

```c
preencherVetor(px, 0, n, 0, 10, randn);
```

Porém, a função que preenche o vetor armazena:

```c
*(p + k) = i + fg() % q;
```

Para `i = 0`, `q = 10` e `fg = randn`, o valor armazenado é `D = Y % 10`, e não o retorno completo `Y` do gerador. Assim, números afastados na escala, como `13`, `103` e `1003`, passam a ter o mesmo rótulo `3`.

```mermaid
flowchart LR
    A["randn() → valor Y"] --> B{"Armazenamento"}
    B -->|Original| C["Y % 10"]
    B -->|Corrigido| D["classe(Y)"]
    C --> E["Restos quase uniformes"]
    D --> F["Concentração central preservada"]
```

A correção **não altera o princípio do gerador gaussiano**. Em vez de agrupar números pelo resto da divisão, ela identifica em qual dos dez intervalos contíguos de `[0, RAND_MAX]` o valor caiu. O vetor armazena o índice da faixa, de `0` a `9`.

## Resultados

Os quatro histogramas a seguir correspondem aos experimentos exigidos na atividade. Todos foram obtidos de contagens produzidas por programas em C, com dez classes e semente `12345`.

| Controle uniforme — `rand()` | Controle em sino — `soma12()` |
|:---:|:---:|
| ![Histograma de rand com frequências aproximadamente uniformes](trabalho/GPT/resultados/graficos/histograma_rand.png) | ![Histograma de soma12 com concentração central](trabalho/GPT/resultados/graficos/histograma_soma12.png) |
| `n = 10.000` | `n = 10.000` |

| Programa original — `Y % 10` | Programa corrigido — `classe(Y)` |
|:---:|:---:|
| ![Histograma do programa original quase uniforme](trabalho/GPT/resultados/graficos/histograma_original.png) | ![Histograma corrigido com perfil de sino](trabalho/GPT/resultados/graficos/histograma_corrigido.png) |
| `n = 100.000` | `n = 100.000` |

As **barras** mostram frequências relativas observadas. As **linhas** indicam probabilidades teóricas por classe; quando desenhadas suavemente, apenas a linha de referência é interpolada, nunca as contagens. `rand()` apresenta perfil aproximadamente uniforme; `soma12()` apresenta um sino mais estreito, resultante da média de doze entradas uniformes.

### Comparação pareada

As duas versões foram avaliadas sobre os **mesmos 100.000 retornos** de `randn()`. A única diferença na comparação é a transformação aplicada a cada valor antes do agrupamento.

| Indicador (`n = 100.000`) | Original | Corrigido |
|---|---:|---:|
| Frequência nas classes 4 e 5 | 19,834% | **45,021%** |
| Distância à normal agrupada¹ | 37,1591% | **0,4547%** |
| Amostras contabilizadas | 100.000 | 100.000 |

¹ Distância de variação total para a **referência das dez faixas ordenadas**. Na coluna original, os rótulos `0–9` são restos; na corrigida, representam as faixas de origem. Essa métrica mede fidelidade ao perfil de saída pretendido, não a qualidade geral do gerador.

A correção foi verificada também por comparação pareada de **3 milhões de valores**, distribuídos entre três sementes. Em cada caso, a contagem corrigida coincidiu com a classificação direta dos números gerados. Os dados estão em [`frequencias_fase5.csv`](trabalho/GPT/resultados/frequencias_fase5.csv), com registro de [regressão](trabalho/GPT/resultados/evidencias/regressao_fase5.txt).

## Por que o módulo modifica a distribuição?

O módulo soma a probabilidade de diversos números inteiros que produzem o mesmo resto:

$$
P(D=d)=\sum_{\substack{0\le y\le M\\y\bmod 10=d}}P(Y=y),\qquad M=\texttt{RAND\_MAX}.
$$

Por reunir valores de partes distantes da escala, a operação reduz a visibilidade da concentração central no histograma dos restos. O resultado é **aproximadamente**, mas não exatamente, uniforme: a saturação do gerador nas extremidades deixa pequenos rastros, especialmente nos restos `0` e `7` no ambiente analisado. A análise está documentada em [`analise_estatistica_fase6.txt`](trabalho/GPT/resultados/evidencias/analise_estatistica_fase6.txt).

![Exemplos reais de como um mesmo valor recebe resto e classe diferentes](trabalho/GPT/resultados/animacoes/transformacao_modulo.gif)

*Os dez exemplos são retornos efetivamente observados, selecionados como a primeira ocorrência de cada faixa corrigida; servem para explicar o mapeamento, não para estimar frequências.*

## Executar e reproduzir

**Requisitos:** GCC, GNU Make, Bash e Python 3. O código principal usa C11; o arquivo original é compilado com GNU11 por causa de `M_PI`. A ligação utiliza a biblioteca matemática (`-lm`). Execute na raiz do repositório:

```bash
make                 # Compila os programas
make teste           # Verifica histograma, vetor e interface
make histogramas     # Exibe os quatro histogramas no terminal
make dados-animacao  # Reproduz e valida os 225 estados cumulativos
```

Para executar a solução diretamente:

```bash
make corrigido N=100000 OP=0 SEMENTE=12345
```

`N` é o tamanho do vetor; `OP=0` solicita o maior valor e `OP=1`, o menor. Outros alvos incluem `make original`, `make experimentos` e `make limpar` (remove somente os binários de compilação). Veja as regras no [`Makefile`](Makefile).

### Reproduzir as figuras e os GIFs

Os scripts de visualização **apenas leem os CSVs**; a geração e classificação dos números são feitas em C. Com `numpy`, `matplotlib` e `Pillow` instalados:

```bash
python3 trabalho/GPT/visualizacao/graficos.py
python3 trabalho/GPT/visualizacao/animacao.py
```

Os arquivos são gravados em `trabalho/GPT/resultados/graficos/` (PNG e PDF vetorial) e `trabalho/GPT/resultados/animacoes/` (GIF). O CSV [`dados_animacao.csv`](trabalho/GPT/resultados/dados_animacao.csv) contém os 225 estados cumulativos; [`exemplos_transformacao.csv`](trabalho/GPT/resultados/exemplos_transformacao.csv) registra dez valores reais e suas duas classificações.

## Estrutura

```text
trabalho/
├── daniel/                # Enunciado e programa original (preservados)
│   ├── analiseAP01.pdf
│   └── f5.c
└── GPT/
    ├── projeto_corrigido/  # Solução, funções de vetor e histograma em C
    ├── experimentos/       # Geradores, comparação e exportação de dados
    ├── testes/             # Testes C e validadores
    ├── visualizacao/       # Scripts Python para gráficos e animações
    └── resultados/
        ├── graficos/       # Figuras PNG e PDF
        ├── animacoes/      # GIFs experimentais
        ├── evidencias/     # Registros de testes e análises
        └── *.csv           # Dados observados
```

O código fornecido pelo professor foi mantido separado da solução. As saídas numéricas refletem o ambiente utilizado nos testes (Ubuntu 24.04.5, GCC 13.3.0 e glibc 2.39); outras implementações de `rand()` podem produzir sequências diferentes para a mesma semente.

## Referências

- [Enunciado — Auditoria da função `randn()`](trabalho/daniel/analiseAP01.pdf), IFCE, 2026.
- Box, G. E. P.; Muller, M. E. (1958). [*A Note on the Generation of Random Normal Deviates*](https://doi.org/10.1214/aoms/1177706645).
