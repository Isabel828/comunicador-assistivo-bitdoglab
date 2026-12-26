"""Registra os pedidos feitos no comunicador, com data e hora, em um arquivo CSV.

Uso:
    python painel/coletar.py                  # detecta a placa automaticamente
    python painel/coletar.py --porta COM3
    python painel/coletar.py --simular        # gera uma semana de dados de demonstração
"""
from __future__ import annotations

import argparse
import csv
import sys
from datetime import datetime
from pathlib import Path

from leitura import CAMPOS, encontrar_porta, interpretar_linha, linhas_da_serial, simular_dias

PASTA_DADOS = Path(__file__).resolve().parent.parent / "dados"
ARQUIVO_PADRAO = PASTA_DADOS / "pedidos.csv"


def abrir_registro(caminho: Path):
    novo = not caminho.exists() or caminho.stat().st_size == 0
    arquivo = open(caminho, "a", newline="", encoding="utf-8")
    escritor = csv.DictWriter(arquivo, fieldnames=CAMPOS, delimiter=";")
    if novo:
        escritor.writeheader()
    return arquivo, escritor


def main() -> int:
    parser = argparse.ArgumentParser(description="Registra os pedidos do Comunicador Assistivo")
    parser.add_argument("--porta", help="Porta serial da placa (ex.: COM3)")
    parser.add_argument("--saida", type=Path, default=ARQUIVO_PADRAO, help="Arquivo CSV de registro")
    parser.add_argument("--simular", action="store_true", help="Gera uma semana de dados simulados")
    args = parser.parse_args()

    PASTA_DADOS.mkdir(exist_ok=True)

    if args.simular:
        registros = simular_dias()
        with open(args.saida, "w", newline="", encoding="utf-8") as arquivo:
            escritor = csv.DictWriter(arquivo, fieldnames=CAMPOS, delimiter=";")
            escritor.writeheader()
            escritor.writerows(registros)
        print(f"{len(registros)} pedidos simulados salvos em {args.saida}")
        return 0

    porta = args.porta or encontrar_porta()
    if not porta:
        print("Placa não encontrada. Conecte a BitDogLab pela USB ou informe --porta.")
        return 1

    print(f"Registrando pedidos da placa em {porta}. Pressione Ctrl+C para encerrar.")
    arquivo, escritor = abrir_registro(args.saida)
    total = 0
    try:
        for linha in linhas_da_serial(porta):
            if linha.startswith("EVENTO;"):
                print(linha.strip())
                continue
            pedido = interpretar_linha(linha)
            if pedido is None:
                continue
            agora = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            escritor.writerow({"data_hora": agora, "numero": pedido.numero, "codigo": pedido.codigo,
                               "pedido": pedido.nome, "prioridade": pedido.prioridade,
                               "entrega": pedido.entrega})
            arquivo.flush()
            total += 1
            situacao = "cuidador avisado" if pedido.entrega == "OK" else "SEM notificação no celular"
            print(f"{agora}  {pedido.nome:18s} {situacao}")
    except KeyboardInterrupt:
        pass
    finally:
        arquivo.close()
    print(f"{total} pedidos registrados em {args.saida}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
