# ESP32 Llave BLE — Emisor

Emite un beacon BLE con una llave secreta codificada en los datos del fabricante.

## ¿Qué hace?

1. Espera a que presiones el **pulsador** (GPIO15)
2. Activa el beacon BLE con nombre `ESP32-KeyBeacon`
3. Un **receptor** cercano detecta el beacon y verifica la llave
4. Si la llave es correcta, el receptor activa su salida (LED/relé)
5. El emisor espera una confirmación del receptor

## Pines

| Componente | Pin ESP32 | Señal |
|-----------|-----------|-------|
| Pulsador (a GND) | GPIO15 | INPUT_PULLUP |
| LED — Estado WiFi | GPIO2 | OUTPUT |
| LED — Estado BLE | GPIO4 | OUTPUT |
| LED — Confirmación | GPIO5 | OUTPUT |

## Cómo ponerlo en funcionamiento

### 1. Conexiones
- Conecta el pulsador entre GPIO15 y GND
- (Opcional) Conecta LEDs con resistencia de 220Ω a cada GPIO
- Alimenta el ESP32 vía USB o fuente externa (5V)

### 2. Código
```bash
# Copia la plantilla de secrets
cp secrets.h.example secrets.h

# Edita secrets.h con tu llave y WiFi
nano secrets.h
```

### 3. Subir con Arduino IDE
1. Abre la carpeta `emisor/`
2. Abre `emisor.ino`
3. Selecciona placa: **ESP32 Dev Module**
4. Puerto: el que corresponda (COMxx o /dev/ttyUSB0)
5. Sube

### 4. Probar
1. Abre el Monitor Serie (115200 baud)
2. Verás secuencia de inicio y test de LEDs
3. Presiona el pulsador → el LED BLE parpadea
4. Si hay receptor cerca, el LED de confirmación se encenderá

## Estados LED

| LED | Estado | Significado |
|-----|--------|-------------|
| WiFi (GPIO2) | Fijo encendido | WiFi conectado |
| WiFi (GPIO2) | Apagado | Sin WiFi (modo solo BLE) |
| BLE (GPIO4) | Parpadeo rápido | BLE activo, esperando conexión |
| BLE (GPIO4) | Fijo | Cliente BLE conectado |
| Confirmación (GPIO5) | Fijo 10s | Código aceptado por el receptor ✅ |

## Notas

- Sin WiFi el sistema funciona igual, solo que no tendrás logs de red
- El timeout de seguridad apaga BLE a los 30s si no recibe confirmación
- Cambia la `LLAVE_SECRETA` en `secrets.h` — debe coincidir con el receptor
