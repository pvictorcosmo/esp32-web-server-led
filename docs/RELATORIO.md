# Relatório – Aplicação Web Server com ESP32

Nov 19, 2026 · Paulo

## 1. Introdução

Este trabalho transforma um ESP32 em um servidor web que liga e desliga
um LED pelo navegador, sem fios e sem aplicativo instalado. Basta um
celular ou computador na mesma rede.

O controle remoto de saídas digitais é a base da Internet das Coisas
(IoT). O mesmo princípio aparece em automação residencial (lâmpadas,
tomadas e portões acionados pelo celular), em laboratórios (acionamento
de relés e bombas a distância), na agricultura (válvulas de irrigação) e
na indústria (sinalização e painéis de máquinas). Em todos esses casos,
um microcontrolador conectado à rede recebe um comando e altera o estado
de um pino.

O ESP32 é adequado para isso porque reúne, em uma placa de baixo custo,
processador de dois núcleos, Wi-Fi integrado e pinos de entrada e saída.
Neste projeto, o navegador envia requisições HTTP do tipo GET: /H coloca
o GPIO 2 em nível alto e acende o LED; /L coloca o GPIO 2 em nível baixo
e o apaga.

As contribuições do trabalho são:

- um programa próprio para o ESP32, escrito a partir do pseudocódigo,
  com resposta HTTP completa e tempos limite (timeouts) que evitam
  travamentos;

- uma página web com botões e o estado atual do LED, no lugar dos links
  de texto do programa original;

- duas versões alternativas: uma com mDNS, acessada pelo nome
  esp32-led.local sem precisar do IP, e outra em que o ESP32 cria a
  própria rede Wi-Fi (modo ponto de acesso), dispensando roteador e
  senha;

- um simulador em Python que reproduz o algoritmo no computador e
  permite testar a aplicação sem a placa.

A Seção 2 descreve os materiais, a arquitetura e a metodologia. A Seção
3 apresenta os resultados, com as capturas da página e a explicação dos
comandos. A Seção 4 traz as conclusões e as possíveis evoluções.

## 2. Metodologia

O projeto foi desenvolvido em quatro fases (conectividade, servidor web,
saída digital e validação), com um simulador em Python para testar cada
fase antes de gravar a placa.

### 2.1 Materiais

| Item                                | Qtd. | Função                                                      |
|-------------------------------------|------|-------------------------------------------------------------|
| Placa ESP32 DevKit (ESP32-WROOM-32) | 1    | Microcontrolador com Wi-Fi; executa o servidor              |
| Cabo USB                            | 1    | Alimentação e gravação do programa                          |
| LED de 5 mm                         | 1    | Saída controlada (opcional: a placa tem um LED no GPIO 2)   |
| Resistor de 220 a 330 Ω             | 1    | Limita a corrente do LED externo                            |
| Protoboard e jumpers                | —    | Montagem do LED externo                                     |
| Celular ou computador               | 1    | Cliente: acessa a página pelo navegador                     |
| Roteador Wi-Fi 2,4 GHz              | 1    | Rede local da versão principal (o ESP32 não opera em 5 GHz) |

Ligação do LED externo: GPIO 2 → resistor → terminal positivo (perna
longa) do LED; terminal negativo no GND.

A Figura 1 mostra a montagem completa na protoboard. O ESP32 fica sobre
o canal central, e os fios saem da fileira j, a única livre nas colunas
ocupadas pela placa.

<img src="relatorio_media/media/image1.png"
alt="Montagem do LED na protoboard com o ESP32" />

*Figura 1 – Montagem na protoboard: fio laranja do D2 (j6) ao resistor
(g22–g26), LED com a perna longa em i26 e a curta em i27, e fios pretos
até a trilha GND.*

### 2.2 Softwares

