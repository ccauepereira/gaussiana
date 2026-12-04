"""Confere a evidência exportada e resume os restos agregados."""

import csv
import math
import re
import sys
from collections import defaultdict
from pathlib import Path
from statistics import mean


SEMENTES = (12345, 2026, 314159)
MARCOS = (100, 1000, 10000, 100000, 1000000)
CONTADORES = ("iguais_zero", "iguais_rand_max", "saturados_baixo", "saturados_alto")
INICIO = re.compile(
    r"^Etapa: (\w+) \| Semente: (\d+) \| n: (\d+) \| Transformacao: (\w+)$", re.M
)
LINHA = re.compile(
    r"^ *([0-9]+) +\[ *([0-9]+), *([0-9]+)\] +(\d+) +([0-9.]+)% \| *(\**)$", re.M
)


def ler_csv(caminho):
    with caminho.open(newline="", encoding="utf-8") as arquivo:
        return list(csv.DictReader(arquivo))


def validar_original(pasta):
    texto = (pasta / "original_fase4.txt").read_text(encoding="utf-8")
    blocos = re.findall(r"^\$ ./f5 (\d+) (\d+)\n(.*?)(?=^\$|\Z)", texto, re.M | re.S)
    assert [(n, op) for n, op, _ in blocos] == [("12", "0"), ("15", "1")]
    for n, op, bloco in blocos:
        valores = [int(v) for v in re.findall(r"^\[[^\]]+\] (\d+)$", bloco, re.M)]
        assert len(valores) == int(n) and all(0 <= v <= 9 for v in valores)
        extremo = max(valores) if op == "0" else min(valores)
        assert re.search(r"^Valor: (\d+)$", bloco, re.M).group(1) == str(extremo)


def verificar_resultados(pasta):
    grupos = defaultdict(list)
    for r in ler_csv(pasta / "frequencias_fase4.csv"):
        grupos[r["experimento"], int(r["semente"]), int(r["n"])].append(r)
    assert set(grupos) == {(e, s, n) for e in ("antes", "depois")
                           for s in SEMENTES for n in MARCOS}
    arquivo_historico = Path(__file__).resolve().parents[1] / "resultados"
    fase3 = {(int(r["semente"]), int(r["n"]), int(r["classe"])): r for r in
             ler_csv(arquivo_historico / "frequencias_fase3.csv")
             if r["gerador"] == "randn" and r["classes"] == "10"}
    extremos_fase3 = {(int(r["semente"]), int(r["n"])): r for r in
                      ler_csv(arquivo_historico / "estatisticas_fase3.csv")
                      if r["gerador"] == "randn"}
    texto = (pasta / "resultados_fase4.txt").read_text(encoding="utf-8")
    blocos = list(INICIO.finditer(texto))
    vistos = set()
    for i, bloco in enumerate(blocos):
        etapa, semente, n, transformacao = bloco.groups()
        chave = etapa, int(semente), int(n)
        assert chave not in vistos
        vistos.add(chave)
        fim = blocos[i + 1].start() if i + 1 < len(blocos) else len(texto)
        conferir_bloco(chave, transformacao, grupos[chave],
                       texto[bloco.end():fim], fase3, extremos_fase3)
    assert vistos == grupos.keys()
    assert [int(s) for s in re.findall(r"^Semente (\d+) \| 1000000 pares verificados", texto, re.M)] == list(SEMENTES)
    return grupos


