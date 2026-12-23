# Comunicación inalámbrica entre dos ESP32 con ESP-NOW

Dos placas ESP32 (NodeMCU-32S, 30 pines) se envían mensajes y órdenes sin router ni internet.

```mermaid
flowchart LR
  CB[Consola serie B] <-- USB --> B[ESP32 placa B<br/>LED GPIO 2]
  B <-- "ESP-NOW 2,4 GHz" --> A[ESP32 placa A<br/>LED GPIO 2]
  A <-- USB --> CA[Consola serie A]
  A <-- "I2C GPIO 32 y 33" --> L[Pantalla LCD 16x2]
```

## Contenido

| Carpeta | Programa |
|---|---|
| `espa/` | Placa A: pantalla LCD 16x2 I2C y LED integrado |
| `espb/` | Placa B: LED integrado |
| `leer_mac/` | Muestra la dirección MAC de una placa |

## Conexiones de la placa A

| LCD I2C | ESP32 |
|---|---|
| VCC | VIN (5 V) |
| GND | GND |
| SDA | GPIO 32 |
| SCL | GPIO 33 |

## Cómo usarlo

1. En Arduino IDE instala el paquete de placas ESP32 y la biblioteca **LiquidCrystal I2C** (Frank de Brabander).
2. Selecciona **ESP32 Dev Module** y el puerto.
3. Con `leer_mac` obtén la MAC de cada placa y escríbela en `macDestino` del programa de la otra.
4. Carga `espa` en la placa A y `espb` en la placa B.
5. Abre la consola serie a 115200 baudios, con fin de línea. `prende` y `apaga` controlan el LED de la otra placa.

## Autor

José Luis Torres Laime
