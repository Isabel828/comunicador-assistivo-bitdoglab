"""Configura a rede Wi-Fi e o tópico de notificações do comunicador pela USB.

A senha é digitada sem aparecer na tela e enviada direto para a placa,
que a guarda na própria memória. Ela não é salva no computador.

Uso:
    python painel/configurar.py
    python painel/configurar.py --porta COM3
"""
from __future__ import annotations

import argparse
import getpass
import secrets
import sys
import time
import unicodedata

from leitura import encontrar_porta


def gerar_topico(nome: str) -> str:
    # O firmware só aceita letras sem acento, números, "-" e "_".
    sem_acento = unicodedata.normalize("NFKD", nome.lower()).encode("ascii", "ignore").decode("ascii")
    base = "".join(c for c in sem_acento if c.isalnum())[:12] or "comunicador"
    return f"{base}-{secrets.token_hex(4)}"


def enviar(conexao, linha: str, esperar: tuple[str, ...], tempo_limite: float = 60) -> str:
    """Envia uma linha e espera a resposta. A placa pode levar alguns segundos para responder
    se estiver no meio de uma tentativa de conexão ao Wi-Fi."""
    conexao.write((linha + "\n").encode("utf-8"))
    conexao.flush()
    limite = time.time() + tempo_limite
    while time.time() < limite:
        resposta = conexao.readline().decode("utf-8", errors="ignore").strip()
        if resposta.startswith("EVENTO;") and resposta.split(";")[1] in esperar:
            return resposta.split(";")[1]
    return "SEM_RESPOSTA"


def procurar_redes(conexao) -> list[str]:
    """Pede à placa a lista de redes que ela enxerga, com os nomes exatos (incluindo espaços)."""
    conexao.reset_input_buffer()
    conexao.write(b"CFG_DIAGNOSTICO\n")
    redes: list[tuple[str, int]] = []
    limite = time.time() + 90
    while time.time() < limite:
        linha = conexao.readline().decode("utf-8", errors="ignore").rstrip("\r\n")
        if linha.startswith("EVENTO;DIAG;REDE;"):
            ssid, sinal, _canal = linha[len("EVENTO;DIAG;REDE;"):].rsplit(";", 2)
            redes.append((ssid, int(sinal)))
        elif linha.startswith("EVENTO;DIAG;FIM"):
            break
    redes.sort(key=lambda r: -r[1])
    time.sleep(3)  # A placa volta à tela de pedidos depois da busca
    conexao.reset_input_buffer()
    return [r[0] for r in redes]


def escolher_rede(redes: list[str]) -> str:
    print("\nRedes Wi-Fi que a placa enxerga (só aparecem redes de 2,4 GHz):")
    for i, ssid in enumerate(redes, 1):
        print(f"  {i:2d}. {ssid}")
    while True:
        resposta = input("\nDigite o NÚMERO da sua rede: ").strip()
        if resposta.isdigit() and 1 <= int(resposta) <= len(redes):
            return redes[int(resposta) - 1]
        if resposta and not resposta.isdigit():
            return resposta
        print("Número inválido.")


def main() -> int:
    import serial

    parser = argparse.ArgumentParser(description="Configura o Comunicador Assistivo")
    parser.add_argument("--porta", help="Porta serial da placa (ex.: COM3)")
    parser.add_argument("--mostrar-senha", action="store_true",
                        help="Mostra a senha enquanto é digitada (útil em terminais que não aceitam a digitação oculta)")
    args = parser.parse_args()

    porta = args.porta or encontrar_porta()
    if not porta:
        print("Placa não encontrada. Conecte a BitDogLab pela USB ou informe --porta.")
        return 1

    print("Configuração do Comunicador Assistivo\n")
    nome = input("Nome de quem vai usar o comunicador (aparece na notificação): ").strip()

    print("\nProcurando as redes Wi-Fi pela placa (leva até 1 minuto)...")
    with serial.Serial(porta, 115200, timeout=1) as conexao:
        time.sleep(0.5)
        redes = procurar_redes(conexao)
    ssid = escolher_rede(redes) if redes else input("Nome da rede Wi-Fi (2,4 GHz): ")
    print(f"Rede escolhida: '{ssid}'")
    if args.mostrar_senha:
        senha = input("Senha do Wi-Fi: ")
    else:
        senha = getpass.getpass("Senha do Wi-Fi (não aparece ao digitar): ")
    if not senha:
        print("Atenção: senha vazia. Use apenas se a rede for aberta, sem senha.")
    sugestao = gerar_topico(nome)
    topico = input(f"Tópico de notificação [Enter para usar {sugestao}]: ").strip() or sugestao

    with serial.Serial(porta, 115200, timeout=1) as conexao:
        time.sleep(0.5)
        conexao.reset_input_buffer()
        campos = [("CFG_NOME", nome), ("CFG_SSID", ssid), ("CFG_SENHA", senha), ("CFG_TOPICO", topico)]
        print("\nEnviando a configuração para a placa...")
        for chave, valor in campos:
            resposta = enviar(conexao, f"{chave}={valor}", ("CFG_OK", "CFG_ERRO"))
            if resposta != "CFG_OK":
                rotulo = {"CFG_NOME": "nome", "CFG_SSID": "rede", "CFG_SENHA": "senha", "CFG_TOPICO": "tópico"}[chave]
                if resposta == "SEM_RESPOSTA":
                    print("A placa não respondeu. Desconecte e reconecte o cabo USB e rode o configurador de novo.")
                else:
                    print(f"A placa recusou o campo '{rotulo}'. Confira o valor e tente de novo.")
                return 1
        resultado = enviar(conexao, "CFG_SALVAR", ("CONFIG_SALVA", "CONFIG_INCOMPLETA"))

    if resultado != "CONFIG_SALVA":
        print("Não foi possível salvar a configuração na placa.")
        return 1

    if args.mostrar_senha:
        print("\nLimpe a tela com o comando cls para a senha não ficar visível.")
    print("\nConfiguração salva. A placa vai reiniciar e conectar ao Wi-Fi.")
    print("\nNo celular do cuidador:")
    print("  1. Instale o aplicativo ntfy (Android ou iPhone).")
    print("  2. Toque em '+' e assine o tópico:")
    print(f"       {topico}")
    print("  3. Pronto: cada pedido feito na placa chega como notificação.")
    print("\nGuarde o tópico: quem souber esse nome consegue ler as notificações.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
