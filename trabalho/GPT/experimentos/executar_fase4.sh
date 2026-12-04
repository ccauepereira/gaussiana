#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

cd -- "$(dirname -- "$0")/.."
destino=${1:-../../build/fase4}
mkdir -p -- "$destino"
pasta=$(mktemp -d -- "$destino/.fase4.XXXXXX")
limpar() {
    local arquivo
    for arquivo in "$pasta"/*; do
        if [[ -f "$arquivo" ]]; then
            rm -- "$arquivo"
        fi
    done
    rmdir -- "$pasta"
}
trap limpar EXIT

preservados=(../daniel/f5.c ../daniel/analiseAP01.pdf
             projeto_corrigido/histograma.c projeto_corrigido/histograma.h
             testes/teste_histograma.c experimentos/geradores.c experimentos/executar_fase3.sh
             resultados/frequencias_fase3.csv resultados/estatisticas_fase3.csv
             resultados/evidencias/resultados_fase3.txt)
hashes=$(sha256sum "${preservados[@]}")
flags=(-std=c11 -Wall -Wextra -Wpedantic -Wconversion -Werror -O2)
cc -std=gnu11 -O2 ../daniel/f5.c -lm -o "$pasta/f5"
cc -std=gnu11 -O2 -Dmain=main_f5 -c ../daniel/f5.c -o "$pasta/f5_funcoes.o"
cc "${flags[@]}" -Iprojeto_corrigido experimentos/modulo.c projeto_corrigido/histograma.c \
    "$pasta/f5_funcoes.o" -lm -o "$pasta/auditoria"

original="$pasta/original_fase4.txt"
{
    printf 'Execucao direta de f5.c | semente do relogio, enderecos da execucao\n'
    printf 'Comando de compilacao: cc -std=gnu11 -O2 ../daniel/f5.c -lm -o f5\n'
    printf '\n$ ./f5 12 0\n'
    "$pasta/f5" 12 0
    printf '\n$ ./f5 15 1\n'
    "$pasta/f5" 15 1
} > "$original"

csv="$pasta/frequencias_fase4.csv"
terminal="$pasta/resultados_fase4.txt"
printf '%s\n' 'experimento,gerador,transformacao,semente,n,rand_max,classes,classe,limite_inferior,limite_superior,frequencia_absoluta,frequencia_relativa,referencia,probabilidade_referencia,variacao_total,iguais_zero,iguais_rand_max,saturados_baixo,saturados_alto' > "$csv"
{
    printf 'Programa auxiliar | randn e preencherVetor originais\n'
    cc --version
    if [[ -r /etc/os-release ]]; then
        sed -n 's/^PRETTY_NAME=//p' /etc/os-release
    fi
    uname -smr
    getconf GNU_LIBC_VERSION 2>/dev/null || true
    printf 'cc -std=gnu11 -O2 -Dmain=main_f5 -c ../daniel/f5.c -o f5_funcoes.o\n'
    printf 'cc'
    printf ' %s' "${flags[@]}"
    printf ' -Iprojeto_corrigido experimentos/modulo.c projeto_corrigido/histograma.c f5_funcoes.o -lm -o auditoria\n'
    printf 'LC_ALL=C | Um processo por semente | CSV em fracoes e limites inclusivos\n'
    printf 'SHA-256 dos arquivos anteriores:\n%s\n' "$hashes"
    for semente in 12345 2026 314159; do
        printf '\n$ ./auditoria %s frequencias_fase4.csv\n' "$semente"
        "$pasta/auditoria" "$semente" "$csv"
    done
} > "$terminal"

python3 -E testes/validar_fase4.py "$pasta" | tee -a "$terminal"
[[ $(sha256sum "${preservados[@]}") == "$hashes" ]]
mv -- "$original" "$csv" "$terminal" "$destino/"

awk '
    /^Etapa:/ {
        mostrar = ($0 ~ /Semente: 12345 \| n: 100000 \|/ ||
                   $0 ~ /depois .*Semente: 12345 \| n: (10000|1000000) \|/)
        if (mostrar) print ""
    }
    mostrar { print }
    /^TV vs\./ { mostrar = 0 }
' "$destino/resultados_fase4.txt"
