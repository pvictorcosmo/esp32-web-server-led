/*
  Controle remoto de LED com ESP32 - versão mDNS
  ----------------------------------------------
  Igual à versão principal (Controle_LED_WiFi), com um acréscimo:
  o ESP32 anuncia um NOME na rede usando mDNS (multicast DNS).

  Em vez de procurar o IP no Monitor Serial, basta abrir:
      http://esp32-led.local/

  Como funciona: quando o navegador pede "esp32-led.local", o computador
  ou celular pergunta para a rede inteira (multicast 224.0.0.251, porta 5353)
  "quem é esp32-led.local?". O ESP32 responde com o próprio IP.
  Não precisa configurar nada no roteador.

  Onde funciona:
    - Windows 10/11, macOS, iPhone/iPad e Linux (com avahi): sim
    - Android: só em versões mais novas, depende do aparelho;
      se não abrir, use o IP mostrado no Monitor Serial

  Comandos: GET /H (liga), GET /L (desliga), GET / (página).
  Antes de gravar: troque NOME_DA_REDE e SENHA_DA_REDE (rede 2,4 GHz).
  Em sala com várias placas, mude NOME_MDNS para cada aluno
  (ex.: "esp32-ana" -> http://esp32-ana.local/).
*/

#include <WiFi.h>
#include <ESPmDNS.h>

// ---------- declaração de recursos ----------
const char* ssid      = "NOME_DA_REDE";
const char* password  = "SENHA_DA_REDE";
const char* NOME_MDNS = "esp32-led";   // vira http://esp32-led.local/

const int PINO_LED = 2;
const unsigned long TIMEOUT_WIFI_MS    = 20000;
const unsigned long TIMEOUT_CLIENTE_MS = 2000;

WiFiServer server(80);

bool ledLigado = false;
String ultimoComando = "nenhum";
unsigned long totalRequisicoes = 0;