def conferir_bloco(chave, transformacao, linhas, texto, fase3, extremos_fase3):
    etapa, semente, n = chave
    exibidas = LINHA.findall(texto)
    assert len(linhas) == len(exibidas) == 10
    frequencias = [int(r["frequencia_absoluta"]) for r in linhas]
    assert sum(frequencias) == n
    assert math.isclose(sum(float(r["frequencia_relativa"]) for r in linhas), 1, abs_tol=1e-14)
    assert math.isclose(sum(float(r["probabilidade_referencia"]) for r in linhas), 1, abs_tol=1e-14)
    tv = sum(abs(f / n - float(r["probabilidade_referencia"]))
             for f, r in zip(frequencias, linhas)) / 2
    meta = re.search(r"^TV vs. (\w+): ([0-9.]+)% \| Y=0: (\d+) \| Y=RAND_MAX: (\d+)"
                     r" \| saturados abaixo: (\d+) \| acima: (\d+)$", texto, re.M)
    ref, tv_exibida, *extremos = meta.groups()
    assert abs(float(tv_exibida) - 100 * tv) <= 5.01e-9
    assert f"Amostras: {n} | Classes: 10" in texto
    assert [sum(int(r[campo]) for r in linhas) for campo in CONTADORES] == list(map(int, extremos))
    anterior = extremos_fase3[semente, n]
    assert extremos[:2] == [anterior["zeros"], anterior["ocorrencias_rand_max"]]

    maximo = int(linhas[0]["rand_max"])
    classe_maximo = 9 if etapa == "antes" else maximo % 10
    assert int(extremos[2]) <= int(extremos[0])
    assert int(extremos[3]) <= int(extremos[1])
    for j, (r, linha, f) in enumerate(zip(linhas, exibidas, frequencias)):
        indice, inferior, superior, contagem, percentual, barra = linha
        campos = ("classe", "limite_inferior", "limite_superior", "frequencia_absoluta")
        assert (indice, inferior, superior, contagem) == tuple(r[c] for c in campos)
        assert int(indice) == j + 1 and r["classes"] == "10" and int(r["rand_max"]) == maximo
        assert r["transformacao"] == transformacao and r["referencia"] == ref and r["gerador"] == "randn"
        assert int(r["iguais_zero"]) <= f and int(r["iguais_rand_max"]) <= f
        assert not int(r["saturados_baixo"]) or j == 0
        assert not int(r["saturados_alto"]) or j == classe_maximo
        assert len(barra) == 60 * f // max(frequencias)
        assert abs(float(percentual) - 100 * f / n) <= 0.005001
        assert math.isclose(float(r["frequencia_relativa"]), f / n, abs_tol=1e-16)
        assert math.isclose(float(r["variacao_total"]), tv, abs_tol=1e-14)
        if etapa == "antes":
            anterior = fase3[semente, n, j + 1]
            assert transformacao == "identidade" and ref == "normal_saturada_discretizada"
            assert all(r[c] == anterior[c] for c in campos)
            assert math.isclose(float(r["probabilidade_referencia"]),
                                float(anterior["probabilidade_modelo"]), abs_tol=1e-16)
        else:
            assert transformacao == "modulo_10" and ref == "uniforme_10"
            assert int(inferior) == int(superior) == j and float(r["probabilidade_referencia"]) == 0.1


def resumir(grupos):
    print("\nCalculos posteriores | a partir do CSV validado")
    print("n | TV media antes vs. normal saturada | TV media depois vs. uniforme")
    for n in MARCOS:
        distancias = [mean(float(grupos[e, s, n][0]["variacao_total"]) for s in SEMENTES)
                      for e in ("antes", "depois")]
        print(f"{n} | {100 * distancias[0]:.6f}% | {100 * distancias[1]:.6f}%")

    n = MARCOS[-1]
    total = n * len(SEMENTES)
    por_resto = [[grupos["depois", s, n][j] for s in SEMENTES] for j in range(10)]
    saturados_por_resto = [sum(int(r[c]) for r in linhas for c in CONTADORES[2:])
                           for linhas in por_resto]
    sem_saturacao = total - sum(saturados_por_resto)
    erro_padrao = math.sqrt(0.1 * 0.9 / total)
    print(f"Restos agrupados | n={total} | sem saturacao={sem_saturacao}")
    print("resto | contagem | intervalo entre sementes (%) | proporcao (%) | clip | sem clip (%) | z nominal vs. 10%")
    for j, linhas in enumerate(por_resto):
        f = [int(r["frequencia_absoluta"]) for r in linhas]
        p = sum(f) / total
        clips = saturados_por_resto[j]
        print(f"{j} | {sum(f)} | {100 * min(f) / n:.4f} a {100 * max(f) / n:.4f} | "
              f"{100 * p:.5f} | {clips} | {100 * (sum(f) - clips) / sem_saturacao:.5f} | "
              f"{(p - 0.1) / erro_padrao:+.2f}")


if __name__ == "__main__":
    pasta = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    validar_original(pasta)
    dados = verificar_resultados(pasta)
    print("\nValidados: 2 execucoes diretas, 30 histogramas, 300 linhas CSV e 150 classes antes iguais a Fase 3.")
    resumir(dados)
