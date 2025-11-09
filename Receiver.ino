#include <SoftwareSerial.h>

// --- Configuração do LoRa E49400T20D ---
#define LORA_RX 2
#define LORA_TX 3
#define M0_PIN 12
#define M1_PIN 11
#define AUX_PIN 13

SoftwareSerial loraSerial(LORA_RX, LORA_TX);

struct DadosSensores {
  int header;
  String deviceId;
  float umidadeAr;
  float temperaturaAr;
  float temperaturaSolo;
  int umidadeSolo;
  float dap;
  bool soloSeco;
};

DadosSensores dadosAtuais;

void setup() {
  Serial.begin(9600);
  while (!Serial);
  Serial.println("Iniciando receptor LoRa E49400T20D...");
 
  pinMode(M0_PIN, OUTPUT);
  pinMode(M1_PIN, OUTPUT);
  pinMode(AUX_PIN, INPUT);
 
  loraSerial.begin(9600);
  digitalWrite(M0_PIN, LOW);
  digitalWrite(M1_PIN, LOW);
 
  Serial.println("CSV_HEADER:TIMESTAMP,HEADER,DEVICE_ID,UMIDADE_AR,TEMP_AR,TEMP_SOLO,UMIDADE_SOLO,DAP,SOLO_SECO");
  Serial.println("Receptor LoRa iniciado. Aguardando dados...");
}

String getTimestamp() {
  unsigned long tempo = millis();
  unsigned long segundos = tempo / 1000;
  unsigned long minutos = segundos / 60;
  unsigned long horas = minutos / 60;
 
  segundos %= 60;
  minutos %= 60;
  horas %= 24;
 
  char timestamp[20];
  sprintf(timestamp, "%02lu:%02lu:%02lu", horas, minutos, segundos);
  return String(timestamp);
}

bool processarMensagem(const String &mensagem, DadosSensores &dados) {
  int inicioHeader = mensagem.indexOf("HD:");
  int inicioDeviceId = mensagem.indexOf("DV:");
  int inicioAR = mensagem.indexOf("AR:");
  int inicioSOLO = mensagem.indexOf("SOLO:");
  int inicioDAP = mensagem.indexOf("DAP:");
  int separadorAR = mensagem.indexOf(',', inicioAR);
  int separadorSOLO = mensagem.indexOf(',', inicioSOLO);
 
  if (inicioAR == -1 || inicioSOLO == -1 || inicioDAP == -1) {
    return false;
  }

  String strHeader = "";
  String strDeviceId = "";

  if(inicioHeader != -1) {
    strHeader = mensagem.substring(inicioHeader + 3, inicioHeader +7);
  } else {
    strHeader = "0";
  }

  if(inicioDeviceId != -1) {
    strDeviceId = mensagem.substring(inicioDeviceId + 3, inicioDeviceId + 6);
  } else {
    strDeviceId = "NA";
  }
 
  String strUmidadeAr = mensagem.substring(inicioAR + 3, separadorAR);
  String strTempAr = mensagem.substring(separadorAR + 1, mensagem.indexOf('C', separadorAR));
  String strTempSolo = mensagem.substring(inicioSOLO + 5, separadorSOLO);
  String strUmidadeSolo = mensagem.substring(separadorSOLO + 1, mensagem.indexOf('%', separadorSOLO));
  String strDAP = mensagem.substring(inicioDAP + 4, mensagem.indexOf("cm", inicioDAP));
 
  dados.header = strHeader.toInt();
  dados.deviceId = strDeviceId;
  dados.umidadeAr = strUmidadeAr.toFloat();
  dados.temperaturaAr = strTempAr.toFloat();
  dados.temperaturaSolo = strTempSolo.toFloat();
  dados.umidadeSolo = strUmidadeSolo.toInt();
  dados.dap = strDAP.toFloat();
  dados.soloSeco = (dados.umidadeSolo < 40);
 
  return true;
}

void enviarDadosCSV(const DadosSensores &dados) {
  if (dados.header != 1001) return;
 
  String csvLine = getTimestamp() + "," +
                  String(dados.header) + "," +
                  dados.deviceId + "," +
                  String(dados.umidadeAr, 1) + "," +
                  String(dados.temperaturaAr, 1) + "," +
                  String(dados.temperaturaSolo, 1) + "," +
                  String(dados.umidadeSolo) + "," +
                  String(dados.dap, 1) + "," +
                  (dados.soloSeco ? "SIM" : "NAO");
 
  Serial.println(csvLine);
}

void loop() {
  if (loraSerial.available()) {
    String receivedData = loraSerial.readString();
    receivedData.trim();
   
    if (processarMensagem(receivedData, dadosAtuais)) {
      enviarDadosCSV(dadosAtuais);
    }
  }
  delay(100);
}
