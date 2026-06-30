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

// Sensores
const int trigPin = 9;
const int echoPin = 8;   
const int pinoPIR = A4;  // Fio Preto do Infravermelho aqui
const int pinoMag = A3;  

// Saídas
const int ledVerde = 2;
const int ledLaranja = 3;
const int ledVermelho = 4;
const int buzzer = 5;

// Relógio
int hh = 0; int mm = 0; int ss = 0;
String dataAtual = "30/06/26";

unsigned long anteriorMillis = 0;
unsigned long logAproximacao = 0;
unsigned long timerLaranja = 0;
unsigned long ultimoSinalBT = 0;

bool armado = false;
bool disparado = false;
bool buscandoConexao = true;

// --- PROTÓTIPOS DAS FUNÇÕES (Garante que o compilador ache as funções independente da ordem) ---
void apagarLEDs();
void armarSistema(String origem);
void desarmarSistema(String origem);
void dispararAlarme(String motivo);
void atualizarRelogio();
void imprimirLog();
int lerDistancia();
void enviarMenuBluetooth();
void verificarConexaoBluetooth();
void lerBluetooth();
void verificarRFID();

void setup() {
  Serial.begin(115200);
  BT.begin(9600);

  // Inicializa barramento SPI nativo e o leitor RFID
  SPI.begin();
  rfid.PCD_Init();
  rfid.PCD_SetAntennaGain(rfid.RxGain_max); 

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(pinoPIR, INPUT);        // Sensor Infravermelho Ativado
  pinMode(pinoMag, INPUT_PULLUP); // Sensor Magnético Ativado

  pinMode(ledVerde, OUTPUT);
  pinMode(ledLaranja, OUTPUT);
  pinMode(ledVermelho, OUTPUT);
  pinMode(buzzer, OUTPUT); 

  apagarLEDs();

  Serial.println("Sistema Iniciado - TODOS OS SENSORES ATIVOS");
}

void loop() {
  atualizarRelogio();
  verificarConexaoBluetooth();
  lerBluetooth();
  verificarRFID(); 

  // Se o sistema estiver desarmado
  if (!armado) {
    digitalWrite(ledVerde, LOW);
    digitalWrite(ledVermelho, LOW);
    
    // PISCA O LED LARANJA QUANDO DESARMADO
    digitalWrite(ledLaranja, (millis() / 1000) % 2);
    
    noTone(buzzer); 
    return;
  }

  // Se o sistema estiver disparado (Alarme Ativo)
  if (disparado) {
    digitalWrite(ledVerde, LOW);
    digitalWrite(ledLaranja, LOW);
    digitalWrite(ledVermelho, (millis() / 150) % 2); 
    tone(buzzer, (millis() / 200) % 2 ? 1000 : 1500); 
    return;
  }

  // Se o sistema estiver armado e seguro
  digitalWrite(ledVerde, HIGH);

  // 1. LEITURA DO SENSOR ULTRASSÔNICO
  int dist = lerDistancia();

  if (dist < 60 && dist > 20) {
    int velocidadePisca = map(dist, 20, 60, 100, 600);
    if (millis() - timerLaranja >= velocidadePisca) {
      digitalWrite(ledLaranja, !digitalRead(ledLaranja));
      timerLaranja = millis();
    }

    if (millis() - logAproximacao >= 15000) {
      imprimirLog();
      BT.println(" APROXIMACAO DETECTADA");
      logAproximacao = millis();
    }
  } else {
    digitalWrite(ledLaranja, LOW);
  }

  if (dist <= 20 && dist > 0) {
    dispararAlarme("INVASAO POR DISTANCIA");
  }

  // 2. LEITURA DO SENSOR MAGNÉTICO
  if (digitalRead(pinoMag) == HIGH) {
    dispararAlarme("INVASAO MAGNETICO");
  }

  // 3. LEITURA DO SENSOR INFRAVERMELHO (PIR)
  if (digitalRead(pinoPIR) == HIGH) {
    dispararAlarme("INVASAO PIR");
  }
} 

// Envia o menu limpo para o App
void enviarMenuBluetooth() {
  BT.println("");
  BT.println("=== SISTEMA INICIADO ===");
  BT.println("Envie 1 para ARMAR");
  BT.println("Envie 0 para DESARMAR");
  BT.println("Envie m para ver este MENU");
  BT.println("");
}

// Força o envio do menu ao detectar atividade inicial na linha serial do BT
void verificarConexaoBluetooth() {
  if (BT.available() > 0 && buscandoConexao) {
    delay(400); 
    enviarMenuBluetooth();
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
    
    if (comando == '\n' || comando == '\r') return;

    Serial.print("Recebido Bluetooth: ");
    Serial.println(comando);
    
    if (comando == '1') {
      armarSistema("BLUETOOTH");
      delay(200); 
    } 
    else if (comando == '0') {
      desarmarSistema("BLUETOOTH");
      delay(200); 
    }
    else if (comando == 'm' || comando == 'M' || comando == '?') {
      enviarMenuBluetooth();
    }
    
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
      armarSistema("RFID");
      tone(buzzer, 1600, 300); 
    } else {
      desarmarSistema("RFID");
      tone(buzzer, 1600, 100); delay(150); tone(buzzer, 1600, 100);
    }
  } 
  else {
    Serial.print("Acesso Negado para TAG: ");
    Serial.println(conteudo);
    
    if (!armado) {
      imprimirLog();
      BT.print(" TENTATIVA DE ACESSO NEGADA: "); BT.println(conteudo);
      digitalWrite(ledLaranja, LOW);
      for (int i = 0; i < 3; i++) {
        digitalWrite(ledVermelho, HIGH);
        tone(buzzer, 800, 100); 
        delay(150);
        digitalWrite(ledVermelho, LOW);
        delay(100);
      }
    } else {
      dispararAlarme("TAG INVALIDA");
    }
  }
  
  rfid.PICC_HaltA();
}

void armarSistema(String origem) {
  if (!armado) {
    armado = true;
    disparado = false;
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
    apagarLEDs();
    noTone(buzzer);
    imprimirLog();
    BT.print(" SISTEMA DESARMADO VIA "); BT.println(origem);
    Serial.print("DESARMADO VIA "); Serial.println(origem);
  }
}

void dispararAlarme(String motivo) {
  if (!disparado) { 
    disparado = true;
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

void apagarLEDs() {
  digitalWrite(ledVerde, LOW);
  digitalWrite(ledLaranja, LOW);
  digitalWrite(ledVermelho, LOW);
}