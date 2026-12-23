#include <esp_now.h>
#include <WiFi.h>
#include <esp_idf_version.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Dirección I2C común: 0x27 (si no muestra texto, prueba con 0x3F)
#define DIRECCION_LCD 0x27
LiquidCrystal_I2C lcd(DIRECCION_LCD, 16, 2);

// LED integrado de la NodeMCU-32S (GPIO 2)
#define LED_PIN 2

// MAC de destino: ESP32 B
uint8_t macDestino[] = {0xCC, 0x7B, 0x5C, 0xF1, 0xA0, 0x28};

#define MAX_TEXTO 240

typedef struct struct_mensaje {
  char texto[MAX_TEXTO];
} struct_mensaje;

struct_mensaje datosEnvio;
char bufferRecibido[MAX_TEXTO];

volatile bool mensajeRecibido = false;
volatile bool envioReportado = false;
volatile bool envioExitoso = false;

esp_now_peer_info_t peerInfo;

// Devuelve: 1 = prender, 0 = apagar, -1 = mensaje normal
int interpretarComandoLED(const char *msg) {
  String cmd = String(msg);
  cmd.trim();
  cmd.toLowerCase();

  if (cmd.indexOf("prende") != -1 || cmd.indexOf("enciende") != -1 || cmd == "on") {
    return 1;
  }
  if (cmd.indexOf("apaga") != -1 || cmd == "off") {
    return 0;
  }
  return -1;
}

void mostrarEstadoLED(bool encendido, const char *msg) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(encendido ? "LED: ENCENDIDO" : "LED: APAGADO");

  char linea2[17];
  strncpy(linea2, msg, 16);
  linea2[16] = '\0';
  lcd.setCursor(0, 1);
  lcd.print(linea2);
}

void mostrarEnLCD(const char *msg) {
  lcd.clear();
  size_t largo = strlen(msg);

  if (largo <= 16) {
    lcd.setCursor(0, 0);
    lcd.print("Recibido (B):");
    lcd.setCursor(0, 1);
    lcd.print(msg);
  } else {
    char linea1[17];
    char linea2[17];
    strncpy(linea1, msg, 16);
    linea1[16] = '\0';
    strncpy(linea2, msg + 16, 16);
    linea2[16] = '\0';

    lcd.setCursor(0, 0);
    lcd.print(linea1);
    lcd.setCursor(0, 1);
    lcd.print(linea2);
  }
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
void alEnviar(const wifi_tx_info_t *tx_info, esp_now_send_status_t status) {
#else
void alEnviar(const uint8_t *mac_addr, esp_now_send_status_t status) {
#endif
  envioExitoso = (status == ESP_NOW_SEND_SUCCESS);
  envioReportado = true;
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
void alRecibir(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len) {
#else
void alRecibir(const uint8_t *mac, const uint8_t *incomingData, int len) {
#endif
  if (len <= 0 || mensajeRecibido) return;
  int tam = (len < MAX_TEXTO - 1) ? len : (MAX_TEXTO - 1);
  memcpy(bufferRecibido, incomingData, tam);
  bufferRecibido[tam] = '\0';
  mensajeRecibido = true;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // I2C en el lado de VIN: SDA = GPIO 32, SCL = GPIO 33
  Wire.begin(32, 33);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Iniciando...");

  WiFi.mode(WIFI_STA);
  delay(200);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error al inicializar ESP-NOW");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Error ESP-NOW");
    return;
  }

  esp_now_register_send_cb(alEnviar);
  esp_now_register_recv_cb(alRecibir);

  memset(&peerInfo, 0, sizeof(peerInfo));
  memcpy(peerInfo.peer_addr, macDestino, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Error al agregar el dispositivo destino");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Error de peer");
    return;
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ESP-NOW listo");
  lcd.setCursor(0, 1);
  lcd.print("Esperando B...");

  Serial.println("=== ESP32 A lista (LCD + LED) ===");
  Serial.println("Escribe 'prende el led' o 'apaga' para controlar el LED de B.");
}

void loop() {
  if (envioReportado) {
    envioReportado = false;
    Serial.println(envioExitoso
      ? "  -> Entregado"
      : "  -> Error de entrega (revisa la MAC de B o que este encendida)");
  }

  if (mensajeRecibido) {
    char copiaLocal[MAX_TEXTO];
    strncpy(copiaLocal, bufferRecibido, MAX_TEXTO - 1);
    copiaLocal[MAX_TEXTO - 1] = '\0';
    mensajeRecibido = false;

    Serial.print("Recibido: ");
    Serial.println(copiaLocal);

    int accion = interpretarComandoLED(copiaLocal);
    if (accion == 1) {
      digitalWrite(LED_PIN, HIGH);
      Serial.println("  -> LED de A ENCENDIDO");
      mostrarEstadoLED(true, copiaLocal);
    } else if (accion == 0) {
      digitalWrite(LED_PIN, LOW);
      Serial.println("  -> LED de A APAGADO");
      mostrarEstadoLED(false, copiaLocal);
    } else {
      mostrarEnLCD(copiaLocal);
    }
  }

  if (Serial.available()) {
    String texto = Serial.readStringUntil('\n');
    texto.trim();

    if (texto.length() > 0) {
      memset(&datosEnvio, 0, sizeof(datosEnvio));
      strncpy(datosEnvio.texto, texto.c_str(), MAX_TEXTO - 1);

      size_t longitudEnvio = strlen(datosEnvio.texto) + 1;
      esp_err_t resultado = esp_now_send(macDestino, (uint8_t *)&datosEnvio, longitudEnvio);

      Serial.print("Yo: ");
      Serial.println(datosEnvio.texto);

      if (resultado != ESP_OK) {
        Serial.println("  -> Error al intentar enviar");
      }
    }
  }
}
