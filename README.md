# Controle remoto de LED com ESP32 via Wi-Fi

Servidor web no ESP32 que liga e desliga o LED do GPIO 2 pelo navegador
(`GET /H` liga, `GET /L` desliga), com simulador em Python para testar sem a placa.

![Página de controle](docs/prints/fig2_pagina_celular.png)

```
├── esp32/
│   ├── Controle_LED_WiFi/Controle_LED_WiFi.ino   versão principal (conecta no roteador)
│   ├── Controle_LED_mDNS/Controle_LED_mDNS.ino   versão mDNS (acesso por esp32-led.local)
│   └── Controle_LED_AP/Controle_LED_AP.ino       versão AP (ESP32 cria a própria rede)
├── simulador/
│   ├── simulador_esp32.py                          "ESP32 de mentira" no computador
│   └── pagina.html                                 a página que o ESP32 envia
└── docs/
    ├── RELATORIO.md                                relatório (também em .docx)
    ├── Relatorio_ESP32_Web_Server.docx
    ├── Roteiro_Aplicacao_Web_Server_ESP32.docx     roteiro da atividade
    ├── montagem/                                   desenho da ligação na protoboard
    └── prints/                                     capturas usadas no relatório
```

Relatório: [docs/RELATORIO.md](docs/RELATORIO.md)

## As três versões

Todas usam a mesma página, o mesmo servidor e os mesmos comandos.
Só muda a forma de entrar na rede e de encontrar o ESP32.

| | Principal (STA) | mDNS | AP |
|---|---|---|---|
| Rede | a do roteador | a do roteador | o ESP32 cria "ESP32-LED" |
| Nome/senha do roteador no código | sim | sim | não |
| Endereço | IP do Monitor Serial | `http://esp32-led.local/` (ou o IP) | sempre `192.168.4.1` |
| Celular tem internet enquanto usa | sim | sim | não |
| Segue o roteiro ao pé da letra | sim | extensão | extensão |

## Comandos (iguais nas três)

| Requisição | Ação        | GPIO 2 |
|------------|-------------|--------|
| `GET /H`   | liga o LED  | HIGH (3,3 V) |
| `GET /L`   | desliga     | LOW (0 V) |
| `GET /`    | só a página | sem alteração |

## Montagem

![Ligação do LED na protoboard](docs/montagem/ligacao_led_esp32.png)

GPIO 2 (D2) → resistor de 220–330 Ω → perna longa (+) do LED; perna curta (−)
na trilha GND, ligada ao GND do ESP32. O LED azul da placa também está no
GPIO 2 e pisca junto. Desenho em SVG: [docs/montagem/ligacao_led_esp32.svg](docs/montagem/ligacao_led_esp32.svg).

---

## 1. Testar sem o ESP32 (VS Code)

Precisa do Python 3. A versão mDNS precisa também da biblioteca `zeroconf`.

