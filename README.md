# Alarme Anti-Intrusão 🚨

Este repositório contém o código-fonte completo e a documentação do protótipo de um sistema de segurança residencial integrado. O projeto combina hardware baseado na plataforma Arduino com monitoramento ativo por múltiplos sensores e uma interface de controle desenvolvida em C# via comunicação serial/Bluetooth.

O sistema foi desenvolvido como parte de um projeto acadêmico de Engenharia no IFSC (Instituto Federal de Santa Catarina).

## 📌 Funcionalidades

* **Detecção Multi-Sensor:** Monitoramento simultâneo utilizando sensores Ultrassônico (distância/aproximação), Magnético (abertura de portas/janelas) e Infravermelho/PIR (presença).
* **Controle de Acesso por RFID:** Arme e desarme seguro do sistema físico utilizando tags/cartões autenticados através do leitor MFRC522.
* **Interface Bluetooth:** Menu interativo trafegado via terminal Bluetooth para comandos remotos de arme, desarme e monitoramento de logs.
* **Indicadores Visuais e Sonoros:** Feedback em tempo real do estado do alarme utilizando LEDs dedicados (Verde: Seguro; Laranja: Alerta/Aproximação; Vermelho: Disparado) e um Buzzer sonoro.
* **Sistema de Log Temporal:** Registro interno de data e horário para marcação dos eventos gerados pelos sensores e acessos.

---

## 🛠️ Componentes Utilizados (Hardware)

* 1x Arduino Uno (ou placa compatível)
* 1x Leitor RFID MFRC522
* 1x Módulo Bluetooth HC-05 (ou similar)
* 1x Sensor Ultrassônico HC-SR04
* 1x Sensor de Presença Infravermelho (PIR)
* 1x Sensor Magnético de Contato (Switch)
* 3x LEDs (Verde, Laranja e Vermelho)
* 1x Buzzer Ativo/Passivo
* Resistores, protoboard e jumpers para conexões

---

## 💻 Estrutura do Software

O firmware foi estruturado em linguagem C++ na Arduino IDE de maneira modularizada através dos seguintes blocos principais:

1.  `loop()`: Gerencia a máquina de estados do sistema (Desarmado, Armado/Monitorando, Disparado) e a varredura contínua dos sensores.
2.  `verificarRFID()`: Realiza a leitura e a validação do UID das tags para controle de acesso físico.
3.  `lerBluetooth()` / `verificarConexaoBluetooth()`: Processa os comandos recebidos e gerencia a conexão da interface móvel/computador.
4.  Funções de disparo e controle (`armarSistema()`, `desarmarSistema()`, `dispararAlarme()`).

---

## 🚀 Como Executar o Projeto

### Pré-requisitos
Para compilar o código do Arduino, você precisará instalar as seguintes bibliotecas diretamente pelo Gerenciador de Bibliotecas da Arduino IDE:
* `MFRC522` (por GitHubCommunity / official)
* `SoftwareSerial` (Nativa)
* `SPI` (Nativa)

### Passos para Upload
1.  Baixe ou clone este repositório:
    ```bash
    git clone [https://github.com/SEU_USUARIO/alarme-anti-intrusao.git](https://github.com/SEU_USUARIO/alarme-anti-intrusao.git)
    ```
2.  Abra o arquivo principal do código (ex: `alarme_anti_intrusao.ino`) na **Arduino IDE**.
3.  No arquivo, caso necessário, atualize as tags registradas na matriz `tagsMestres` com o UID do seu chaveiro/cartão RFID:
    ```cpp
    String tagsMestres[qtdTags] = {
      "f1 14 99 04", // Substitua pelo ID da sua tag
      "0d 9e db 05"  
    };
    ```
4.  Selecione a placa correspondente (ex: Arduino Uno) e a porta COM correta.
5.  Clique em **Carregar (Upload)**.

---

## 📝 Vinculação Acadêmica

Este repositório está vinculado e documentado como material complementar no artigo técnico do protótipo:
* **Seção de Referência:** Apêndice A - Código do Arduino Utilizado.
* **Instituição:** Instituto Federal de Santa Catarina (IFSC) - Campus Florianópolis.