// Página HTML (a mesma das outras versões e do simulador)
const char PAGINA[] PROGMEM = R"rawhtml(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 / GPIO 2</title>
<style>
:root{--bg:#f3f2ee;--fg:#191919;--mut:#86827a;--line:#dcd9d0;--led:#2a62e0}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--fg);font:15px/1.5 -apple-system,"Segoe UI",Helvetica,Arial,sans-serif;padding:48px 20px}
main{max-width:400px;margin:0 auto}
.m{font-family:ui-monospace,Menlo,Consolas,monospace;font-size:12.5px}
header{display:flex;justify-content:space-between;align-items:baseline;padding-bottom:10px;border-bottom:1px solid var(--fg)}
h1{font-size:14px;font-weight:600}
.st{display:flex;align-items:center;gap:20px;padding:48px 0 40px}
.dot{width:46px;height:46px;border-radius:50%;background:#d3d0c7}
.on .dot{background:var(--led);box-shadow:0 0 0 7px #2a62e01a}
.v{font-size:42px;font-weight:300;letter-spacing:-.02em;line-height:1}
.v+p{color:var(--mut);margin-top:6px}
nav{display:grid;grid-template-columns:1fr 1fr;border:1px solid var(--fg)}
nav a{padding:14px 16px;color:var(--fg);text-decoration:none}
nav a+a{border-left:1px solid var(--fg)}
nav a span{display:block;color:var(--mut)}
.on a.h,.off a.l{background:var(--fg);color:var(--bg)}
.on a.h span,.off a.l span{color:#a9a59c}
dl{display:grid;grid-template-columns:1fr auto;gap:7px 16px;margin-top:36px;padding-top:14px;border-top:1px solid var(--line)}
dt{color:var(--mut)}
footer{margin-top:44px;color:var(--mut);font-size:12.5px;max-width:34em}
</style>
</head>
<body class="{{CLASSE}}">
<main>
<header><h1>ESP32 &middot; controle do LED</h1><span class="m">{{IP}}</span></header>
<section class="st">
<div class="dot"></div>
<div><div class="v">{{ESTADO}}</div><p>GPIO 2 &middot; LED {{TEXTO}}</p></div>
</section>
<nav>
<a class="h" href="/H">Ligar<span class="m">GET /H</span></a>
<a class="l" href="/L">Desligar<span class="m">GET /L</span></a>
</nav>
<dl class="m">
<dt>&uacute;ltimo comando</dt><dd>{{ULTIMO}}</dd>
<dt>requisi&ccedil;&otilde;es atendidas</dt><dd>{{REQS}}</dd>
<dt>tempo ligado</dt><dd>{{UPTIME}}</dd>
<dt>servidor</dt><dd>HTTP, porta 80</dd>
</dl>
<footer>Cada bot&atilde;o &eacute; um link comum: o navegador faz um GET e o ESP32 responde com esta p&aacute;gina j&aacute; atualizada.</footer>
</main>
</body>
</html>
)rawhtml";

// ---------- funções auxiliares ----------
void conectarWiFi() {
  Serial.print("Conectando a ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(NOME_MDNS);
  WiFi.begin(ssid, password);

  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - inicio > TIMEOUT_WIFI_MS) {
      Serial.println();
      Serial.println("Nao conectou em 20 s. Confira nome/senha e se a rede e 2,4 GHz. Tentando de novo...");
      WiFi.disconnect();
      delay(1000);
      WiFi.begin(ssid, password);
      inicio = millis();
    }
  }

  Serial.println();
  Serial.println("Wi-Fi conectado");
  Serial.print("Endereco IP: ");
  Serial.println(WiFi.localIP());
}

void iniciarMDNS() {
  MDNS.end();  // caso esteja reiniciando depois de uma queda do Wi-Fi
  if (MDNS.begin(NOME_MDNS)) {
    MDNS.addService("http", "tcp", 80);   // anuncia o servidor web
    Serial.print("mDNS ativo: http://");
    Serial.print(NOME_MDNS);
    Serial.println(".local/");
  } else {
    Serial.println("Falha ao iniciar o mDNS. Use o endereco IP.");
  }
}

String formatarTempo(unsigned long ms) {
  unsigned long s = ms / 1000;
  char buf[12];
  snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", s / 3600, (s % 3600) / 60, s % 60);
  return String(buf);
}

void definirLed(bool ligar) {
  digitalWrite(PINO_LED, ligar ? HIGH : LOW);
  ledLigado = ligar;
  ultimoComando = ligar ? "GET /H" : "GET /L";
}

void enviarPagina(WiFiClient& client) {
  totalRequisicoes++;

  String html = String(PAGINA);
  html.replace("{{CLASSE}}", ledLigado ? "on" : "off");
  html.replace("{{ESTADO}}", ledLigado ? "HIGH" : "LOW");
  html.replace("{{TEXTO}}",  ledLigado ? "ligado" : "desligado");
  html.replace("{{ULTIMO}}", ultimoComando);
  html.replace("{{REQS}}",   String(totalRequisicoes));
  html.replace("{{UPTIME}}", formatarTempo(millis()));
  html.replace("{{IP}}",     String(NOME_MDNS) + ".local");

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html; charset=utf-8");
  client.println("Cache-Control: no-store");
  client.println("Connection: close");
  client.print("Content-Length: ");
  client.println(html.length());
  client.println();
  client.print(html);
}

void enviar404(WiFiClient& client) {
  client.println("HTTP/1.1 404 Not Found");
  client.println("Content-Length: 0");
  client.println("Connection: close");
  client.println();
}

// ---------- ETAPA 1: configuração ----------
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PINO_LED, OUTPUT);
  digitalWrite(PINO_LED, LOW);

  conectarWiFi();
  iniciarMDNS();

  server.begin();
  Serial.println("Servidor HTTP iniciado na porta 80");
  Serial.print("Abra no navegador: http://");
  Serial.print(NOME_MDNS);
  Serial.print(".local/  (ou http://");
  Serial.print(WiFi.localIP());
  Serial.println("/)");
}

// ---------- ETAPA 2: controle remoto ----------
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi desconectado, reconectando...");
    conectarWiFi();
    iniciarMDNS();
  }

  WiFiClient client = server.available();
  if (!client) return;

  Serial.println("Novo cliente");
  String linhaAtual = "";
  bool favicon = false;
  unsigned long inicio = millis();

  while (client.connected() && millis() - inicio < TIMEOUT_CLIENTE_MS) {
    if (client.available()) {
      char c = client.read();
      Serial.write(c);

      if (c == '\n') {
        if (linhaAtual.length() == 0) {
          // linha vazia: fim do cabeçalho HTTP, hora de responder
          if (favicon) enviar404(client);
          else         enviarPagina(client);
          break;
        } else {
          linhaAtual = "";
        }
      } else if (c != '\r') {
        linhaAtual += c;
      }

      if (linhaAtual.endsWith("GET /H")) definirLed(true);
      if (linhaAtual.endsWith("GET /L")) definirLed(false);
      if (linhaAtual.endsWith("GET /favicon.ico")) favicon = true;
    }
  }

  if (millis() - inicio >= TIMEOUT_CLIENTE_MS) {
    Serial.println("(timeout: cliente nao enviou a requisicao completa)");
  }

  delay(1);
  client.stop();
  Serial.println("Cliente desconectado");
  Serial.println();
}