1. VS Code → File → Open Folder → pasta do repositório.
2. Terminal (Ctrl + ') :
   ```
   cd simulador
   python simulador_esp32.py          # versão principal
   python simulador_esp32.py --mdns   # versão mDNS
   python simulador_esp32.py --ap     # versão AP
   ```
   No Windows, se não funcionar, use `py`; no Mac/Linux, `python3`.
3. Abra `http://localhost:8080/` e use Ligar/Desligar.
4. O terminal é o Monitor Serial: mostra cada requisição, `● GPIO 2 = HIGH`
   e "Cliente desconectado". Ctrl + C encerra.

**Versão mDNS no simulador.** Instale uma vez: `pip install zeroconf`
(no Windows, `py -m pip install zeroconf`). O simulador anuncia de verdade o
nome `esp32-led.local` na rede, apontando para o seu computador. Abra
`http://esp32-led.local:8080/` no próprio PC ou em outro aparelho da mesma
rede. Sem a biblioteca, ele avisa e continua funcionando pelo IP.

**Versão AP no simulador.** Imprime as mesmas mensagens da placa (nome da
rede, senha, IP 192.168.4.1), mas no computador o acesso continua por `localhost`.

Problemas: "Address already in use" → `python simulador_esp32.py 8081`.

O HTML fica em `simulador/pagina.html`. Edite, salve e aperte F5 no navegador.
Na placa ele está dentro do `.ino`, na variável `PAGINA`, entre
`R"rawhtml(` e `)rawhtml"`. Os trechos `{{...}}` são preenchidos pelo código.

---

## 2. Preparar a Arduino IDE (uma vez)

1. Preferências → URLs adicionais:
   `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
2. Gerenciador de Placas → instalar **esp32 by Espressif Systems**.
3. Placa: *ESP32 Dev Module*. Porta: a COM da placa.
   Se travar em "Connecting....", segure **BOOT** até começar a gravar.

## 3. Versão principal (STA)

1. Abrir `Controle_LED_WiFi.ino`.
2. Trocar `NOME_DA_REDE` e `SENHA_DA_REDE` (rede **2,4 GHz**).
3. Gravar, abrir o Monitor Serial em **115200**, apertar **EN**.
4. Anotar o IP e abrir `http://<ip>/` num aparelho da mesma rede.

## 4. Versão mDNS

1. Abrir `Controle_LED_mDNS.ino`.
2. Trocar `NOME_DA_REDE` e `SENHA_DA_REDE` (rede **2,4 GHz**).
   Em sala com várias placas, troque também `NOME_MDNS` por um nome por
   aluno (ex. `esp32-ana` → `http://esp32-ana.local/`).
3. Gravar e abrir o Monitor Serial em 115200. Deve aparecer
   `mDNS ativo: http://esp32-led.local/`.
4. Abrir **`http://esp32-led.local/`** num aparelho da mesma rede. Não precisa do IP.

**Onde o nome `.local` funciona:** Windows 10/11, macOS, iPhone/iPad e Linux
com avahi. No Android depende da versão e do fabricante: se não abrir, use o
IP que também aparece no Monitor Serial.

**Como funciona:** o navegador pergunta para toda a rede local "quem é
esp32-led.local?" (multicast no endereço 224.0.0.251, porta 5353). O ESP32
responde com o próprio IP. Nada precisa ser configurado no roteador.

## 5. Versão AP

1. Abrir `Controle_LED_AP.ino`. Não precisa mudar nada.
   (Em sala, troque `NOME_REDE_AP` por um nome por aluno, ex. `ESP32-LED-Ana`.)
2. Gravar e abrir o Monitor Serial em 115200.
3. No celular: Wi-Fi → **ESP32-LED**, senha **esp32led**.
4. Abrir `http://192.168.4.1/`.

Se o celular avisar "sem internet", escolha **manter conectado**.
Se a página não abrir, desligue os dados móveis (o celular pode estar
mandando a requisição pelo 4G).

---

## 6. Pseudocódigo das extensões

A etapa 2 (controle remoto) é idêntica à do roteiro nas três versões.
Muda só a etapa 1.

**Versão mDNS**

```
ALGORITMO Controle_Remoto_ESP32_mDNS
INÍCIO
  DEFINIR nome_da_rede, senha_da_rede
  DEFINIR nome_mdns = "esp32-led"
  DEFINIR pino_LED = 2
  CRIAR servidor_web na porta 80

  // ETAPA 1 - CONFIGURAÇÃO
  PROCEDIMENTO CONFIGURAR_SISTEMA
    INICIAR comunicação serial em 115200 bps
    CONFIGURAR pino_LED como SAÍDA
    CONECTAR à rede Wi-Fi (tentando de novo a cada 20 s)
    EXIBIR endereço IP
    INICIAR mDNS com nome_mdns
    ANUNCIAR serviço HTTP na porta 80
    EXIBIR "http://esp32-led.local/"
    INICIAR servidor_web
  FIM_PROCEDIMENTO

  // ETAPA 2 - CONTROLE REMOTO
  (igual ao roteiro; se o Wi-Fi cair, reconecta e reinicia o mDNS)
FIM_ALGORITMO
```

**Versão AP**

```
ALGORITMO Controle_Remoto_ESP32_AP
INÍCIO
  DEFINIR nome_da_rede_AP = "ESP32-LED"
  DEFINIR senha_da_rede_AP = "esp32led"
  DEFINIR pino_LED = 2
  CRIAR servidor_web na porta 80

  // ETAPA 1 - CONFIGURAÇÃO
  PROCEDIMENTO CONFIGURAR_SISTEMA
    INICIAR comunicação serial em 115200 bps
    CONFIGURAR pino_LED como SAÍDA
    CONFIGURAR Wi-Fi no modo PONTO DE ACESSO
    CRIAR rede Wi-Fi com nome_da_rede_AP e senha_da_rede_AP
    SE a rede não foi criada ENTÃO
      EXIBIR "Falha ao criar a rede"
      REINICIAR o ESP32
    FIM_SE
    EXIBIR nome da rede, senha e endereço IP (192.168.4.1)
    INICIAR servidor_web
  FIM_PROCEDIMENTO

  // ETAPA 2 - CONTROLE REMOTO
  (igual ao roteiro, com timeout de 2 s por cliente)
FIM_ALGORITMO
```

## 7. Fluxo

```
INÍCIO
  → Configurar GPIO 2 como saída
  → Entrar na rede      principal e mDNS: conectar ao roteador
                        AP: criar a rede "ESP32-LED"
  → (só mDNS) Anunciar esp32-led.local
  → Iniciar servidor HTTP (porta 80)
  → Aguardar requisição de cliente  ←─────────────┐
  → Recebeu comando?  não → volta                 │
        sim → GET /H ?  sim → GPIO 2 = HIGH       │
                        não → se GET /L → LOW     │
  → Enviar resposta HTML e encerrar conexão ──────┘
```

## 8. Correspondência pseudocódigo → Arduino

| Operação | Principal | mDNS | AP |
|---|---|---|---|
| Iniciar serial | `Serial.begin(115200)` | igual | igual |
| Configurar pino de saída | `pinMode(2, OUTPUT)` | igual | igual |
| Modo do Wi-Fi | `WiFi.mode(WIFI_STA)` | igual | `WiFi.mode(WIFI_AP)` |
| Entrar na rede | `WiFi.begin(ssid, password)` | igual | `WiFi.softAP(nome, senha)` |
| Verificar conexão | `WiFi.status()` | igual | retorno de `WiFi.softAP()` |
| Obter IP | `WiFi.localIP()` | igual | `WiFi.softAPIP()` |
| Anunciar nome | — | `MDNS.begin("esp32-led")` | — |
| Anunciar serviço web | — | `MDNS.addService("http", "tcp", 80)` | — |
| Iniciar servidor | `server.begin()` | igual | igual |
| Verificar cliente | `server.available()` | igual | igual |
| Ler caractere | `client.read()` | igual | igual |
| Identificar comando | `linhaAtual.endsWith()` | igual | igual |
| Ligar / desligar LED | `digitalWrite(2, HIGH/LOW)` | igual | igual |
| Enviar página | `client.print()` / `println()` | igual | igual |
| Encerrar conexão | `client.stop()` | igual | igual |

A versão mDNS usa a biblioteca `ESPmDNS.h`, que já vem no pacote do ESP32.

## 9. Fases da atividade

| Fase | Principal | mDNS | AP |
|---|---|---|---|
| 1. Conectividade | conectar e mostrar o IP | conectar, mostrar o IP e o nome `.local` | criar a rede e mostrar o IP |
| 2. Servidor web | página abre pelo IP | página abre por `esp32-led.local` | página abre por `192.168.4.1` |
| 3. Saída digital | /H liga, /L desliga | igual | igual |
| 4. Validação | LED + Monitor Serial | igual | igual, celular na rede do ESP32 |

## 10. Melhorias em relação ao arquivo original (seção 8 do roteiro)

- Cabeçalhos HTTP completos (`200 OK`, `Content-Type`, `Content-Length`, `Connection: close`).
- Timeout de 2 s por cliente: não fica preso em conexão parada.
- Principal e mDNS: timeout de 20 s por tentativa de Wi-Fi e reconexão automática.
- `/favicon.ico` recebe 404 em vez da página inteira.
- Página com botões e estado atual do LED no lugar de links de texto.
- mDNS: acesso por nome fixo, sem procurar o IP no Monitor Serial.
- AP: dispensa roteador e senha da rede (o roteiro observa que o original não cria rede própria).

## Problemas comuns

- **Só pontos no Monitor Serial**: senha errada ou rede 5 GHz.
- **Caracteres estranhos na serial**: velocidade diferente de 115200.
- **Página não abre pelo IP**: aparelho em outra rede ou rede de visitantes.
- **`esp32-led.local` não abre**: Android antigo ou rede que bloqueia multicast
  (comum em redes de escola e de visitantes). Use o IP.
- **Página não abre (AP)**: dados móveis ligados; desligue e tente de novo.
- **LED da placa não acende**: algumas placas não têm LED no GPIO 2; use LED externo.
