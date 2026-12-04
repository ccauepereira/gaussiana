"""Exercita a interface pública do programa corrigido."""

import re
from ctypes import c_size_t, sizeof
import subprocess
import sys
from pathlib import Path


executavel = Path(sys.argv[1]).resolve()


def executar(*args):
    return subprocess.run([str(executavel), *args], capture_output=True, text=True)


def conferir_saida(n, op, semente=()):
    resultado = executar(str(n), str(op), *semente)
    assert resultado.returncode == 0, resultado.stderr
    assert f"Amostras: {n} | Classes: 10 | Intervalo: [0, 9]" in resultado.stdout
    linhas = re.findall(r"^\s*(\d+)\s+\[\s*(\d+),\s*(\d+)\]\s+(\d+)\s+[\d.]+% \| *(\**)$",
                        resultado.stdout, re.M)
    assert len(linhas) == 10
    contagens = [int(linha[3]) for linha in linhas]
    assert sum(contagens) == n
    for j, (classe, a, b, f, barra) in enumerate(linhas):
        assert (int(classe), int(a), int(b)) == (j + 1, j, j)
        assert len(barra) == 60 * int(f) // max(contagens)
    ocupadas = [j for j, f in enumerate(contagens) if f]
    nome = "maximo" if op == 0 else "minimo"
    esperado = max(ocupadas) if op == 0 else min(ocupadas)
    assert resultado.stdout.endswith(f"Valor: {esperado} ({nome})\n")
    return resultado.stdout


invalidos = [
    ((), "Uso:"),
    (("3", "0", "1", "extra"), "Uso:"),
    (("0", "0"), "Tamanho"),
    (("-1", "0"), "Tamanho"),
    (("3abc", "0"), "Tamanho"),
    (("", "0"), "Tamanho"),
    (("9" * 30, "0"), "Tamanho"),
    ((str(2 ** (8 * sizeof(c_size_t)) - 1), "0"), "Tamanho"),
    (("3", "2"), "Operacao"),
    (("3", "-1"), "Operacao"),
    (("3", "a"), "Operacao"),
    (("3", "0", "-1"), "Semente"),
    (("3", "0", "1x"), "Semente"),
    (("3", "0", "9" * 30), "Semente"),
]
for argumentos, mensagem in invalidos:
    resultado = executar(*argumentos)
    assert resultado.returncode == 1 and mensagem in resultado.stderr, (argumentos, resultado)
    assert not resultado.stdout

conferir_saida(1, 1)
conferir_saida(10000, 1, ("12345",))
primeira = conferir_saida(100000, 0, ("12345",))
assert primeira == conferir_saida(100000, 0, ("12345",))
print(f"OK interface: {len(invalidos)} entradas rejeitadas; 4 execucoes validas; semente reproduzivel")
