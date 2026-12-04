# O Sino que Desaparece

**Auditoria experimental de um programa em C com gerador gaussiano** — IFCE Campus Maracanaú · Laboratório de Programação · AP03 (trabalho individual).

O programa fornecido em aula usa `randn()` para gerar números com distribuição aproximadamente normal, mas o vetor preenchido **não** apresenta o sino esperado. A causa está na transformação `Y % 10`. Este repositório mostra o diagnóstico, a correção (dez faixas ordenadas) e a verificação com histogramas, testes e comparação pareada.

![Evolução dos histogramas original e corrigido, com os mesmos valores gerados em C](trabalho/GPT/resultados/animacoes/sino_desaparece.gif)

*Semente `12345`, de 20 a 100.000 amostras (225 estados observados). As barras são frequências reais; as linhas são referências teóricas. Nenhuma contagem foi interpolada.*

**Links rápidos:** [Enunciado](trabalho/daniel/analiseAP01.pdf) · [Código original](trabalho/daniel/f5.c) · [Programa corrigido](trabalho/GPT/projeto_corrigido/corrigido.c) · [Dados](trabalho/GPT/resultados/) · [Painel dos quatro histogramas (PDF)](trabalho/GPT/resultados/graficos/painel_quatro_histogramas.pdf)

---

## 1. O problema

O `main` passa o gerador por **ponteiro de função**:

```c
preencherVetor(px, 0, n, 0, 10, randn);
```

Mas a função que preenche o vetor armazena:

```c
*(p + k) = i + fg() % q;
```

Com `i = 0`, `q = 10` e `fg = randn`, o valor guardado é `D = Y % 10`, e não o valor `Y` retornado pelo gerador. Números distantes na escala (`13`, `103`, `1003`) recebem o mesmo rótulo (`3`).

```mermaid
flowchart LR
    A["randn() → valor Y"] --> B{"Armazenamento"}
    B -->|Original| C["Y % 10"]
    B -->|Corrigido| D["classe(Y)"]
    C --> E["Restos quase uniformes"]
    D --> F["Concentração central preservada"]
```

**Correção:** o gerador não muda. Em vez do resto da divisão, o vetor guarda o índice (`0` a `9`) da faixa em que `Y` caiu, entre dez intervalos contíguos de `[0, RAND_MAX]`.

---

## 2. Resultados

Os quatro histogramas vêm de contagens produzidas por programas em C, com dez classes e semente `12345`.

| Controle uniforme — `rand()` | Controle em sino — `soma12()` |
|:---:|:---:|
| ![rand: frequências aproximadamente uniformes](trabalho/GPT/resultados/graficos/histograma_rand.png) | ![soma12: concentração central](trabalho/GPT/resultados/graficos/histograma_soma12.png) |
| `n = 10.000` | `n = 10.000` |

| Programa original — `Y % 10` | Programa corrigido — `classe(Y)` |
|:---:|:---:|
| ![original: quase uniforme](trabalho/GPT/resultados/graficos/histograma_original.png) | ![corrigido: perfil de sino](trabalho/GPT/resultados/graficos/histograma_corrigido.png) |
| `n = 100.000` | `n = 100.000` |

Barras: frequências relativas observadas. Linhas: probabilidades teóricas por classe (somente a linha é suavizada, nunca as contagens).

**Por que `soma12()` dá um sino?** Ela calcula a média de 12 uniformes em [0, 1]. Pelo Teorema Central do Limite, somas de variáveis independentes tendem a uma normal. O desvio-padrão da média é 1/12 ≈ 0,083, menor que a largura da classe (0,1): o sino é estreito, concentrado nas classes 4 e 5 e sem caudas, pois os valores ficam em [0, 1].

### Histograma no terminal

Saída da função de histograma em C (`make histogramas`), com a maior barra limitada a 60 asteriscos:

```text
<!-- COLE AQUI a saída real de `make histogramas` (original e corrigido) -->
```

### Comparação pareada

As duas versões foram avaliadas sobre os **mesmos 100.000 retornos** de `randn()`; a única diferença é a transformação aplicada antes do agrupamento.

| Indicador (`n = 100.000`) | Original | Corrigido |
|---|---:|---:|
| Frequência nas classes 4 e 5 | 19,8% | **45,0%** |
| Distância à normal agrupada¹ | 37,2% | **0,45%** |
| Amostras contabilizadas | 100.000 | 100.000 |

