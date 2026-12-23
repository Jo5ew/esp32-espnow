#include <WiFi.h>
#include <esp_wifi.h>

void setup() {
  Serial.begin(115200);
  delay(500);

  WiFi.mode(WIFI_STA);
  delay(200);  // Espera breve para que la interfaz Wi-Fi esté lista

  uint8_t baseMac[6];
  if (esp_wifi_get_mac(WIFI_IF_STA, baseMac) == ESP_OK) {
    Serial.printf("MAC de esta ESP32: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  baseMac[0], baseMac[1], baseMac[2],
                  baseMac[3], baseMac[4], baseMac[5]);
  } else {
    Serial.println("No se pudo leer la direccion MAC.");
  }
}

void loop() {}
