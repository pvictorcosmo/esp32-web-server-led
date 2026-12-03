# ESP32 Web Server: controle de LED via Wi-Fi

O ESP32 se conecta ao Wi-Fi, cria um servidor HTTP na porta 80 e liga ou
desliga o LED do GPIO 2 pelo navegador.

| Requisição | Ação | GPIO 2 |
|---|---|---|
| `GET /H` | liga o LED | HIGH (3,3 V) |
| `GET /L` | desliga o LED | LOW (0 V) |
| `GET /` | só mostra a página | sem alteração |

**LED ligado (HIGH)**

![Página em HIGH, LED aceso no Wokwi](pagina_high.png)

**LED desligado (LOW)**

![Página em LOW, LED apagado no Wokwi](pagina_low.png)

Vídeo da demonstração: [demonstracao_wokwi.mp4](demonstracao_wokwi.mp4)

## Arquivos

| Arquivo | O que é |
|---|---|
| `Controle_LED_WiFi.ino` | código (rede `Wokwi-GUEST`, do simulador) |
| `Controle_LED_WiFi.ino.bin` / `.elf` | binário compilado, usado pelo Wokwi |
| `wokwi.toml` / `diagram.json` | configuração e circuito do Wokwi |
| `montagem_protoboard.png` | ligação na protoboard |

## Rodar no Wokwi (VS Code)

1. Instale a extensão **Wokwi Simulator** e ative a licença gratuita
   (F1 → *Wokwi: Request a new License*).
2. Abra a pasta do repositório no VS Code.
3. F1 → **Wokwi: Start Simulator** e espere "Wi-Fi conectado" no terminal.
4. No navegador, abra **`http://localhost:8180/`** (com a aba do simulador visível).
5. **Ligar** acende o LED do desenho; **Desligar** apaga.

## Montagem

![Montagem na protoboard](montagem_protoboard.png)

GPIO 2 (D2) → resistor de 220–330 Ω → perna longa (+) do LED; perna curta (−)
no GND do ESP32.

## Gravar na placa de verdade

1. No `.ino`, troque `Wokwi-GUEST` e a senha vazia pela sua rede (**2,4 GHz**).
2. Arduino IDE, placa **ESP32 Dev Module** → **Carregar**. A IDE pede para
   colocar o `.ino` numa pasta com o mesmo nome; aceite.
3. Monitor Serial em **115200**: anote o **Endereco IP** e abra `http://<IP>/`
   num aparelho da mesma rede.

> Não envie para o GitHub um `.ino` ou `.bin` com a sua senha: o `.bin` guarda
> o nome e a senha da rede em texto legível.