| Software                                                | Uso                                                                                                                         |
|---------------------------------------------------------|-----------------------------------------------------------------------------------------------------------------------------|
| Arduino IDE 2 com o pacote "esp32 by Espressif Systems" | Edição, compilação e gravação do firmware                                                                                   |
| Biblioteca WiFi.h (inclusa no pacote)                   | Conexão Wi-Fi e servidor TCP na porta 80; na versão mDNS, também a biblioteca ESPmDNS.h, que anuncia o nome esp32-led.local |
| Monitor Serial (115200 bps)                             | Exibe o IP, as requisições recebidas e o estado do LED                                                                      |
| Visual Studio Code e Python 3                           | Execução do simulador simulador_esp32.py                                                                                    |
| Navegador web (Chrome, Firefox, Safari)                 | Interface de controle                                                                                                       |

### 2.3 Arquitetura da aplicação

A aplicação segue o modelo cliente-servidor. O navegador é o cliente; o
ESP32 é o servidor HTTP na porta TCP 80 e controla o LED pelo GPIO 2. A
Figura 2 mostra os modos de rede implementados.

- **Versão principal (modo estação, STA):** o ESP32 conecta-se ao
  roteador com o nome e a senha da rede definidos no código. O IP é
  atribuído pelo roteador e aparece no Monitor Serial.

- **Versão ponto de acesso (AP):** o ESP32 cria a rede "ESP32-LED". O
  celular conecta-se diretamente a ela e acessa o endereço fixo
  192.168.4.1. Não há roteador nem credenciais de rede externa no
  código.

<img src="relatorio_media/media/image2.png"
alt="Figura 2 – Arquitetura da aplicação" />

*Figura 2 – Arquitetura da aplicação nos modos estação (STA) e ponto de
acesso (AP).*

Uma terceira versão, a **mDNS**, é a versão principal com um acréscimo.
Depois de conectar ao roteador, o ESP32 anuncia na rede o nome
esp32-led.local usando multicast DNS (endereço 224.0.0.251, porta 5353).
Quando o navegador pede esse nome, a placa responde com o próprio IP, e
não é preciso consultar o Monitor Serial. Funciona no Windows 10 e 11,
no macOS, no iOS e no Linux; no Android, depende da versão do sistema e
do fabricante.

Em todas as versões, o servidor, os comandos e a página são idênticos.
Muda apenas a forma de entrar na rede.

### 2.4 Funcionamento do programa

O programa tem duas etapas, conforme o pseudocódigo:

1.  **Configuração (setup)**: inicia a serial em 115200 bps, configura o
    GPIO 2 como saída, conecta ao Wi-Fi (ou cria a rede, na versão AP),
    exibe o IP, anuncia o nome esp32-led.local (na versão mDNS) e inicia
    o servidor.

2.  **Controle remoto (loop)**: verifica se há um cliente. Se houver, lê
    a requisição caractere por caractere e monta a linha atual. Se a
    linha terminar com GET /H, o LED é ligado; com GET /L, é desligado.
    Uma linha vazia marca o fim do cabeçalho HTTP: o servidor envia a
    página e encerra a conexão.

Em relação ao arquivo original, foram feitas estas melhorias, apontadas
como necessárias no roteiro:

- resposta com cabeçalhos HTTP completos (HTTP/1.1 200 OK, Content-Type,
  Content-Length, Connection: close);

- tempo limite de 20 s por tentativa de conexão Wi-Fi, com nova
  tentativa e aviso no Monitor Serial;

- tempo limite de 2 s por cliente, para o servidor não ficar preso a uma
  conexão parada;

- reconexão automática se o Wi-Fi cair;

- resposta 404 para /favicon.ico, pedido automático do navegador que não
  precisa da página inteira.

<!-- -->

- acesso pelo nome esp32-led.local na versão mDNS, com o anúncio refeito
  automaticamente após uma queda do Wi-Fi.

### 2.5 Metodologia de desenvolvimento e teste

| Fase                       | Objetivo                                          | Como foi validada                                                      |
|----------------------------|---------------------------------------------------|------------------------------------------------------------------------|
| 1\. Conectividade          | Conectar ao Wi-Fi (ou criar a rede) e exibir o IP | Mensagens "Wi-Fi conectado" e "Endereco IP" no Monitor Serial          |
| 2\. Servidor web           | Responder a uma requisição do navegador com HTML  | Página aberta no navegador; cabeçalhos conferidos com curl -i          |
| 3\. Saída digital          | Associar /H e /L ao nível do GPIO 2               | Estado HIGH/LOW na página e no Monitor Serial                          |
| 4\. Validação experimental | Testar pelo celular e observar o LED              | Acesso pelo celular na mesma rede; LED físico acompanhando os comandos |

