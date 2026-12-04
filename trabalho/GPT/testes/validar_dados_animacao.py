"""Valida os prefixos cumulativos e os exemplos exportados pelo programa C."""

import csv
from itertools import groupby
from math import isclose
from pathlib import Path
import sys


HISTORICO = Path(__file__).resolve().parents[1] / "resultados"
MARCOS = (100, 1000, 10000, 100000)
CLASSES = list(range(10))


def ler_csv(caminho):
    with caminho.open(newline="", encoding="utf-8") as arquivo:
        return list(csv.DictReader(arquivo))


def ordenar_estados(linhas):
    estados = {}
    anterior = 0
    maximo = int(linhas[0]["rand_max"])
    for n, grupo in groupby(linhas, key=lambda r: int(r["n"])):
        registros = list(grupo)
        assert anterior < n <= MARCOS[-1], f"Prefixo inválido: {n}"
        assert [int(r["classe"]) for r in registros] == CLASSES, n
        assert all(int(r["semente"]) == 12345 and int(r["rand_max"]) == maximo
                   for r in registros), n
        for coluna, relativa in (("original", "proporcao_original"),
                                 ("corrigido", "proporcao_corrigida")):
            contagens = [int(r[coluna]) for r in registros]
            assert sum(contagens) == n, (n, coluna)
            for c, (linha, contagem) in enumerate(zip(registros, contagens)):
                anterior_classe = int(estados[anterior][c][coluna]) if anterior else 0
                assert contagem >= anterior_classe, (n, c, coluna)
                proporcao = float(linha[relativa])
                assert isclose(proporcao, contagem / n, rel_tol=0, abs_tol=5.1e-13), (n, c, coluna)
        estados[n] = registros
        anterior = n
    assert len(estados) == 225 and anterior == MARCOS[-1]
    assert all(n in estados for n in MARCOS)
    return estados, maximo


def validar_marcos(estados, maximo):
    fase4 = {(r["experimento"], int(r["n"]), int(r["classe"]) - 1): r
             for r in ler_csv(HISTORICO / "frequencias_fase4.csv")
             if r["semente"] == "12345" and int(r["n"]) in MARCOS}
    fase5 = {(int(r["n"]), int(r["classe"])): r
             for r in ler_csv(HISTORICO / "frequencias_fase5.csv")
             if r["semente"] == "12345" and int(r["n"]) in MARCOS}
    for n in MARCOS:
        for c, linha in enumerate(estados[n]):
            for etapa, coluna in (("antes", "corrigido"), ("depois", "original")):
                historico = fase4[etapa, n, c]
                assert int(historico["rand_max"]) == maximo
                assert linha[coluna] == historico["frequencia_absoluta"], (n, c, coluna)
        print(f"Fase 4: os dois histogramas coincidem em n={n}.")
    for n in (10000, 100000):
        for c, linha in enumerate(estados[n]):
            historico = fase5[n, c]
            assert int(historico["rand_max"]) == maximo
            assert all(linha[chave] == historico[chave] for chave in ("original", "corrigido")), (n, c)
        print(f"Fase 5: as vinte contagens coincidem em n={n}.")


def validar_exemplos(linhas, estados, maximo):
    assert [int(r["classe_corrigida"]) for r in linhas] == CLASSES
    assert len({int(r["posicao"]) for r in linhas}) == len(CLASSES)
    base, excedentes = divmod(maximo + 1, len(CLASSES))
    limites = [c * base + min(c, excedentes) for c in range(len(CLASSES) + 1)]
    for c, r in enumerate(linhas):
        posicao, valor, resto = (int(r[chave]) for chave in ("posicao", "y", "resto"))
        assert int(r["semente"]) == 12345 and int(r["rand_max"]) == maximo
        assert 1 <= posicao <= MARCOS[-1]
        assert resto == valor % len(CLASSES) and limites[c] <= valor < limites[c + 1]
        anterior = max((n for n in estados if n < posicao), default=0)
        seguinte = min(n for n in estados if n >= posicao)
        if anterior:
            assert int(estados[anterior][c]["corrigido"]) == 0
        assert int(estados[seguinte][c]["corrigido"]) > 0
        assert int(estados[seguinte][resto]["original"]) > 0


if __name__ == "__main__":
    pasta = Path(sys.argv[1])
    estados, maximo = ordenar_estados(ler_csv(pasta / "dados_animacao.csv"))
    validar_marcos(estados, maximo)
    validar_exemplos(ler_csv(pasta / "exemplos_transformacao.csv"), estados, maximo)
    print("Validados: 225 estados cumulativos, 2250 registros e dez exemplos.")
