"""Leitura das mensagens enviadas pela placa e geração de dados simulados."""
from __future__ import annotations

import random
from dataclasses import dataclass
from datetime import datetime, timedelta
from typing import Iterator, Optional

CAMPOS = ["data_hora", "numero", "codigo", "pedido", "prioridade", "entrega"]
VID_RASPBERRY_PI = 0x2E8A

PEDIDOS = {
    "AGUA": "Água",
    "COMIDA": "Comida",
    "BANHEIRO": "Banheiro",
    "DOR": "Dor",
    "FRIO": "Frio",
    "CALOR": "Calor",
    "POSICAO": "Mudar de posição",
    "BEM": "Estou bem",
    "URGENTE": "Ajuda urgente",
}
ENTREGAS = {"OK", "SEM_WIFI", "FALHA"}


@dataclass
class Pedido:
    numero: int
    tempo_ms: int
    codigo: str
    prioridade: int
    entrega: str

    @property
    def nome(self) -> str:
        return PEDIDOS[self.codigo]


def interpretar_linha(linha: str) -> Optional[Pedido]:
    """Converte 'PEDIDO;numero;tempo_ms;codigo;prioridade;entrega' em Pedido."""
    partes = linha.strip().split(";")
    if len(partes) != 6 or partes[0] != "PEDIDO":
        return None
    try:
        pedido = Pedido(int(partes[1]), int(partes[2]), partes[3], int(partes[4]), partes[5])
    except ValueError:
        return None
    if pedido.codigo not in PEDIDOS or pedido.entrega not in ENTREGAS or not 1 <= pedido.prioridade <= 5:
        return None
    return pedido


def encontrar_porta() -> Optional[str]:
    from serial.tools import list_ports

    for porta in list_ports.comports():
        if porta.vid == VID_RASPBERRY_PI:
            return porta.device
    return None


def simular_dias(dias: int = 7, semente: int = 3, inicio: Optional[datetime] = None) -> list[dict]:
    """Gera pedidos de uma semana de cuidado domiciliar, com padrões realistas por horário."""
    rng = random.Random(semente)
    inicio = inicio or datetime(2026, 12, 14, 0, 0)
    prioridade = {"AGUA": 3, "COMIDA": 3, "BANHEIRO": 4, "DOR": 4, "FRIO": 3, "CALOR": 3,
                  "POSICAO": 3, "BEM": 2, "URGENTE": 5}
    # (hora, pedidos possíveis com pesos)
    rotina = [
        (7, {"BANHEIRO": 5, "AGUA": 3, "COMIDA": 2}),
        (9, {"AGUA": 4, "POSICAO": 2, "BEM": 2}),
        (11, {"AGUA": 3, "CALOR": 3, "POSICAO": 2}),
        (12, {"COMIDA": 6, "AGUA": 2}),
        (14, {"CALOR": 4, "AGUA": 4, "POSICAO": 2}),
        (16, {"BANHEIRO": 3, "DOR": 2, "AGUA": 3}),
        (18, {"COMIDA": 5, "BANHEIRO": 2}),
        (20, {"DOR": 3, "POSICAO": 3, "BEM": 2}),
        (22, {"FRIO": 3, "BANHEIRO": 3, "DOR": 2}),
        (2, {"BANHEIRO": 4, "DOR": 2, "FRIO": 2}),
    ]
    registros = []
    numero = 0
    for dia in range(dias):
        for hora, opcoes in rotina:
            for _ in range(rng.choice([0, 1, 1, 2])):
                numero += 1
                codigo = rng.choices(list(opcoes), weights=list(opcoes.values()))[0]
                momento = inicio + timedelta(days=dia, hours=hora, minutes=rng.randint(0, 110))
                entrega = "OK" if rng.random() > 0.04 else "SEM_WIFI"
                registros.append({"data_hora": momento.strftime("%Y-%m-%d %H:%M:%S"), "numero": numero,
                                  "codigo": codigo, "pedido": PEDIDOS[codigo],
                                  "prioridade": prioridade[codigo], "entrega": entrega})
        if rng.random() < 0.3:  # Algumas noites têm um pedido de ajuda urgente
            numero += 1
            momento = inicio + timedelta(days=dia, hours=rng.choice([3, 4, 23]), minutes=rng.randint(0, 59))
            registros.append({"data_hora": momento.strftime("%Y-%m-%d %H:%M:%S"), "numero": numero,
                              "codigo": "URGENTE", "pedido": PEDIDOS["URGENTE"], "prioridade": 5,
                              "entrega": "OK"})
    registros.sort(key=lambda r: r["data_hora"])
    return registros


def linhas_da_serial(porta: str, velocidade: int = 115200) -> Iterator[str]:
    import serial

    with serial.Serial(porta, velocidade, timeout=2) as conexao:
        while True:
            bruto = conexao.readline()
            if bruto:
                yield bruto.decode("utf-8", errors="ignore")