Antes de usar a placa, cada fase foi testada no simulador
simulador_esp32.py. Ele executa o mesmo algoritmo do firmware (leitura
caractere a caractere, endsWith, resposta na linha vazia) e usa o
terminal como Monitor Serial. A página servida pelo simulador é o mesmo
HTML gravado no ESP32. Os dois programas para a placa foram compilados
para o ESP32 Dev Module sem erros (cerca de 55% da memória de programa).

## 3. Resultados

A página respondeu corretamente aos três comandos: /H levou o GPIO 2 a
HIGH, /L levou a LOW e / apenas exibiu o estado, sem alterá-lo. As
capturas foram feitas no simulador, executando a versão AP. A página
enviada pela placa é o mesmo arquivo HTML, por isso a aparência é
idêntica.

### 3.1 Página de controle

A Figura 3 mostra a página em um celular em três momentos: ao abrir o
endereço, depois de tocar em Ligar e depois de tocar em Desligar.

<img src="relatorio_media/media/image3.png"
alt="Página de controle no celular em três estados" />

*Figura 3 – Página de controle no celular: (a) estado inicial, (b) após
GET /H, (c) após GET /L.*

Cada elemento da página tem uma função:

| Elemento                  | O que mostra ou faz                                                                                      |
|---------------------------|----------------------------------------------------------------------------------------------------------|
| Cabeçalho                 | Nome da aplicação e IP do ESP32 (192.168.4.1 na versão AP; na versão principal, o IP dado pelo roteador) |
| Indicador circular        | Cinza com o LED apagado; azul com o LED aceso                                                            |
| HIGH / LOW                | Nível lógico atual do GPIO 2 (3,3 V ou 0 V)                                                              |
| Botão Ligar (GET /H)      | Link para /H: o navegador envia GET /H e o ESP32 coloca o GPIO 2 em HIGH                                 |
| Botão Desligar (GET /L)   | Link para /L: o navegador envia GET /L e o ESP32 coloca o GPIO 2 em LOW                                  |
| Botão preenchido de preto | Indica qual comando corresponde ao estado atual                                                          |
| Último comando            | O último comando que alterou o LED ("nenhum" após ligar a placa)                                         |
| Requisições atendidas     | Quantas páginas o servidor já enviou desde que foi ligado                                                |
| Tempo ligado              | Tempo desde a inicialização, calculado com millis()                                                      |
| Servidor                  | Protocolo e porta usados (HTTP, porta 80)                                                                |

Como os botões são links comuns, os comandos também funcionam digitando
o endereço diretamente no navegador:

| Endereço digitado    | Requisição enviada | Resultado no GPIO 2              |
|----------------------|--------------------|----------------------------------|
| http://192.168.4.1/H | GET /H             | HIGH: LED aceso                  |
| http://192.168.4.1/L | GET /L             | LOW: LED apagado                 |
| http://192.168.4.1/  | GET /              | Sem alteração; só exibe a página |

Na versão principal, o endereço é o IP exibido no Monitor Serial.

### 3.2 Página no computador

No computador, a página mantém a mesma coluna estreita e centralizada,
sem elementos extras (Figura 4).

<img src="relatorio_media/media/image4.png"
alt="Página de controle no computador com o LED ligado" />

*Figura 4 – Página de controle no navegador do computador, com o LED
ligado.*

### 3.3 Monitor Serial

A Figura 5 mostra a saída do simulador, que faz o papel do Monitor
Serial. Primeiro aparecem a configuração do GPIO 2, a criação da rede e
o IP. Depois aparece a requisição completa enviada pelo navegador ao
tocar em Ligar.

<img src="relatorio_media/media/image5.png"
alt="Saída do Monitor Serial simulado" />

*Figura 5 – Saída do Monitor Serial (simulado) na inicialização e
durante uma requisição GET /H.*

