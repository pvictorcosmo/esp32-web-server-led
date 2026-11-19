#!/usr/bin/env python3
"""
Simulador do ESP32 Web Server (controle de LED no GPIO 2).

Reproduz no computador o mesmo algoritmo do firmware:
  - lê a requisição caractere por caractere;
  - monta a linha atual (linha_recebida) e checa se termina com "GET /H" ou "GET /L";
  - quando chega uma linha vazia, envia a página HTML com cabeçalhos HTTP;
  - encerra a conexão.

O terminal faz o papel do Monitor Serial e o LED é mostrado como texto.
Só usa a biblioteca padrão do Python 3.

Uso:
    python3 simulador_esp32.py            # versão principal (Wi-Fi do roteador), porta 8080
    python3 simulador_esp32.py --ap       # versão AP (ESP32 cria a própria rede)
    python3 simulador_esp32.py --mdns     # versão mDNS (acesso por http://esp32-led.local:8080/)
                                          #   precisa de: pip install zeroconf
    python3 simulador_esp32.py 80         # porta 80 (pode exigir sudo/admin)
"""

import os
import socket
import sys
import time

NOME_MDNS = "esp32-led"

PINO_LED = 2
TIMEOUT_CLIENTE_S = 2.0
PASTA = os.path.dirname(os.path.abspath(__file__))

led_ligado = False
ultimo_comando = "nenhum"
total_requisicoes = 0
inicio = time.monotonic()


def serial(texto="", fim="\n"):
    """Imita Serial.print / Serial.println."""
    sys.stdout.write(texto + fim)
    sys.stdout.flush()


def digital_write(pino, nivel):
    global led_ligado
    led_ligado = nivel == "HIGH"
    simbolo = "\033[94m●\033[0m" if led_ligado else "○"
    serial(f"\n    {simbolo}  GPIO {pino} = {nivel}  (LED {'ligado' if led_ligado else 'desligado'})")


def ip_local():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("10.255.255.255", 1))  # não envia nada, só escolhe a interface
        return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        s.close()


def formatar_tempo(segundos):
    s = int(segundos)
    return f"{s // 3600:02d}:{s % 3600 // 60:02d}:{s % 60:02d}"


def montar_pagina(ip):
    with open(os.path.join(PASTA, "pagina.html"), encoding="utf-8") as f:
        html = f.read()
    trocas = {
        "{{CLASSE}}": "on" if led_ligado else "off",
        "{{ESTADO}}": "HIGH" if led_ligado else "LOW",
        "{{TEXTO}}": "ligado" if led_ligado else "desligado",
        "{{ULTIMO}}": ultimo_comando,
        "{{REQS}}": str(total_requisicoes),
        "{{UPTIME}}": formatar_tempo(time.monotonic() - inicio),
        "{{IP}}": ip,
    }
    for chave, valor in trocas.items():
        html = html.replace(chave, valor)
    return html


def enviar_pagina(cliente, ip):
    global total_requisicoes
    total_requisicoes += 1
    corpo = montar_pagina(ip).encode("utf-8")
    cabecalho = (
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html; charset=utf-8\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n"
        f"Content-Length: {len(corpo)}\r\n"
        "\r\n"
    ).encode("ascii")
    cliente.sendall(cabecalho + corpo)


def enviar_404(cliente):
    cliente.sendall(b"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n")


def iniciar_mdns(ip, porta):
    """Anuncia esp32-led.local na rede, como o MDNS.begin() do ESP32."""
    try:
        from zeroconf import ServiceInfo, Zeroconf
    except ImportError:
        serial("mDNS indisponivel: instale com  pip install zeroconf")
        serial("(o simulador continua funcionando pelo IP)")
        return None
    info = ServiceInfo(
        "_http._tcp.local.",
        f"{NOME_MDNS}._http._tcp.local.",
        addresses=[socket.inet_aton(ip)],
        port=porta,
        server=f"{NOME_MDNS}.local.",
    )
    zc = Zeroconf()
    zc.register_service(info)
    zc._info_mdns = info
    serial(f"mDNS ativo: http://{NOME_MDNS}.local/")
    return zc