¹ Distância de variação total para a referência das dez faixas ordenadas. No original, os rótulos `0–9` são restos; no corrigido, são as faixas de origem. A métrica mede fidelidade ao perfil pretendido, não a qualidade geral do gerador.

A correção também foi conferida em **3 milhões de valores** (três sementes): a contagem corrigida coincidiu com a classificação direta dos números gerados. Dados em [`frequencias_fase5.csv`](trabalho/GPT/resultados/frequencias_fase5.csv) e registro em [`regressao_fase5.txt`](trabalho/GPT/resultados/evidencias/regressao_fase5.txt).

---

## 3. Por que o módulo destrói o sino?

O módulo soma a probabilidade de todos os inteiros que dão o mesmo resto:

```math
P(D=d) = \sum_{y \,:\, y \bmod 10 = d} P(Y=y), \qquad 0 \le y \le M
```

em que `M = RAND_MAX`.

Como cada resto reúne valores do centro e das caudas, a concentração central desaparece e o histograma fica **aproximadamente** (não exatamente) uniforme. A saturação do gerador nas extremidades deixa pequenos desvios, sobretudo nos restos `0` e `7` (note que `RAND_MAX % 10 = 7`). Detalhes em [`analise_estatistica_fase6.txt`](trabalho/GPT/resultados/evidencias/analise_estatistica_fase6.txt).

![Exemplos reais de um mesmo valor com resto e classe diferentes](trabalho/GPT/resultados/animacoes/transformacao_modulo.gif)

*Dez retornos reais, escolhidos como a primeira ocorrência de cada faixa corrigida; servem para explicar o mapeamento, não para estimar frequências.*

---

## 4. Como executar

**Requisitos:** GCC, GNU Make, Bash e Python 3 (`numpy`, `matplotlib`, `Pillow` só para as figuras). O código usa C11; o original compila com GNU11 por causa de `M_PI`, e a ligação usa `-lm`.

Na raiz do repositório:

```bash
make                 # compila os programas
make teste           # verifica histograma, vetor e interface
make histogramas     # mostra os quatro histogramas no terminal
make dados-animacao  # reproduz e valida os 225 estados cumulativos
```

Solução corrigida:

```bash
make corrigido N=100000 OP=0 SEMENTE=12345
```

`N` é o tamanho do vetor; `OP=0` pede o maior valor e `OP=1`, o menor. Outros alvos: `make original`, `make experimentos` e `make limpar` (remove só os binários). Ver o [`Makefile`](Makefile).

**Figuras e GIFs** (os scripts só leem os CSVs; geração e classificação são feitas em C):

```bash
python3 trabalho/GPT/visualizacao/graficos.py
python3 trabalho/GPT/visualizacao/animacao.py
```

Saídas em `trabalho/GPT/resultados/graficos/` (PNG e PDF) e `trabalho/GPT/resultados/animacoes/` (GIF). Os CSVs [`dados_animacao.csv`](trabalho/GPT/resultados/dados_animacao.csv) e [`exemplos_transformacao.csv`](trabalho/GPT/resultados/exemplos_transformacao.csv) guardam os dados observados.

---

## 5. Estrutura do repositório

```text
trabalho/
├── daniel/                 # Enunciado e programa original (preservados)
│   ├── analiseAP01.pdf
│   └── f5.c
└── GPT/
    ├── projeto_corrigido/  # Solução, funções de vetor e histograma em C
    ├── experimentos/       # Geradores, comparação e exportação de dados
    ├── testes/             # Testes em C e validadores
    ├── visualizacao/       # Scripts Python (gráficos e animações)
    └── resultados/
        ├── graficos/       # Figuras PNG e PDF
        ├── animacoes/      # GIFs
        ├── evidencias/     # Registros de testes e análises
        └── *.csv           # Dados observados
```

Os números refletem o ambiente de teste (Ubuntu 24.04.5, GCC 13.3.0, glibc 2.39); outras implementações de `rand()` podem gerar sequências diferentes para a mesma semente.

---

## 6. Uso de IA

Claude Code (origem do `randn()` apresentado em aula), ChatGPT (planejamento e análise) e Codex (código, testes e exportação de dados). Todo o código foi revisado e verificado pelo autor.

## Referências

- Enunciado: [Auditoria da função `randn()`](trabalho/daniel/analiseAP01.pdf), IFCE, 2026.
- Box, G. E. P.; Muller, M. E. (1958). [*A Note on the Generation of Random Normal Deviates*](https://doi.org/10.1214/aoms/1177706645).
