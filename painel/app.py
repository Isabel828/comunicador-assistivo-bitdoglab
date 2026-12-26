"""Painel do Comunicador Assistivo: histórico e padrões dos pedidos.

Execute:  python -m streamlit run painel/app.py
"""
from __future__ import annotations

import time
from pathlib import Path

import altair as alt
import streamlit as st

from analise import carregar, pedidos_noturnos, por_hora, por_pedido, resumo

PASTA_DADOS = Path(__file__).resolve().parent.parent / "dados"
AZUL = "#1f4e79"

st.set_page_config(page_title="Comunicador Assistivo", layout="wide")
st.title("Comunicador Assistivo")
st.caption("Pedidos feitos na BitDogLab e enviados ao celular do cuidador.")

arquivos = sorted(PASTA_DADOS.glob("*.csv"), key=lambda p: p.stat().st_mtime, reverse=True)
if not arquivos:
    st.info("Nenhum registro encontrado. Rode `python painel/coletar.py` com a placa conectada "
            "ou `python painel/coletar.py --simular` para gerar dados de demonstração.")
    st.stop()

with st.sidebar:
    escolhido = st.selectbox("Registro", arquivos, format_func=lambda p: p.name)
    gravando_agora = time.time() - escolhido.stat().st_mtime < 30
    ao_vivo = st.toggle("Atualizar automaticamente", value=gravando_agora)

df = carregar(escolhido)
if df.empty:
    st.warning("O registro ainda não tem pedidos.")
    st.stop()

r = resumo(df)
c1, c2, c3, c4, c5 = st.columns(5)
c1.metric("Pedidos", r["total"])
c2.metric("Média por dia", r["por_dia"])
c3.metric("Ajuda urgente", r["urgentes"])
c4.metric("Entregues no celular", f"{r['taxa_entrega']}%")
c5.metric("Mais frequente", r["mais_frequente"])

ultimo = df.sort_values("data_hora").iloc[-1]
st.markdown(f"**Último pedido:** {ultimo['pedido']} em {ultimo['data_hora']:%d/%m às %H:%M}")

esquerda, direita = st.columns(2)
with esquerda:
    st.subheader("Pedidos por tipo")
    tabela = por_pedido(df)
    st.altair_chart(alt.Chart(tabela).mark_bar(color=AZUL).encode(
        x=alt.X("quantidade:Q", title="Quantidade"),
        y=alt.Y("pedido:N", sort="-x", title=None),
        tooltip=["pedido:N", "quantidade:Q"]).properties(height=280), width="stretch")
with direita:
    st.subheader("Pedidos por hora do dia")
    horas = por_hora(df)
    st.altair_chart(alt.Chart(horas).mark_bar(color=AZUL).encode(
        x=alt.X("hora:O", title="Hora"),
        y=alt.Y("quantidade:Q", title="Quantidade"),
        tooltip=["hora:O", "quantidade:Q"]).properties(height=280), width="stretch")

st.subheader("Diagnóstico do período")
noturnos = pedidos_noturnos(df)
principal_noite = noturnos["pedido"].value_counts().idxmax() if len(noturnos) else "nenhum"
st.markdown(
    f"- Período analisado: **{r['dias']} dias**, com **{r['total']} pedidos** "
    f"({r['por_dia']} por dia).\n"
    f"- O período com mais pedidos foi a **{r['periodo_mais_movimentado'].lower()}**.\n"
    f"- **{len(noturnos)} pedidos** ocorreram entre 22h e 6h; o mais comum à noite foi "
    f"**{principal_noite.lower()}**.\n"
    f"- **{r['urgentes']} pedidos de ajuda urgente** no período.\n"
    f"- **{r['taxa_entrega']}%** dos pedidos chegaram ao celular do cuidador; os demais acionaram "
    f"apenas o alerta sonoro da placa."
)

st.subheader("Histórico")
historico = df.sort_values("data_hora", ascending=False)[["data_hora", "pedido", "prioridade", "entrega"]]
historico = historico.rename(columns={"data_hora": "Data e hora", "pedido": "Pedido",
                                      "prioridade": "Prioridade", "entrega": "Entrega"})
st.dataframe(historico, hide_index=True, width="stretch", height=260)

st.download_button("Baixar registro (CSV)", df[["data_hora", "numero", "codigo", "pedido", "prioridade", "entrega"]]
                   .to_csv(sep=";", index=False).encode("utf-8-sig"), file_name=escolhido.name, mime="text/csv")

if ao_vivo:
    time.sleep(3)
    st.rerun()