def configurar_sistema(porta, modo_ap, modo_mdns=False):
    """ETAPA 1 - CONFIGURAÇÃO (equivale ao setup())."""
    serial("Serial iniciada em 115200 bps (simulada)")
    serial(f"GPIO {PINO_LED} configurado como SAIDA")
    digital_write(PINO_LED, "LOW")
    if modo_ap:
        # Versão AP: o ESP32 cria a própria rede. No computador não existe
        # essa rede, então o acesso continua sendo por localhost.
        serial('\nCriando rede Wi-Fi "ESP32-LED"...')
        time.sleep(0.5)
        serial("Rede criada")
        serial("Nome da rede: ESP32-LED")
        serial("Senha: esp32led")
        serial("Endereco IP: 192.168.4.1   (na placa real)")
        ip = "192.168.4.1"
    else:
        serial("\nConectando ao Wi-Fi", fim="")
        for _ in range(4):
            time.sleep(0.25)
            serial(".", fim="")
        ip = ip_local()
        serial("\nWi-Fi conectado")
        serial(f"Endereco IP: {ip}")
    zc = iniciar_mdns(ip, porta) if modo_mdns else None

    servidor = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    servidor.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    servidor.bind(("0.0.0.0", porta))
    servidor.listen(4)
    serial(f"Servidor HTTP iniciado na porta {porta}\n")
    serial(f"  Neste computador:  http://localhost:{porta}/")
    if zc:
        serial(f"  Por nome (mDNS):   http://{NOME_MDNS}.local:{porta}/")
    if not modo_ap:
        serial(f"  Celular na rede:   http://{ip}:{porta}/")
    serial("  Ctrl+C encerra.\n")
    nome_exibido = f"{NOME_MDNS}.local" if modo_mdns else ip
    return servidor, nome_exibido, zc


def executar_controle(servidor, ip):
    """ETAPA 2 - CONTROLE REMOTO (equivale ao loop())."""
    global ultimo_comando
    while True:
        cliente, _ = servidor.accept()          # server.available()
        cliente.settimeout(TIMEOUT_CLIENTE_S)
        serial("Novo cliente")
        linha_atual = ""
        favicon = False
        limite = time.monotonic() + TIMEOUT_CLIENTE_S
        try:
            while time.monotonic() < limite:
                dado = cliente.recv(1)          # client.read()
                if not dado:
                    break                       # cliente desconectou
                c = dado.decode("latin-1")
                serial(c, fim="")               # Serial.write(c)

                if c == "\n":
                    if linha_atual == "":
                        # linha vazia = fim do cabeçalho -> responder
                        if favicon:
                            enviar_404(cliente)
                        else:
                            enviar_pagina(cliente, ip)
                        break
                    linha_atual = ""
                elif c != "\r":
                    linha_atual += c

                if linha_atual.endswith("GET /H"):
                    digital_write(PINO_LED, "HIGH")
                    ultimo_comando = "GET /H"
                if linha_atual.endswith("GET /L"):
                    digital_write(PINO_LED, "LOW")
                    ultimo_comando = "GET /L"
                if linha_atual.endswith("GET /favicon.ico"):
                    favicon = True
            else:
                serial("\n(timeout: cliente nao enviou a requisicao completa)")
        except socket.timeout:
            serial("\n(timeout: cliente nao enviou a requisicao completa)")
        except OSError:
            pass
        finally:
            cliente.close()                     # client.stop()
            serial("Cliente desconectado\n")


def main():
    args = sys.argv[1:]
    modo_ap = "--ap" in args
    modo_mdns = "--mdns" in args
    numeros = [a for a in args if a.isdigit()]
    porta = int(numeros[0]) if numeros else 8080
    try:
        servidor, ip, zc = configurar_sistema(porta, modo_ap, modo_mdns)
    except PermissionError:
        serial(f"\nSem permissao para usar a porta {porta}. Rode sem argumentos (usa 8080).")
        sys.exit(1)
    except OSError as e:
        serial(f"\nNao foi possivel abrir a porta {porta}: {e}")
        sys.exit(1)
    try:
        executar_controle(servidor, ip)
    except KeyboardInterrupt:
        serial("\nSimulador encerrado.")
    finally:
        servidor.close()
        if zc:
            zc.unregister_service(zc._info_mdns)
            zc.close()


if __name__ == "__main__":
    main()
