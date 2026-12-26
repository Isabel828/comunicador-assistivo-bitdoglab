"""Indicadores calculados a partir do registro de pedidos."""
from __future__ import annotations

import pandas as pd

PERIODOS = [(0, 6, "Madrugada"), (6, 12, "Manhã"), (12, 18, "Tarde"), (18, 24, "Noite")]


def carregar(caminho) -> pd.DataFrame:
    df = pd.read_csv(caminho, sep=";", parse_dates=["data_hora"])
    if not df.empty:
        df["hora"] = df["data_hora"].dt.hour
        df["data"] = df["data_hora"].dt.date
        df["periodo"] = df["hora"].apply(periodo_do_dia)
    return df


def periodo_do_dia(hora: int) -> str:
    for inicio, fim, nome in PERIODOS:
        if inicio <= hora < fim:
            return nome
    return "Noite"


def resumo(df: pd.DataFrame) -> dict:
    if df.empty:
        return {"total": 0, "por_dia": 0.0, "urgentes": 0, "taxa_entrega": 0.0,
                "mais_frequente": None, "periodo_mais_movimentado": None, "dias": 0}
    dias = df["data"].nunique()
    return {
        "total": int(len(df)),
        "dias": int(dias),
        "por_dia": round(len(df) / dias, 1),
        "urgentes": int((df["codigo"] == "URGENTE").sum()),
        "taxa_entrega": round(100 * float((df["entrega"] == "OK").mean()), 1),
        "mais_frequente": df["pedido"].value_counts().idxmax(),
        "periodo_mais_movimentado": df["periodo"].value_counts().idxmax(),
    }


def por_pedido(df: pd.DataFrame) -> pd.DataFrame:
    return df["pedido"].value_counts().rename_axis("pedido").reset_index(name="quantidade")


def por_hora(df: pd.DataFrame) -> pd.DataFrame:
    contagem = df.groupby("hora").size().reindex(range(24), fill_value=0)
    return contagem.rename_axis("hora").reset_index(name="quantidade")


def pedidos_noturnos(df: pd.DataFrame) -> pd.DataFrame:
    """Pedidos entre 22h e 6h: indicam necessidade de acompanhamento à noite."""
    return df[(df["hora"] >= 22) | (df["hora"] < 6)]
