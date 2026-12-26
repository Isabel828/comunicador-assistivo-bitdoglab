import sys
from datetime import datetime
from pathlib import Path

import pandas as pd

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from analise import periodo_do_dia, pedidos_noturnos, por_hora, resumo  # noqa: E402
from configurar import gerar_topico  # noqa: E402
from leitura import PEDIDOS, interpretar_linha, simular_dias  # noqa: E402


def test_interpreta_pedido_valido():
    p = interpretar_linha("PEDIDO;3;125000;AGUA;3;OK\n")
    assert (p.numero, p.tempo_ms, p.codigo, p.prioridade, p.entrega) == (3, 125000, "AGUA", 3, "OK")
    assert p.nome == "Água"


def test_ignora_linhas_invalidas():
    assert interpretar_linha("EVENTO;WIFI;CONECTADO") is None
    assert interpretar_linha("# cabeçalho") is None
    assert interpretar_linha("PEDIDO;x;1;AGUA;3;OK") is None
    assert interpretar_linha("PEDIDO;1;1;PIZZA;3;OK") is None
    assert interpretar_linha("PEDIDO;1;1;AGUA;9;OK") is None
    assert interpretar_linha("PEDIDO;1;1;AGUA;3;TALVEZ") is None


def test_lista_de_pedidos_igual_ao_firmware():
    firmware = (Path(__file__).resolve().parents[2] / "firmware" / "src" / "comunicador.c").read_text(encoding="utf-8")
    for codigo in PEDIDOS:
        assert f'{{"{codigo}",' in firmware


def test_periodos_do_dia():
    assert [periodo_do_dia(h) for h in (3, 8, 15, 21)] == ["Madrugada", "Manhã", "Tarde", "Noite"]


def _df(registros):
    df = pd.DataFrame(registros)
    df["data_hora"] = pd.to_datetime(df["data_hora"])
    df["hora"] = df["data_hora"].dt.hour
    df["data"] = df["data_hora"].dt.date
    df["periodo"] = df["hora"].apply(periodo_do_dia)
    return df


def test_resumo():
    registros = [
        {"data_hora": "2026-12-20 08:00:00", "codigo": "AGUA", "pedido": "Água", "prioridade": 3, "entrega": "OK"},
        {"data_hora": "2026-12-20 09:00:00", "codigo": "AGUA", "pedido": "Água", "prioridade": 3, "entrega": "OK"},
        {"data_hora": "2026-12-20 23:30:00", "codigo": "URGENTE", "pedido": "Ajuda urgente", "prioridade": 5, "entrega": "OK"},
        {"data_hora": "2026-12-21 03:00:00", "codigo": "DOR", "pedido": "Dor", "prioridade": 4, "entrega": "SEM_WIFI"},
    ]
    df = _df(registros)
    r = resumo(df)
    assert r["total"] == 4 and r["dias"] == 2 and r["por_dia"] == 2.0
    assert r["urgentes"] == 1
    assert r["taxa_entrega"] == 75.0
    assert r["mais_frequente"] == "Água"
    assert len(pedidos_noturnos(df)) == 2
    assert por_hora(df)["quantidade"].sum() == 4 and len(por_hora(df)) == 24


def test_resumo_vazio():
    assert resumo(pd.DataFrame())["total"] == 0


def test_simulacao():
    registros = simular_dias(7, inicio=datetime(2026, 12, 14))
    df = _df(registros)
    assert df["data"].nunique() == 7
    assert set(df["codigo"]) <= set(PEDIDOS)
    assert df["data_hora"].is_monotonic_increasing


def test_topico_gerado_e_valido_para_o_firmware():
    t = gerar_topico("Dona Maria José")
    assert t.startswith("donamariajos") and 6 <= len(t) <= 64
    assert all(c.isalnum() or c in "-_" for c in t)
    assert gerar_topico("Dona Maria José") != t  # parte aleatória


def test_topico_sem_acento():
    t = gerar_topico("João Conceição")
    assert t.startswith("joaoconceica")
    assert t.isascii()
