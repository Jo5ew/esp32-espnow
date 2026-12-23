#include <esp_now.h>
#include <WiFi.h>
#include <esp_idf_version.h>

// LED integrado de la NodeMCU-32S (GPIO 2)
#define LED_PIN 2

// MAC de destino: ESP32 A
uint8_t macDestino[] = {0xA8, 0x42, 0xE3, 0x91, 0x07, 0xDC};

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

  WiFi.mode(WIFI_STA);
  delay(200);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error al inicializar ESP-NOW");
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
    return;
  }

  Serial.println("=== ESP32 B lista (LED) ===");
  Serial.println("Escribe 'prende el led' o 'apaga' para controlar el LED de A.");
}

void loop() {
  if (envioReportado) {
    envioReportado = false;
    Serial.println(envioExitoso
      ? "  -> Entregado"
      : "  -> Error de entrega (revisa la MAC de A o que este encendida)");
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
      Serial.println("  -> LED de B ENCENDIDO");
    } else if (accion == 0) {
      digitalWrite(LED_PIN, LOW);
      Serial.println("  -> LED de B APAGADO");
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
