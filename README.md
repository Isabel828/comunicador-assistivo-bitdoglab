## Comunicador Assistivo

**Comunicação alternativa de baixo custo com BitDogLab: pedidos enviados ao celular do cuidador**

`C` · `Raspberry Pi Pico W (BitDogLab)` · `Pico SDK 2.1` · `Wi-Fi e lwIP` · `ntfy` · `Python 3.10+` · `Streamlit` · `50 testes automatizados aprovados`

[Instalação](#instalação-e-execução) · [Funcionamento](#funcionamento) · [Notificações](#notificações-no-celular) · [Painel](#painel-de-dados) · [Testes](#testes-automatizados)

<table>
  <tr>
    <th align="center">Navegação pelos pedidos</th>
    <th align="center">Ajuda urgente</th>
    <th align="center">Menu no display</th>
  </tr>
  <tr>
    <td><img src="docs/navegacao.gif" alt="Joystick percorrendo a lista e mudando o ícone da matriz" width="260" height="260"></td>
    <td><img src="docs/ajuda_urgente.gif" alt="Envio de ajuda urgente com alarme na placa" width="260" height="260"></td>
    <td><img src="docs/foto_menu.jpg" alt="Lista de pedidos no display OLED da placa" width="260" height="260"></td>
  </tr>
</table>

*Funcionamento real na BitDogLab. [Vídeo completo](docs/video_demonstracao.mp4) · [ícones de todos os pedidos](docs/icones_matriz.png).*

Dispositivo que permite a uma pessoa com dificuldade para falar escolher um pedido (água, banheiro, dor, frio, ajuda urgente) com o joystick da BitDogLab. A placa mostra o ícone do pedido na matriz de LEDs, emite um aviso sonoro e envia uma notificação pelo Wi-Fi para o celular do cuidador, com prioridade de acordo com a urgência. Os pedidos também são registrados no computador, e um painel mostra os padrões ao longo dos dias.

**Projeto autoral · Isabel Conceição Sousa**

### Sumário

- [Descrição do problema](#descrição-do-problema)
- [Como o projeto resolve](#como-o-projeto-resolve)
- [Objetivo do sistema](#objetivo-do-sistema)
- [Tecnologias](#tecnologias)
- [Hardware e pinagem](#hardware-e-pinagem)
- [Arquitetura](#arquitetura)
- [Estrutura de pastas](#estrutura-de-pastas)
- [Instalação e execução](#instalação-e-execução)
- [Funcionamento](#funcionamento)
- [Pedidos disponíveis](#pedidos-disponíveis)
- [Notificações no celular](#notificações-no-celular)
- [Protocolo de comunicação](#protocolo-de-comunicação)
- [Painel de dados](#painel-de-dados)
- [Validação na placa](#validação-na-placa)
- [Configuração](#configuração)
- [Decisões de projeto](#decisões-de-projeto)
- [Testes automatizados](#testes-automatizados)
- [Limitações e próximos passos](#limitações-e-próximos-passos)
- [Segurança e privacidade](#segurança-e-privacidade)

### Descrição do problema

Pessoas que perderam a fala ou a força para falar, como após um AVC, em casos de ELA, de autismo não verbal ou na recuperação de cirurgias, têm dificuldade para comunicar necessidades básicas. Pedir água, avisar que sentem dor ou chamar alguém durante a noite depende de o cuidador estar por perto. Os dispositivos de comunicação alternativa disponíveis no mercado costumam ser caros, e campainhas simples não dizem o que a pessoa precisa nem avisam quem está em outro cômodo.

### Como o projeto resolve

| Problema | Solução |
|---|---|
| A pessoa não consegue dizer o que precisa | Lista de pedidos no display, escolhidos com o joystick, sem precisar falar ou escrever |
| O cuidador está em outro cômodo ou fora de casa | Notificação no celular pelo Wi-Fi, com o nome da pessoa e o pedido; o celular toca quando ela chega |
| Uma campainha não diferencia sede de emergência | Cada pedido tem prioridade própria; a ajuda urgente chega como alerta máximo e aciona o alarme da placa |
| Dificuldade motora para navegar em menus | Atalho de emergência: segurar o botão B por 1 segundo envia ajuda urgente direto |
| Toques repetidos sem querer | O mesmo pedido não é enviado de novo por 4 segundos |
| A internet pode cair | Sem Wi-Fi, a placa avisa no display e no buzzer, e o alarme local da ajuda urgente continua funcionando |
| Falta de informação sobre a rotina de cuidado | Registro com data e hora e painel com os pedidos mais frequentes, os horários e os pedidos noturnos |
| Custo dos dispositivos comerciais | Usa apenas a placa BitDogLab e um serviço de notificações gratuito |

### Objetivo do sistema

- oferecer uma forma simples de comunicar necessidades básicas, sem fala;
- avisar o cuidador onde quer que ele esteja, pelo celular;
- diferenciar pedidos comuns de emergências;
- continuar alertando localmente quando não houver internet;
- registrar os pedidos para acompanhamento da rotina de cuidado.

### Tecnologias

| Camada | Tecnologia | Uso |
|---|---|---|
| Firmware | C (C11) e Raspberry Pi Pico SDK 2.1 | Programa da placa |
| Firmware | CYW43 e lwIP | Conexão Wi-Fi, DNS e cliente HTTP |
| Firmware | ADC | Leitura do joystick |
| Firmware | PIO | Matriz de LEDs WS2812 |
| Firmware | I2C | Display OLED SSD1306 |
| Firmware | PWM | Buzzer |
| Firmware | Memória flash | Armazena a rede e o tópico configurados |
| Notificações | ntfy (ntfy.sh) | Entrega das notificações no celular, sem cadastro |
| Painel | Python, pyserial, pandas | Configuração, registro e indicadores |
| Painel | Streamlit e Altair | Painel interativo |
| Qualidade | Testes em C, pytest e GitHub Actions | Testes e compilação automática a cada envio |

### Hardware e pinagem

Todos os componentes já estão na placa BitDogLab; não é necessário montar circuito.

| Componente | Pino | Função no projeto |
|---|---|---|
| Joystick (eixo vertical) | GPIO 26 (ADC 0) | Navegar pela lista |
| Botão do joystick | GPIO 22 | Enviar o pedido selecionado |
| Botão A | GPIO 5 | Enviar o pedido selecionado |
| Botão B | GPIO 6 | Segurado por 1 s: ajuda urgente |
| Display OLED SSD1306 | SDA 14 · SCL 15 (I2C1) | Lista de pedidos e mensagens |
| Matriz 5x5 WS2812 | GPIO 7 | Ícone do pedido selecionado |
| LED RGB | R 13 · G 11 · B 12 | Azul enviando, verde entregue, vermelho sem entrega |
| Buzzer A | GPIO 21 | Avisos sonoros e alarme de emergência |
| Wi-Fi | CYW43 do Pico W | Envio das notificações |

### Arquitetura

<img src="docs/arquitetura.png" alt="Arquitetura do Comunicador Assistivo" width="820">

### Estrutura de pastas

```
comunicador-assistivo-bitdoglab/
├── firmware/
│   ├── src/
│   │   ├── main.c             # Laço principal, telas, envio e configuração pela USB
│   │   ├── comunicador.c/.h   # Pedidos, navegação, controle de repetição e notificação (testável)
│   │   ├── notificacao.c/.h   # Wi-Fi, DNS e cliente HTTP (lwIP)
│   │   ├── configuracao.c/.h  # Gravação da configuração na memória flash
│   │   ├── joystick.c/.h      # Leitura do joystick
│   │   ├── display_oled.c/.h  # Driver do SSD1306 e fonte 5x7
│   │   ├── matriz_led.c/.h    # Ícones na matriz 5x5
│   │   ├── buzzer.c/.h        # Avisos sonoros por PWM
│   │   ├── ws2812.pio         # Programa PIO dos LEDs
│   │   ├── lwipopts.h         # Configuração da pilha TCP/IP
│   │   └── config.h           # Pinos e tempos
│   ├── tests/teste_comunicador.c  # Testes da lógica, executados no computador
│   ├── bin/comunicador.uf2        # Firmware compilado, pronto para gravar
│   └── CMakeLists.txt
├── painel/
│   ├── configurar.py          # Envia rede, senha e tópico para a placa
│   ├── diagnostico.py         # Lista redes, testa a conexão e envia notificação de teste
│   ├── coletar.py             # Registra os pedidos em CSV
│   ├── leitura.py             # Interpretação das mensagens e simulador
│   ├── analise.py             # Indicadores
│   ├── app.py                 # Painel Streamlit
│   └── tests/test_painel.py
├── dados/exemplo_semana_simulada.csv  # Uma semana de pedidos simulados
├── docs/                      # Imagens do README
├── .github/workflows/ci.yml   # Integração contínua
├── iniciar.bat                # Inicia registro e painel no Windows
└── requirements.txt
```

### Instalação e execução

**Pré-requisitos:** placa BitDogLab, cabo USB com dados, Python 3.10 ou superior, rede Wi-Fi de 2,4 GHz e o aplicativo **ntfy** no celular do cuidador (Android ou iPhone).

**1. Gravar o firmware**

O arquivo compilado está em `firmware/bin/comunicador.uf2`.

1. Segure o botão **BOOTSEL** da placa, conecte o cabo USB e solte o botão.
2. Copie `comunicador.uf2` para a unidade **RPI-RP2** que aparecer.

Com a placa já rodando um firmware feito com o Pico SDK, também é possível gravar sem apertar o BOOTSEL:

```bash
picotool reboot -f -u
picotool load -x firmware/bin/comunicador.uf2
```

**2. Instalar o painel**

```bash
git clone https://github.com/Isabel828/comunicador-assistivo-bitdoglab.git
cd comunicador-assistivo-bitdoglab
python -m venv venv
```

Windows: `.\venv\Scripts\Activate.ps1` · Linux/macOS: `source venv/bin/activate`

```bash
pip install -r requirements.txt
```

**3. Configurar o Wi-Fi e as notificações**

```bash
python painel/configurar.py
```

O programa pede o nome de quem vai usar o comunicador, mostra as redes Wi-Fi que a placa enxerga para você escolher pelo número (evitando erros de digitação no nome), pede a senha (que não aparece ao digitar) e sugere um tópico de notificação. A placa grava os dados na própria memória e reinicia. No celular do cuidador, abra o ntfy, toque em **+** e assine o tópico exibido.

Se o terminal não aceitar a digitação oculta da senha, use `python painel/configurar.py --mostrar-senha` e limpe a tela depois.

Se a placa não conectar, rode o diagnóstico:

```bash
python painel/diagnostico.py
```

Ele lista as redes que a placa enxerga, informa se o problema é senha incorreta, rede não encontrada (por exemplo, uma rede de 5 GHz) ou falha de conexão e, se conectar, envia uma notificação de teste ao celular.

**4. Registrar os pedidos e abrir o painel**

```bash
python painel/coletar.py
```

Em outro terminal:

```bash
python -m streamlit run painel/app.py
```

No Windows, o arquivo `iniciar.bat` abre os dois com um único comando. Sem a placa, gere dados de demonstração com `python painel/coletar.py --simular`.

O registro é opcional: as notificações chegam ao celular mesmo com a placa ligada apenas na bateria ou em um carregador.

### Funcionamento

1. **Inicialização:** a placa carrega a configuração da memória e conecta ao Wi-Fi. O display informa se a conexão deu certo; o indicador `W` no canto superior mostra que o Wi-Fi está ativo.
2. **Escolha:** inclinando o joystick para cima ou para baixo, a pessoa percorre a lista. O item selecionado fica destacado no display e seu ícone aparece na matriz de LEDs. Segurando o joystick inclinado, a lista avança sozinha a cada 0,45 s.
3. **Envio:** o botão A ou o clique no joystick envia o pedido. O LED fica azul, a placa bipa e o display mostra "Enviando ao cuidador".
4. **Confirmação:** se a notificação foi entregue ao servidor, o LED fica verde e o display mostra "Cuidador avisado". Se não houver internet, o LED fica vermelho, o display avisa e a placa emite três bipes longos.
5. **Emergência:** segurar o botão B por 1 segundo envia ajuda urgente de qualquer ponto da lista. Nesse caso, a placa também toca um alarme intermitente por 5 segundos e pisca a matriz em vermelho, para que quem estiver por perto ouça.

| Botão | Ação |
|---|---|
| Joystick para cima/baixo | Percorre a lista de pedidos |
| A ou clique no joystick | Envia o pedido selecionado |
| B segurado por 1 s | Envia ajuda urgente |

### Pedidos disponíveis

| Pedido | Mensagem no celular | Prioridade no ntfy |
|---|---|---|
| Água | Quero água | 3 (padrão) |
| Comida | Estou com fome | 3 |
| Banheiro | Preciso ir ao banheiro | 4 (alta) |
| Dor | Estou com dor | 4 |
| Frio | Estou com frio | 3 |
| Calor | Estou com calor | 3 |
| Mudar de posição | Quero mudar de posição | 3 |
| Estou bem | Estou bem, obrigado | 2 (baixa) |
| Ajuda urgente | AJUDA URGENTE! Venha agora. | 5 (urgente) |

Na escala do ntfy, a prioridade 5 é a máxima e a prioridade 2 chega sem som. Para que a ajuda urgente toque sem parar até ser vista, ative no aplicativo a opção descrita em [Notificações no celular](#notificações-no-celular). A lista fica em `firmware/src/comunicador.c` e pode ser adaptada a cada pessoa.

### Notificações no celular

A placa usa o [ntfy](https://ntfy.sh), um serviço de notificações de código aberto que não exige cadastro. Cada comunicador publica em um **tópico**, um nome que funciona como canal, e o celular do cuidador assina esse tópico no aplicativo.

Requisição enviada pela placa ao servidor (gerada pela função `montar_requisicao_ntfy`):

```http
POST / HTTP/1.1
Host: ntfy.sh
Content-Type: application/json
Content-Length: 107
Connection: close

{"topic":"donamaria-3fa9c2e1","title":"Dona Maria","message":"Quero água","priority":3,"tags":["droplet"]}
```

O título é o nome configurado, a mensagem é o pedido, e a etiqueta (`tags`) vira um ícone na notificação. Vários celulares podem assinar o mesmo tópico, por exemplo os de dois familiares.

**Ajustes no celular do cuidador (Android)**

| Ajuste | Onde fica | Efeito |
|---|---|---|
| Alerta contínuo | ntfy → ⋮ → Configurações → "Mantenha o alerta para a prioridade mais alta" | A ajuda urgente toca até a notificação ser aberta ou dispensada |
| Exceção no "Não perturbe" | Configurações do Android → Não perturbe → Apps → ntfy | O alerta toca mesmo à noite com o modo silencioso ativo |
| Som da prioridade máxima | Configurações do Android → Apps → ntfy → Notificações → Prioridade máxima | Permite escolher um som longo, de alarme |
| Bateria sem restrição | Configurações do Android → Apps → ntfy → Bateria | Evita atraso na entrega com o celular parado |

O aplicativo não emite som enquanto a tela do próprio tópico está aberta, e alguns celulares silenciam notificações durante a gravação de tela.

### Protocolo de comunicação

Pela USB serial, a placa envia uma linha por mensagem:

| Tipo | Formato | Exemplo |
|---|---|---|
| Pedido | `PEDIDO;numero;tempo_ms;codigo;prioridade;entrega` | `PEDIDO;12;3605200;DOR;4;OK` |
| Wi-Fi | `EVENTO;WIFI;situacao` (`CONECTADO`, `SENHA_INCORRETA`, `REDE_NAO_ENCONTRADA`, `FALHA`) | `EVENTO;WIFI;CONECTADO` |
| Configuração | `EVENTO;CFG_OK`, `EVENTO;CFG_ERRO`, `EVENTO;CONFIG_SALVA` | `EVENTO;CONFIG_SALVA` |
| Diagnóstico | `EVENTO;DIAG;REDE;ssid;sinal;canal`, `EVENTO;DIAG;CONEXAO;resultado` | `EVENTO;DIAG;CONEXAO;SENHA_INCORRETA` |

O campo `entrega` vale `OK` (aceito pelo servidor), `SEM_WIFI` ou `FALHA`. Para configurar, o computador envia `CFG_NOME=`, `CFG_SSID=`, `CFG_SENHA=`, `CFG_TOPICO=` e `CFG_SALVAR`, uma linha cada. O coletor acrescenta a data e a hora do computador, já que a placa não tem relógio.

### Painel de dados

<img src="docs/painel.png" alt="Painel de dados do Comunicador Assistivo" width="820">

| Indicador | Descrição |
|---|---|
| Pedidos e média por dia | Volume de pedidos no período |
| Ajuda urgente | Quantidade de emergências |
| Entregues no celular | Percentual de pedidos que chegaram ao cuidador |
| Pedido mais frequente | Necessidade mais comum |
| Pedidos por tipo e por hora | Distribuição ao longo do dia |
| Diagnóstico | Período mais movimentado e pedidos entre 22h e 6h |
| Histórico | Lista de todos os pedidos com data, hora e entrega |

**Exemplo com dados simulados** (`dados/exemplo_semana_simulada.csv`, uma semana de cuidado domiciliar):

| Indicador | Resultado |
|---|---|
| Pedidos | 76 em 7 dias (10,9 por dia) |
| Pedido mais frequente | Água |
| Período com mais pedidos | Tarde |
| Pedidos entre 22h e 6h | 23, principalmente banheiro |
| Ajuda urgente | 4 |
| Entregues no celular | 94,7% |

Indicadores como os pedidos noturnos ajudam a família e a equipe de saúde a planejar o cuidado, por exemplo, deixando água ao alcance ou ajustando o acompanhamento à noite.

### Validação na placa

O firmware foi gravado e testado em uma BitDogLab (Raspberry Pi Pico W):

| Verificação | Resultado |
|---|---|
| Navegação com o joystick | Lista percorrida nos dois sentidos, com o item destacado no display |
| Ícones na matriz | Ícone e cor de cada pedido exibidos ao selecioná-lo |
| Configuração pela USB | Rede e tópico gravados na memória flash pelo `configurar.py`, com reinício automático |
| Envio sem conexão | LED azul durante a tentativa e mensagem "Sem internet: alerta só na placa" |
| Ajuda urgente | Alarme intermitente de 5 segundos, com a matriz e o LED piscando em vermelho |
| Entrega no celular | Placa conectada a uma rede Wi-Fi doméstica de 2,4 GHz; a ajuda urgente chegou ao aplicativo ntfy no Android como alerta de prioridade máxima |
| Os nove pedidos | Todos recebidos no celular com o nome configurado, o ícone e a prioridade de cada pedido |
| Alerta no celular | O celular toca e vibra quando a notificação chega; com o alerta contínuo ativado no ntfy, a ajuda urgente continua tocando até a notificação ser aberta |

<img src="docs/icones_matriz.png" alt="Ícone de cada pedido na matriz 5x5" width="620">

| Notificação chegando | Aplicativo recebendo novos pedidos |
|:---:|:---:|
| <img src="docs/notificacao_celular.gif" alt="Notificação de ajuda urgente chegando ao celular do cuidador" width="300"> | <img src="docs/app_atualizando.gif" alt="Aplicativo ntfy aberto e atualizando com novos pedidos" width="300"> |

<img src="docs/pedidos_celular.png" alt="Os nove pedidos recebidos no aplicativo ntfy" width="720">

**Vídeo do fluxo completo:** navegação pelos pedidos, envio da ajuda urgente (LED azul ao enviar e verde ao entregar), alarme local da placa, notificação na tela de bloqueio e abertura do aplicativo no celular (24 s).

<table>
  <tr>
    <td><img src="docs/video_placa_celular.gif" alt="Navegação, envio da ajuda urgente, alarme da placa e notificação no celular" width="360" height="360"></td>
    <td><img src="docs/fluxo_pedido.png" alt="Fluxo de um pedido: escolha, envio pelo Wi-Fi, celular toca e confirmação na placa" width="360" height="360"></td>
  </tr>
</table>

[Baixar o vídeo em MP4, com o som do alarme](https://github.com/Isabel828/comunicador-assistivo-bitdoglab/raw/main/docs/video_placa_celular.mp4)

### Configuração

Parâmetros em `firmware/src/config.h`:

| Parâmetro | Padrão | Descrição |
|---|---|---|
| `ZONA_MORTA_JOYSTICK` | 700 | Inclinação mínima do joystick para mover (0 a 2048) |
| `INTERVALO_REPETICAO_MS` | 450 | Intervalo de avanço com o joystick segurado |
| `INVERTER_EIXO_Y` | 0 | Use 1 se o joystick estiver navegando no sentido contrário |
| `INTERVALO_MINIMO_MS` | 4000 | Tempo em que o mesmo pedido não é reenviado |
| `DURACAO_ALARME_URGENTE_MS` | 5000 | Duração do alarme local da ajuda urgente |
| `SERVIDOR_NTFY` | ntfy.sh | Servidor de notificações (pode ser um servidor próprio) |
| `TEMPO_LIMITE_WIFI_MS` | 10000 | Tempo de cada tentativa de conexão; a placa testa WPA2, WPA2/WPA, WPA3/WPA2 e WPA |

A rede, a senha, o tópico e o nome não ficam no código: são definidos com `configurar.py` e gravados na memória flash da placa. Para apagar, envie `CFG_APAGAR` pela USB.

### Decisões de projeto

| Decisão | Motivo |
|---|---|
| Configuração pela USB, gravada na flash | A senha do Wi-Fi não fica no código-fonte nem no GitHub, e trocar de rede não exige recompilar |
| ntfy em vez de e-mail ou aplicativo próprio | Gratuito, sem cadastro, com prioridade de notificação e aplicativo para Android e iPhone |
| Corpo da notificação em JSON | Permite acentos no nome e na mensagem, que não podem ir em cabeçalhos HTTP |
| Cliente HTTP próprio com lwIP | Envio direto da placa, sem depender do computador ligado |
| Prioridade por tipo de pedido | Diferencia sede de emergência no celular do cuidador |
| Alarme local na ajuda urgente | Funciona mesmo sem internet e alerta quem estiver por perto |
| Atalho de emergência no botão B | Reduz o esforço em momentos críticos; exigir 1 s evita disparos por toque acidental |
| Bloqueio de repetição por 4 s | Evita notificações duplicadas por toque duplo ou tremor |
| Lógica isolada em `comunicador.c` | Navegação, notificação e configuração podem ser testadas no computador |
| Data e hora adicionadas pelo computador | A placa não tem relógio; o registro fica com horário real |
| Registro real fora do Git | O arquivo `dados/pedidos.csv` contém dados de saúde e está no `.gitignore` |

### Testes automatizados

| Conjunto | Comando | Resultado |
|---|---|---|
| Lógica do comunicador (C, no computador) | `gcc -Ifirmware/src firmware/tests/teste_comunicador.c firmware/src/comunicador.c -o teste && ./teste` | 41 testes, 41 aprovados |
| Painel (Python) | `python -m pytest painel/tests` | 9 testes, 9 aprovados |
| Compilação do firmware | `cmake --build firmware/build` | Compila sem avisos com `-Wall -Wextra` |

Os testes em C verificam a lista de pedidos, a navegação circular, a zona morta e a repetição do joystick, o bloqueio de toque duplo, o escape de texto em JSON, a montagem da requisição (incluindo o `Content-Length` e acentos em UTF-8), a leitura da resposta HTTP e a validação da configuração (senhas com `=` e `;`, tópicos curtos ou com espaço e campos longos demais). Os testes em Python verificam a interpretação das mensagens, a correspondência entre os pedidos do painel e do firmware, os indicadores, o simulador e o gerador de tópicos. O GitHub Actions executa os testes e compila o firmware a cada envio.

### Limitações e próximos passos

**Limitações**

- A placa só confirma que o servidor recebeu a notificação, não que o cuidador a leu.
- A conexão com o servidor é feita por HTTP, sem criptografia.
- O Pico W conecta apenas a redes Wi-Fi de 2,4 GHz.

**Próximos passos**

- Confirmação de leitura: o cuidador responde no celular e a placa mostra "Cuidador a caminho".
- Envio por HTTPS (TLS com mbedTLS).
- Modo de varredura automática com um único botão, para pessoas com movimentos muito limitados.
- Pedidos e ícones personalizados pelo painel, sem recompilar.
- Lembrete ao cuidador quando um pedido de prioridade alta não for atendido.

### Segurança e privacidade

- A senha do Wi-Fi é digitada sem aparecer na tela, enviada direto para a placa e não é salva no computador nem no repositório.
- No ntfy público, qualquer pessoa que souber o nome do tópico pode ler as notificações. Por isso, `configurar.py` gera um tópico com uma parte aleatória e não deve ser divulgado. Para mais controle, o ntfy permite usar um servidor próprio com senha.
- As notificações contêm apenas o nome configurado e o tipo de pedido.
- O registro real de pedidos (`dados/pedidos.csv`) não é versionado; os dados do repositório são simulados.
- O comunicador é um apoio à comunicação e não substitui sistemas de emergência médica.

### Autora

Isabel Conceição Sousa · Engenharia da Computação (UFMA) · Especialização em Ciência de Dados e IA
[LinkedIn](https://www.linkedin.com/in/isabel-sousa-49b588197) · [GitHub](https://github.com/Isabel828)

### Licença

Distribuído sob a licença MIT. Veja o arquivo [LICENSE](LICENSE).
