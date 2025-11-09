#include <SoftwareSerial.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <EEPROM.h>

// --- Configuração dos Sensores ---
// DHT22 (umidade e temperatura do ar)
#define DHTPIN 3
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// DS18B20 (temperatura do solo)
#define ONE_WIRE_BUS 4
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// FC-28 (umidade do solo)
#define SOLO_PIN A0
int limiarSeco = 759; // Limiar para solo seco (40% de umidade)

// Sensores ultrassônicos (DAP da árvore)
const int trig1 = 5, echo1 = 6;  // Sensor 1: Trig=D5, Echo=D6
const int trig2 = 8, echo2 = 7;  // Sensor 2: Trig=D8, Echo=D7
const float DISTANCIA_ENTRE_SENSORES = 30.0; // 30 cm entre os sensores

// --- Configuração do LoRa E49400T20D ---
#define LORA_RX 12    // Conectar ao TX do módulo LoRa
#define LORA_TX 11    // Conectar ao RX do módulo LoRa
#define M0_PIN 9    // Pino M0 do módulo
#define M1_PIN 10    // Pino M1 do módulo
#define AUX_PIN 13   // Pino AUX do módulo (opcional)

SoftwareSerial loraSerial(LORA_RX, LORA_TX); // RX, TX

// Variáveis para controle de tempo
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 10000; // 30 segundos entre envios

// Variável para deviceId
String deviceId = "000";

// Endereços EEPROM para armazenar o deviceId
#define DEVICE_ID_ADDR 0

// Função para gerar deviceId único de 3 dígitos
String gerarDeviceIdUnico() {
  // Tenta ler o deviceId da EEPROM
  int storedId = EEPROM.read(DEVICE_ID_ADDR) * 256 + EEPROM.read(DEVICE_ID_ADDR + 1);
 
  // Se já existe um deviceId armazenado, retorna ele
  if (storedId >= 1 && storedId <= 999) {
    char idStr[4];
    sprintf(idStr, "%03d", storedId);
    return String(idStr);
  }
 
  // Gera um novo deviceId baseado em leituras analógicas "únicas"
  randomSeed(analogRead(A0) + analogRead(A1) + analogRead(A2) + micros());
  int newId = random(1, 1000); // Gera número entre 1 e 999
 
  // Armazena o novo deviceId na EEPROM
  EEPROM.write(DEVICE_ID_ADDR, highByte(newId));
  EEPROM.write(DEVICE_ID_ADDR + 1, lowByte(newId));
 
  // Formata como string de 3 dígitos
  char idStr[4];
  sprintf(idStr, "%03d", newId);
 
  return String(idStr);
}

void setup() {
  Serial.begin(9600);
  while (!Serial); // Espera a porta serial (para placas com USB nativo)
  Serial.println("Iniciando sensores e LoRa E49400T20D...");
 
  // Inicializa EEPROM
  EEPROM.begin();
 
  // Gera ou recupera deviceId único
  deviceId = gerarDeviceIdUnico();
  Serial.print("Device ID: ");
  Serial.println(deviceId);

  // Inicializa sensores
  dht.begin();
  sensors.begin();
  pinMode(trig1, OUTPUT); pinMode(echo1, INPUT);
  pinMode(trig2, OUTPUT); pinMode(echo2, INPUT);

  // Configura pinos do módulo LoRa
  pinMode(M0_PIN, OUTPUT);
  pinMode(M1_PIN, OUTPUT);
  pinMode(AUX_PIN, INPUT);
 
  // Inicializa comunicação com módulo LoRa
  loraSerial.begin(9600);
 
  // Configura módulo para modo normal (M0=0, M1=0)
  digitalWrite(M0_PIN, LOW);
  digitalWrite(M1_PIN, LOW);
 
  Serial.println("LoRa E49400T20D iniciado com sucesso!");
  Serial.println("Modo: Transmissão Normal");
}

// Função para medir distância com sensor ultrassônico
float medirDistancia(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duracao = pulseIn(echoPin, HIGH, 30000); // Timeout de 30ms
  return (duracao <= 0) ? 0 : duracao * 0.034 / 2; // Retorna 0 se falhar
}

// Função para enviar dados via LoRa
void enviarDadosLoRa(const String &mensagem) {
  loraSerial.print(mensagem);
  Serial.print("Enviado: ");
  Serial.println(mensagem);
}

// Função para ler dados do LoRa (se necessário)
String receberDadosLoRa() {
  String resposta = "";
  while (loraSerial.available()) {
    resposta += (char)loraSerial.read();
  }
  return resposta;
}

void loop() {
  // Verifica se é hora de enviar dados
  if (millis() - lastSendTime >= sendInterval) {
    lastSendTime = millis();
   
    // --- Leitura dos sensores ---
    float h = dht.readHumidity();       // Umidade do ar (%)
    float t = dht.readTemperature();    // Temperatura do ar (°C)
    sensors.requestTemperatures();
    float tempSolo = sensors.getTempCByIndex(0); // Temperatura do solo (°C)
    int soloValor = analogRead(SOLO_PIN);       // Umidade do solo (RAW)
    int soloUmidadePercentual = map(soloValor, 998, 268, 0, 100); // Conversão para %

    // Medição do DAP (árvore)
    float dist1 = medirDistancia(trig1, echo1);
    delay(50);
    float dist2 = medirDistancia(trig2, echo2);
    float dap = DISTANCIA_ENTRE_SENSORES - (dist1 + dist2); // Diâmetro da árvore (cm)
   
    // Header
    int header = 1001;
   
    // --- Monta a mensagem LoRa ---
    String mensagem = String("HD:") + header + "," + String("DV:") + deviceId + "," + String("AR:") + h + "%," + t + "C|SOLO:" + tempSolo + "C," + soloUmidadePercentual + "%|DAP:" + dap + "cm";

    // --- Envia via LoRa ---
    enviarDadosLoRa(mensagem);

    // --- Exibe no Serial Monitor (para debug) ---
    Serial.println("----------------------------------");
    Serial.println("Dados enviados via LoRa:");
    Serial.println(mensagem);
    if (soloValor > limiarSeco) {
      Serial.println("ALERTA: Solo seco - regar!");
    }
    Serial.println(soloValor);
  }
 
  // Verifica se há dados recebidos (opcional)
  String receivedData = receberDadosLoRa();
  if (receivedData != "") {
    Serial.print("Recebido: ");
    Serial.println(receivedData);
  }

 
  delay(1000); // Pequeno delay para não sobrecarregar o processador
}

