#include <SoftwareSerial.h>
#include <SPI.h>       // Biblioteca oficial do barramento de hardware
#include <MFRC522.h>   // Biblioteca oficial do leitor RFID

// --- CONFIGURAÇÃO DO RFID ---
#define SDA_PIN 10  // SDA/SS
#define RST_PIN A5  // Linha de Reset 
MFRC522 rfid(SDA_PIN, RST_PIN);

// --- CADASTRO DE MÚLTIPLAS TAGS MESTRES ---
const int qtdTags = 2;
String tagsMestres[qtdTags] = {
  "f1 14 99 04",  // Sua TAG chaveiro
  "0d 9e db 05"   // Seu Cartão
};

// --- CONFIGURAÇÃO DO BLUETOOTH ---
SoftwareSerial BT(6, 7); // RX, TX

// Sensores Ativos
const int trigPin = 9;
const int echoPin = 8;   
const int pinoMag = A3;  

// Saídas
const int ledVerde = 2;
const int ledVermelho = 4;
const int buzzer = 5;

// Relógio
int hh = 0; int mm = 0; int ss = 0;
String dataAtual = "30/06/26";

unsigned long anteriorMillis = 0;
unsigned long logAproximacao = 0;
unsigned long ultimoSinalBT = 0;

// Variáveis de Controle dos Sensores
bool usarUltrassonico = true;
bool usarMagnetico = true;

// Variáveis de Controle do Buzzer Cíclico
unsigned long tempoInicioDisparo = 0;
int cicloBuzzer = 0; 
bool buzzerSilenciadoDefinitivo = false;

bool armado = false;
bool disparado = false;
bool buscandoConexao = true;
bool dispararMenu = false; // Trava anti-duplicação por estado

// --- PROTÓTIPOS DAS FUNÇÕES ---
void armarSistema(String origem, bool ultra, bool mag);
void desarmarSistema(String origem);
void dispararAlarme(String motivo);
void atualizarRelogio();
void imprimirLog();
int lerDistancia();
void enviarMenuBluetooth();
void verificarConexaoBluetooth();
void lerBluetooth();
void verificarRFID();
void gerenciarBuzzerCiclico();

void setup() {
  Serial.begin(115200);
  BT.begin(9600);

  SPI.begin();
  rfid.PCD_Init();
  rfid.PCD_SetAntennaGain(rfid.RxGain_max); 

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);     
  pinMode(pinoMag, INPUT_PULLUP); 

  pinMode(ledVerde, OUTPUT);
  pinMode(ledVermelho, OUTPUT);
  pinMode(buzzer, OUTPUT); 

  // --- TRAVA DE SEGURANÇA CONTRA OS BOTÕES DA PHOTOSHIELD ---
  pinMode(A0, OUTPUT); digitalWrite(A0, LOW);
  pinMode(A1, OUTPUT); digitalWrite(A1, LOW);
  pinMode(A2, OUTPUT); digitalWrite(A2, LOW);

  digitalWrite(ledVerde, LOW);
  digitalWrite(ledVermelho, LOW);
  Serial.println("Sistema Iniciado - Controle de Fluxo Ativado");
}

void loop() {
  atualizarRelogio();
  verificarConexaoBluetooth();
  lerBluetooth();
  verificarRFID(); 

  // Executa o envio do menu apenas se a bandeira foi levantada e abaixa ela logo em seguida
  if (dispararMenu) {
    enviarMenuBluetooth();
    dispararMenu = false; 
  }

  // Se o sistema estiver desarmado
  if (!armado) {
    digitalWrite(ledVerde, LOW);
    digitalWrite(ledVermelho, LOW);
    noTone(buzzer); 
    return;
  }

  // Se o sistema estiver disparado (Alarme Ativo)
  if (disparado) {
    digitalWrite(ledVerde, LOW);
    digitalWrite(ledVermelho, (millis() / 150) % 2); 
    gerenciarBuzzerCiclico(); 
    return;
  }

  // Se o sistema estiver armado e seguro
  digitalWrite(ledVerde, HIGH);

  // 1. VERIFICAÇÃO DO SENSOR ULTRASSÔNICO
  if (usarUltrassonico) {
    int dist = lerDistancia();

    if (dist < 60 && dist > 20) {
      if (millis() - logAproximacao >= 15000) {
        imprimirLog();
        BT.println(" APROXIMACAO DETECTADA");
        logAproximacao = millis();
      }
    }

    if (dist <= 20 && dist > 0) {
      dispararAlarme("INVASAO POR DISTANCIA");
    }
  }

  // 2. VERIFICAÇÃO DO SENSOR MAGNÉTICO
  if (usarMagnetico) {
    if (digitalRead(pinoMag) == HIGH) {
      dispararAlarme("INVASAO MAGNETICO");
    }
  }
} 

void gerenciarBuzzerCiclico() {
  if (buzzerSilenciadoDefinitivo) {
    noTone(buzzer);
    return;
  }

  unsigned long tempoDecorrido = millis() - tempoInicioDisparo;

  if (cicloBuzzer < 3) {
    unsigned long tempoNoCicloAtual = tempoDecorrido - (cicloBuzzer * 5000);

    if (tempoNoCicloAtual < 3000) {
      tone(buzzer, (millis() / 200) % 2 ? 1000 : 1500); 
    } 
    else if (tempoNoCicloAtual < 5000) {
      noTone(buzzer);
    } 
    else {
      cicloBuzzer++;
    }
  } 
  else {
    noTone(buzzer);
    buzzerSilenciadoDefinitivo = true;
    imprimirLog();
    BT.println(" ALARME SILENCIADO AUTOMATICAMENTE (SISTEMA SEGUE ALARMADO)");
  }
}

