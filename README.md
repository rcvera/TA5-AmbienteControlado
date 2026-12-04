# Ambiente controlado con ESP32 y Arduino Cloud

Trabajo autónomo 5 de Aplicaciones Tecnológicas Autónomas (TG-DS-PAIT-03-4).

Sistema para mantener la temperatura de una bodega bajo control. El ESP32 lee la temperatura (DHT11) y la luz (LDR), y abre o cierra una compuerta de ventilación con un servo. Todo se controla desde Arduino Cloud, en la web o en la app IoT Remote.

## Funcionamiento

- **Modo automático (dentro del horario):** la compuerta se abre cuando la temperatura supera el umbral y se cierra cuando baja a umbral − 1 °C (histéresis de 1 °C).
- **Modo manual (fuera del horario):** al terminar el horario la compuerta se cierra, y desde ahí se controla con el switch del dashboard.
- **Alarma de luz:** si la luz pasa del 80 %, se enciende el LED de GPIO2. La alarma se resuelve en la placa.
- El `loop()` no usa `delay()`: lee los sensores cada 2 s con `millis()`.

## Conexiones

| Componente | Pin ESP32 |
|---|---|
| DHT11 (datos) | GPIO4 |
| LDR + 10 kΩ (divisor) | GPIO34 (ADC1) |
| Servo (señal) | GPIO25 |
| LED de alarma + 220 Ω | GPIO2 |

## Variables del Thing (plan gratuito, máximo 5)

| Variable | Tipo | Permiso |
|---|---|---|
| temperatura | float | Read Only |
| luz | int (0–100 %) | Read Only |
| ventilador | bool | Read & Write |
| umbral | float | Read & Write |
| horario | Schedule | Read & Write |

## Librerías

- ArduinoIoTCloud
- DHT sensor library (Adafruit) y Adafruit Unified Sensor
- ESP32Servo

## Nota

El repositorio no incluye `arduino_secrets.h` porque contiene la red WiFi, la contraseña y la clave del dispositivo. `thingProperties.h` lo genera Arduino Cloud a partir de las variables del Thing.
