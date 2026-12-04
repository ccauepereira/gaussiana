#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

cd -- "$(dirname -- "$0")/.."
destino=${1:-../../build/fase3}
mkdir -p -- "$destino"
temporario=$(mktemp -d -- "$destino/.fase3.XXXXXX")
limpar_temporario() {
    local arquivo
    for arquivo in "$temporario"/*; do
        if [[ -f "$arquivo" ]]; then
            rm -- "$arquivo"
        fi
    done
    rmdir -- "$temporario"
}
trap limpar_temporario EXIT

flags=(-std=c11 -Wall -Wextra -Wpedantic -Wconversion -Werror -O2)
cc "${flags[@]}" -Iprojeto_corrigido experimentos/geradores.c projeto_corrigido/histograma.c \
    -lm -o "$temporario/experimento"

frequencias="$temporario/frequencias_fase3.csv"
estatisticas="$temporario/estatisticas_fase3.csv"
terminal="$temporario/resultados_fase3.txt"
printf '%s\n' 'gerador,semente,n,classes,classe,limite_inferior,limite_superior,frequencia_absoluta,frequencia_relativa,probabilidade_modelo,rand_max' > "$frequencias"
printf '%s\n' 'gerador,semente,n,rand_max,minimo,maximo,zeros,ocorrencias_rand_max,media,variancia_n_menos_1,desvio_padrao,variacao_total_10,variacao_total_20' > "$estatisticas"

{
    printf 'Fase 3 | Ambiente experimental dos dois CSVs\n'
    cc --version
    if [[ -r /etc/os-release ]]; then
        sed -n 's/^PRETTY_NAME=//p' /etc/os-release
    fi
    uname -smr
    getconf GNU_LIBC_VERSION 2>/dev/null || true
    printf 'Comando: cc'
    printf ' %s' "${flags[@]}"
    printf ' -Iprojeto_corrigido experimentos/geradores.c projeto_corrigido/histograma.c -lm -o experimento\n'
    printf 'LC_ALL=C | Um processo por gerador e semente | Uma sequencia por processo\n'
    printf 'CSV: limites inclusivos, frequencias relativas e variacao total em fracoes.\n'
    printf 'Modelos: uniforme discreto, soma de uniformes continuas e normal saturada.\n'

    for gerador in rand soma12 randn; do
        for semente in 12345 2026 314159; do
            "$temporario/experimento" "$gerador" "$semente" "$frequencias" "$estatisticas"
        done
    done

    awk -F, '
        FNR == 1 { next }
        FILENAME == ARGV[1] && $3 == 1000000 {
            g = $1
            n = $3
            anterior = total[g]
            total[g] += n
            delta = $9 - media[g]
            media[g] += delta * n / total[g]
            m2[g] += (n - 1) * $10 + delta * delta * anterior * n / total[g]
            zeros[g] += $7
            maximos[g] += $8
        }
        FILENAME == ARGV[2] && $3 == 1000000 && $4 == 10 {
            contagem[$1, $5] += $8
        }
        END {
            print "\nExperimento E | Tres sementes, 1000000 por semente, reunidas por gerador"
            split("rand soma12 randn", nomes, " ")
            for (i = 1; i <= 3; i++) {
                g = nomes[i]
                printf "%s | n=%d | media=%.3f | desvio(n-1)=%.3f | zeros=%d | ocorrencias_RAND_MAX=%d\n", \
                       g, total[g], media[g], sqrt(m2[g] / (total[g] - 1)), zeros[g], maximos[g]
                printf "Contagens (10 classes):"
                for (j = 1; j <= 10; j++)
                    printf " %d", contagem[g, j]
                printf "\n"
            }
        }
    ' "$estatisticas" "$frequencias"
} > "$terminal"

mv -- "$frequencias" "$estatisticas" "$terminal" "$destino/"
printf 'Resultados da Fase 3 em %s\n' "$destino"