void enviarMenuBluetooth() {
  BT.println("");
  BT.println("=== MENU DE CONTROLE ===");
  BT.println("Envie 1 para ARMAR TODOS OS SENSORES");
  BT.println("Envie 2 para ARMAR APENAS ULTRASSONICO");
  BT.println("Envie 3 para ARMAR APENAS MAGNETICO");
  BT.println("Envie 0 para DESARMAR");
  BT.println("Envie m para ver este MENU");
  BT.println("");
}

void verificarConexaoBluetooth() {
  if (BT.available() > 0 && buscandoConexao) {
    delay(400); 
    dispararMenu = true;
    buscandoConexao = false; 
    ultimoSinalBT = millis();
  }
  if (millis() - ultimoSinalBT > 10000) {
    buscandoConexao = true;
  }
}

void lerBluetooth() {
  if (BT.available() > 0) {
    ultimoSinalBT = millis();
    char comando = BT.read();
    
    if (comando == '\n' || comando == '\r' || comando == ' ') return;

    Serial.print("Recebido Bluetooth: ");
    Serial.println(comando);
    
    if (comando == '1') {
      armarSistema("BLUETOOTH (TOTAL)", true, true);
    } 
    else if (comando == '2') {
      armarSistema("BLUETOOTH (SO ULTRASONICO)", true, false);
    }
    else if (comando == '3') {
      armarSistema("BLUETOOTH (SO MAGNETICO)", false, true);
    }
    else if (comando == '0') {
      desarmarSistema("BLUETOOTH");
    }
    else if (comando == 'm' || comando == 'M' || comando == '?') {
      dispararMenu = true; 
    }
    
    delay(100); 
    while(BT.available() > 0) { 
      BT.read(); 
    }
  }
}

void verificarRFID() {
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  String conteudo = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
     conteudo.concat(String(rfid.uid.uidByte[i] < 0x10 ? " 0" : " "));
     conteudo.concat(String(rfid.uid.uidByte[i], HEX));
  }
  conteudo.trim();
  
  bool tagValida = false;
  for (int i = 0; i < qtdTags; i++) {
    if (conteudo == tagsMestres[i]) {
      tagValida = true;
      break;
    }
  }

  if (tagValida) {
    if (!armado) {
      armarSistema("RFID (LOCAL)", true, true);
      tone(buzzer, 1600, 300); 
    } else {
      desarmarSistema("RFID");
      tone(buzzer, 1600, 100); delay(150); tone(buzzer, 1600, 100);
    }
  } 
  else {
    if (!armado) {
      imprimirLog();
      BT.print(" TENTATIVA DE ACESSO NEGADA: "); BT.println(conteudo);
      for (int i = 0; i < 3; i++) {
        digitalWrite(ledVermelho, HIGH);
        tone(buzzer, 800, 100); delay(150);
        digitalWrite(ledVermelho, LOW); delay(100);
      }
    } else {
      dispararAlarme("TAG INVALIDA");
    }
  }
  rfid.PICC_HaltA();
}

void armarSistema(String origem, bool ultra, bool mag) {
  if (!armado) {
    armado = true;
    disparado = false;
    usarUltrassonico = ultra;
    usarMagnetico = mag;
    cicloBuzzer = 0;
    buzzerSilenciadoDefinitivo = false;
    noTone(buzzer);
    imprimirLog();
    BT.print(" SISTEMA ARMADO VIA "); BT.println(origem);
    Serial.print("ARMADO VIA "); Serial.println(origem);
  }
}

void desarmarSistema(String origem) {
  if (armado || disparado) {
    armado = false;
    disparado = false;
    cicloBuzzer = 0;
    buzzerSilenciadoDefinitivo = false;
    digitalWrite(ledVerde, LOW);
    digitalWrite(ledVermelho, LOW);
    noTone(buzzer);
    imprimirLog();
    BT.print(" SISTEMA DESARMADO VIA "); BT.println(origem);
    Serial.print("DESARMADO VIA "); Serial.println(origem);
  }
}

void dispararAlarme(String motivo) {
  if (!disparado) { 
    disparado = true;
    tempoInicioDisparo = millis(); 
    cicloBuzzer = 0;
    buzzerSilenciadoDefinitivo = false;
    imprimirLog();
    BT.print(" "); BT.println(motivo);
    Serial.print("ALARME DISPARADO: "); Serial.println(motivo);
  }
}

void atualizarRelogio() {
  if (millis() - anteriorMillis >= 1000) {
    anteriorMillis = millis();
    ss++;
    if (ss > 59) { ss = 0; mm++; }
    if (mm > 59) { mm = 0; hh++; }
    if (hh > 23) { hh = 0; }
  }
}

void imprimirLog() {
  BT.print("["); BT.print(dataAtual); BT.print(" ");
  if (hh < 10) BT.print("0"); BT.print(hh); BT.print(":");
  if (mm < 10) BT.print("0"); BT.print(mm); BT.print(":");
  if (ss < 10) BT.print("0"); BT.print(ss); BT.print("]");
}

int lerDistancia() {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duracao = pulseIn(echoPin, HIGH, 20000);
  if (duracao == 0) return 999;
  return duracao * 0.034 / 2;
}
