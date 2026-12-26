"""Diagnóstico do Wi-Fi do comunicador.

Pede à placa que procure as redes ao alcance, teste a conexão com a rede
configurada e, se conectar, envie uma notificação de teste ao celular.

Uso:
    python painel/diagnostico.py
    python painel/diagnostico.py --porta COM3
"""
from __future__ import annotations

import argparse
import sys
import time

from leitura import encontrar_porta

EXPLICACOES = {
    "CONECTADO": "Conexão com o Wi-Fi funcionando.",
    "SENHA_INCORRETA": "A rede foi encontrada, mas recusou a senha. Rode configurar.py e digite a senha com atenção "
                       "(maiúsculas, minúsculas e símbolos fazem diferença).",
    "REDE_NAO_ENCONTRADA": "A placa não encontrou a rede configurada. Confira se o nome está idêntico ao da lista acima "
                           "e se é uma rede de 2,4 GHz (redes 5G não aparecem para a placa).",
    "FALHA": "A rede está ao alcance, mas a conexão falhou. Aproxime a placa do roteador e verifique se o roteador "
             "não bloqueia novos aparelhos.",
    "SEM_CONFIGURACAO": "A placa ainda não tem rede configurada. Rode configurar.py.",
}


def main() -> int:
    import serial

    parser = argparse.ArgumentParser(description="Diagnóstico do Wi-Fi do Comunicador Assistivo")
    parser.add_argument("--porta", help="Porta serial da placa (ex.: COM3)")
    args = parser.parse_args()

    porta = args.porta or encontrar_porta()
    if not porta:
        print("Placa não encontrada. Conecte a BitDogLab pela USB ou informe --porta.")
        return 1

    print("Executando o diagnóstico (leva até 1 minuto)...\n")
    redes = []
    configurada = ""
    with serial.Serial(porta, 115200, timeout=1) as conexao:
        time.sleep(0.5)
        conexao.reset_input_buffer()
        conexao.write(b"CFG_DIAGNOSTICO\n")
        limite = time.time() + 90
        while time.time() < limite:
            linha = conexao.readline().decode("utf-8", errors="ignore").rstrip("\r\n")
            if not linha.startswith("EVENTO;DIAG;"):
                continue
            if linha.startswith("EVENTO;DIAG;REDE;"):  # O nome da rede pode ter ";" e espaços nas pontas
                ssid, sinal, canal = linha[len("EVENTO;DIAG;REDE;"):].rsplit(";", 2)
                redes.append((ssid, int(sinal), int(canal)))
                continue
            partes = linha.split(";")
            tipo = partes[2]
            if tipo == "CONFIGURADA":
                configurada = linha[len("EVENTO;DIAG;CONFIGURADA;"):].rsplit(";", 1)[0]
                print(f"Rede configurada na placa: '{configurada}'" if configurada else "Rede configurada na placa: (nenhuma)",
                      "" if partes[-1] == "1" else "  (sem senha)")
            elif tipo == "TOTAL_REDES":
                print(f"\nRedes Wi-Fi que a placa enxerga ({partes[3]}):")
                for ssid, sinal, canal in sorted(redes, key=lambda r: -r[1]):
                    marca = "  <- configurada" if ssid == configurada else ""
                    forca = "forte" if sinal > -60 else "média" if sinal > -75 else "fraca"
                    print(f"  '{ssid}'".ljust(36) + f" sinal {forca:5s} ({sinal} dBm), canal {canal}{marca}")
                if configurada and configurada not in [r[0] for r in redes]:
                    print(f"\n  A rede '{configurada}' NÃO aparece na lista.")
            elif tipo == "CONEXAO":
                print(f"\nResultado da conexão: {partes[3]}")
                print(EXPLICACOES.get(partes[3], ""))
            elif tipo == "NOTIFICACAO":
                if partes[3] == "OK":
                    print("\nNotificação de teste enviada. Confira o celular (aplicativo ntfy).")
                else:
                    print(f"\nA notificação de teste falhou ({partes[3]}). A internet do roteador pode estar fora do ar.")
            elif tipo == "FIM":
                break
        else:
            print("A placa não respondeu a tempo. Confira se o firmware mais recente está gravado.")
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
