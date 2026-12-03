# ESP32 Web Server: controle de LED via Wi-Fi

O ESP32 se conecta ao Wi-Fi, cria um servidor HTTP na porta 80 e liga ou
desliga o LED do GPIO 2 pelo navegador.

| Requisição | Ação | GPIO 2 |
|---|---|---|
| `GET /H` | liga o LED | HIGH (3,3 V) |
| `GET /L` | desliga o LED | LOW (0 V) |
| `GET /` | só mostra a página | sem alteração |

![Página de controle](docs/pagina_celular.png)

*Exemplo da página. O endereço no topo é o IP que o ESP32 recebeu da rede.*

```
├── Controle_LED_WiFi/
│   ├── Controle_LED_WiFi.ino                 código (rede Wokwi-GUEST)
│   └── build/esp32.esp32.esp32/              binário compilado (.bin e .elf)
├── wokwi.toml                                configuração do simulador
├── diagram.json                              ESP32 + resistor 220 Ω + LED no GPIO 2
└── docs/                                     montagem, print da página, fotos e vídeos
```

## Rodar no Wokwi (VS Code)

O binário já está compilado. Não precisa da Arduino IDE.

1. Instale a extensão **Wokwi Simulator** no VS Code e ative a licença
   gratuita: F1 → *Wokwi: Request a new License*.
2. Abra **a pasta do repositório** no VS Code (File → Open Folder).
3. F1 → **Wokwi: Start Simulator**. O terminal mostra "Wi-Fi conectado".
4. Abra **`http://localhost:8180/`** no navegador, com a aba do simulador
   visível. O IP `10.13.37.2` do Monitor Serial só existe dentro do simulador.
5. Clique em **Ligar**: o LED do desenho acende e o terminal mostra `GET /H`.
   **Desligar** apaga e mostra `GET /L`.

Se mudar o código: Arduino IDE → placa **ESP32 Dev Module** →
**Sketch → Exportar binário compilado**. A IDE grava o novo binário na mesma
pasta `build/esp32.esp32.esp32/`, que é a que o `wokwi.toml` usa.

## Gravar na placa de verdade

1. No `.ino`, troque `Wokwi-GUEST` e a senha vazia pela sua rede (**2,4 GHz**).
2. Arduino IDE, placa **ESP32 Dev Module**, porta COM → **Carregar**.
   Se travar em "Connecting...", segure o botão **BOOT**.
3. Monitor Serial em **115200**, aperte **EN** e anote o **Endereco IP**.
4. Num aparelho da mesma rede, abra `http://<IP>/`.

> **Não envie para o GitHub um código ou `.bin` com a sua senha.** O `.bin`
> guarda o nome e a senha da rede em texto legível.

## Montagem

![Montagem na protoboard](docs/montagem_protoboard.png)

GPIO 2 (D2) → resistor de 220–330 Ω → perna longa (+) do LED; perna curta (−)
na trilha GND, ligada ao GND do ESP32.

## Fotos e vídeos

- [Demonstração no Wokwi (vídeo, 32 s)](docs/fotos/demonstracao_wokwi.mp4): o
  simulador conecta ao `Wokwi-GUEST`, a página abre em `localhost:8180` e o LED
  acende e apaga pelos botões Ligar e Desligar.

Mais fotos e vídeos ficam em [`docs/fotos/`](docs/fotos/).

## Como funciona

1. **Configuração (`setup`)**: inicia a serial em 115200, põe o GPIO 2 como
   saída, conecta ao Wi-Fi (tentando de novo a cada 20 s), mostra o IP e inicia
   o servidor na porta 80.
2. **Controle (`loop`)**: espera um cliente, lê a requisição caractere por
   caractere e, se a linha terminar em `GET /H` ou `GET /L`, muda o GPIO 2.
   A linha em branco marca o fim do pedido: o ESP32 envia a página com
   cabeçalhos HTTP completos e fecha a conexão. Cliente parado por mais de 2 s
   é desconectado; se o Wi-Fi cair, ele reconecta sozinho.
