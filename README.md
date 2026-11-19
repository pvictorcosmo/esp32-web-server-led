# Controle remoto de LED com ESP32 via Wi-Fi

Servidor web no ESP32 que liga e desliga o LED do GPIO 2 pelo navegador
(`GET /H` liga, `GET /L` desliga), com simulador em Python para testar sem a placa.

![Página de controle](docs/prints/fig2_pagina_celular.png)

```
├── esp32/
│   ├── Controle_LED_WiFi/Controle_LED_WiFi.ino   versão principal (conecta no roteador)
│   └── Controle_LED_AP/Controle_LED_AP.ino       versão AP (ESP32 cria a própria rede)
├── simulador/
│   ├── simulador_esp32.py                          "ESP32 de mentira" no computador
│   └── pagina.html                                 a página que o ESP32 envia
└── docs/
    ├── RELATORIO.md                                relatório (também em .docx)
    ├── Relatorio_ESP32_Web_Server.docx
    ├── Roteiro_Aplicacao_Web_Server_ESP32.docx     roteiro da atividade
    └── prints/                                     capturas usadas no relatório
```

Relatório: [docs/RELATORIO.md](docs/RELATORIO.md)

As duas versões usam a mesma página, o mesmo servidor e os mesmos comandos.
Só muda a forma de entrar na rede.

| | Versão principal (STA) | Versão AP |
|---|---|---|
| Rede | a do roteador | o ESP32 cria "ESP32-LED" |
| Precisa de nome/senha do roteador no código | sim | não |
| Endereço | aparece no Monitor Serial | sempre `192.168.4.1` |
| Celular tem internet enquanto usa | sim | não |
| Segue o documento ao pé da letra | sim | é uma extensão |

## Comandos (iguais nas duas)

| Requisição | Ação        | GPIO 2 |
|------------|-------------|--------|
| `GET /H`   | liga o LED  | HIGH (3,3 V) |
| `GET /L`   | desliga     | LOW (0 V) |
| `GET /`    | só a página | sem alteração |

---

## 1. Testar sem o ESP32 (VS Code)

Precisa só do Python 3, sem bibliotecas extras.

1. VS Code → File → Open Folder → pasta `esp32-led`.
2. Terminal (Ctrl + ') :
   ```
   cd simulador
   python simulador_esp32.py          # versão principal
   python simulador_esp32.py --ap     # versão AP
   ```
   No Windows, se não funcionar, use `py`; no Mac/Linux, `python3`.
3. Abra `http://localhost:8080/` e use Ligar/Desligar.
4. O terminal é o Monitor Serial: mostra cada requisição, `● GPIO 2 = HIGH`
   e "Cliente desconectado". Ctrl + C encerra.

Na versão AP o simulador imprime as mesmas mensagens da placa (nome da rede,
senha, IP 192.168.4.1), mas no computador o acesso continua por `localhost`.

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

## 4. Versão AP

1. Abrir `Controle_LED_AP.ino`. Não precisa mudar nada.
   (Em sala, troque `NOME_REDE_AP` por um nome por aluno, ex. `ESP32-LED-Ana`.)
2. Gravar e abrir o Monitor Serial em 115200.
3. No celular: Wi-Fi → **ESP32-LED**, senha **esp32led**.
4. Abrir `http://192.168.4.1/`.

Se o celular avisar "sem internet", escolha **manter conectado**.
Se a página não abrir, desligue os dados móveis (o celular pode estar
mandando a requisição pelo 4G).

LED externo (as duas versões): GPIO 2 → resistor 220–330 Ω → perna longa do
LED; perna curta no GND.

---

## 5. Pseudocódigo da versão AP

Muda só a etapa 1. A etapa 2 é idêntica à do documento.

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
  (igual ao pseudocódigo do documento, com timeout de 2 s por cliente)

  CONFIGURAR_SISTEMA
  EXECUTAR_CONTROLE
FIM_ALGORITMO
```

## 6. Fluxo da versão AP

```
INÍCIO
  → Configurar GPIO 2 como saída
  → Criar rede Wi-Fi "ESP32-LED"        (na principal: conectar à rede)
  → Iniciar servidor HTTP (porta 80)
  → Aguardar requisição de cliente  ←─────────────┐
  → Recebeu comando?  não → volta                 │
        sim → GET /H ?  sim → GPIO 2 = HIGH       │
                        não → se GET /L → LOW     │
  → Enviar resposta HTML e encerrar conexão ──────┘
```

## 7. Correspondência pseudocódigo → Arduino

| Operação | Versão principal | Versão AP |
|---|---|---|
| Iniciar serial | `Serial.begin(115200)` | igual |
| Configurar pino de saída | `pinMode(2, OUTPUT)` | igual |
| Modo do Wi-Fi | `WiFi.mode(WIFI_STA)` | `WiFi.mode(WIFI_AP)` |
| Entrar na rede | `WiFi.begin(ssid, password)` | `WiFi.softAP(nome, senha)` |
| Verificar conexão | `WiFi.status()` | retorno de `WiFi.softAP()` |
| Obter IP | `WiFi.localIP()` | `WiFi.softAPIP()` |
| Iniciar servidor | `server.begin()` | igual |
| Verificar cliente | `server.available()` | igual |
| Ler caractere | `client.read()` | igual |
| Identificar comando | `linhaAtual.endsWith()` | igual |
| Ligar / desligar LED | `digitalWrite(2, HIGH/LOW)` | igual |
| Enviar página | `client.print()` / `println()` | igual |
| Encerrar conexão | `client.stop()` | igual |

## 8. Fases da atividade

| Fase | Versão principal | Versão AP |
|---|---|---|
| 1. Conectividade | conectar ao roteador e mostrar o IP | criar a rede e mostrar o IP |
| 2. Servidor web | página abre no navegador | igual |
| 3. Saída digital | /H liga, /L desliga | igual |
| 4. Validação | LED + Monitor Serial, celular na rede da escola | LED + Monitor Serial, celular na rede do ESP32 |

## 9. Melhorias em relação ao arquivo original (seção 8 do documento)

- Cabeçalhos HTTP completos (`200 OK`, `Content-Type`, `Content-Length`, `Connection: close`).
- Timeout de 2 s por cliente: não fica preso em conexão parada.
- Versão principal: timeout de 20 s por tentativa de Wi-Fi e reconexão automática.
- `/favicon.ico` recebe 404 em vez da página inteira.
- Página com botões e estado atual do LED no lugar de links de texto.
- Versão AP: dispensa roteador e senha da rede (o documento observa que o original não cria rede própria).

## Problemas comuns

- **Só pontos no Monitor Serial (principal)**: senha errada ou rede 5 GHz.
- **Caracteres estranhos na serial**: velocidade diferente de 115200.
- **Página não abre (principal)**: aparelho em outra rede ou rede de visitantes.
- **Página não abre (AP)**: dados móveis ligados; desligue e tente de novo.
- **LED da placa não acende**: algumas placas não têm LED no GPIO 2; use LED externo.