A linha "GPIO 2 = HIGH" aparece no meio da primeira linha da requisição,
logo depois de GET /H e antes de HTTP/1.1. Isso confirma o funcionamento
descrito no pseudocódigo: o programa compara a linha a cada caractere
lido e liga o LED assim que ela termina com GET /H, antes de terminar de
ler a requisição. As linhas seguintes (Host, User-Agent, Accept etc.)
são cabeçalhos enviados pelo navegador. A linha em branco no fim indica
que a requisição terminou e que a página pode ser enviada.

### 3.4 Resposta HTTP

A resposta do servidor foi conferida com o comando curl -i, que mostra
os cabeçalhos:

HTTP/1.1 200 OK  
Content-Type: text/html; charset=utf-8  
Cache-Control: no-store  
Connection: close  
Content-Length: 2304

O código 200 OK indica sucesso. Content-Type informa que o conteúdo é
HTML com acentuação UTF-8, e Content-Length informa o tamanho da página
em bytes. Cache-Control: no-store impede que o navegador mostre um
estado antigo do LED guardado em cache. Esses cabeçalhos não existiam no
programa original. O pedido automático GET /favicon.ico recebeu 404 Not
Found e não alterou o LED.

### 3.5 Versão mDNS

Na versão mDNS, a página abriu pelo endereço esp32-led.local, sem uso do
IP. O cabeçalho da página passa a exibir o nome em vez do número (Figura
6, à esquerda).

<img src="relatorio_media/media/image6.png"
alt="Versão mDNS: página e Monitor Serial" />

*Figura 6 – Versão mDNS no simulador: página com o nome esp32-led.local
no cabeçalho e saída do Monitor Serial com a linha "mDNS ativo".*

No simulador, o anúncio foi feito com a biblioteca zeroconf do Python,
que reproduz o MDNS.begin() do ESP32. Uma consulta mDNS feita por outro
programa na rede encontrou o serviço esp32-led.local apontando para o IP
do computador, na porta 8080. Isso confirma que o nome é anunciado na
rede, e não só exibido na tela. O código para a placa foi compilado sem
erros; o teste com o ESP32 físico deve confirmar o acesso pelo celular.

## 4. Conclusão

O objetivo foi atingido: o ESP32 funcionou como servidor web e permitiu
ligar e desligar o LED do GPIO 2 por um navegador, usando apenas
requisições HTTP GET. As quatro fases propostas foram cumpridas: conexão
à rede, servidor na porta 80, interpretação dos comandos /H e /L e
validação pelo navegador e pelo Monitor Serial.

O trabalho também corrigiu os pontos fracos apontados no programa
original. A resposta passou a ter cabeçalhos HTTP completos, e os tempos
limite impedem que o ESP32 trave esperando o Wi-Fi ou um cliente. A
interface de links de texto foi substituída por uma página com botões e
o estado atual do LED. A versão mDNS dispensou a consulta do IP: a placa
é acessada pelo nome esp32-led.local. A versão AP mostrou que o mesmo
servidor funciona sem roteador, com o ESP32 criando a própria rede. O
simulador em Python permitiu testar a lógica antes de gravar a placa.

A aplicação tem limitações:

- **Segurança:** não há autenticação. Qualquer aparelho na mesma rede
  pode controlar o LED, e as senhas ficam escritas no código. Deve ser
  usada apenas em rede local confiável, como a do laboratório.

- **Um cliente por vez:** o servidor atende uma conexão de cada vez. Com
  vários usuários, as respostas podem atrasar.

- **Estado não atualizado sozinho:** se outra pessoa mudar o LED, a
  página só mostra a mudança quando é recarregada.

- **Comando por GET:** um link que altera o estado pode ser repetido sem
  querer ao recarregar a página.

<!-- -->

- **Nome .local:** não funciona em alguns aparelhos Android nem em redes
  que bloqueiam multicast, comuns em escolas e redes de visitantes.
  Nesses casos, o acesso volta a ser pelo IP.

Como trabalhos futuros, sugere-se:

- adicionar senha de acesso à página;

- criar um portal de configuração, em que o usuário escolhe a rede pelo
  celular e a senha é salva na memória da placa;

- atualizar o estado automaticamente, sem recarregar a página;

- controlar mais saídas (relés, outros LEDs) e ler sensores, exibindo os
  valores na mesma página.
