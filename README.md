# ESP32 Llave BLE — Sistema de Apertura por Proximidad

Sistema de dos dispositivos ESP32 que permite abrir una puerta (o activar cualquier salida) por proximidad BLE.

## Cómo funciona

1. Llevas el **Emisor** en el bolsillo (o va instalado fijo)
2. Presionas el pulsador → el emisor activa un beacon BLE con una llave secreta
3. El **Receptor** escanea BLE continuamente
4. Al detectar el beacon, verifica la llave en los datos del fabricante
5. Si la llave es correcta → activa el LED/salida durante 10 segundos

## Hardware necesario

### Emisor
| Componente | Pin ESP32 |
|-----------|-----------|
| ESP32 | — |
| Pulsador (a GND) | GPIO15 |
| LED — Estado WiFi | GPIO2 |
| LED — Estado BLE | GPIO4 |
| LED — Confirmación | GPIO5 |

### Receptor
| Componente | Pin ESP32 |
|-----------|-----------|
| ESP32 | — |
| LED integrado (o externo) | GPIO2 |

## Librerías
- `BLEDevice.h`, `BLEUtils.h`, `BLEAdvertising.h`, `BLEServer.h`
- `WiFi.h` (solo emisor, diagnóstico)

## Cómo flashear

### Con PlatformIO (recomendado)
```bash
# Emisor
pio run -e emisor -t upload

# Receptor
pio run -e receptor -t upload
```

### Con Arduino IDE
1. Abre `emisor/emisor.ino`
2. Selecciona placa: `ESP32 Dev Module`
3. Configura: `secrets.h` (copia desde `secrets.h.example`)
4. Sube

## Personalización

1. En cada subcarpeta (`emisor/` y `receptor/`):
   - Copia `secrets.h.example` como `secrets.h`
   - Cambia `LLAVE_SECRETA` por tu propia clave (32 caracteres hex)
2. Si usas WiFi, configura también `WIFI_SSID` y `WIFI_PASS` en `emisor/secrets.h`
3. La llave **debe coincidir** en emisor y receptor

## Estados LED (Emisor)

| LED | Comportamiento | Significado |
|-----|---------------|-------------|
| WiFi (GPIO2) | Fijo | WiFi conectado |
| WiFi (GPIO2) | Apagado | Sin WiFi (modo solo BLE) |
| BLE (GPIO4) | Parpadeo rápido | BLE activo, sin cliente |
| BLE (GPIO4) | Fijo | Cliente BLE conectado |
| Confirmación (GPIO5) | Fijo 10s | Código aceptado ✅ |

## Seguridad
- ⚠️ La llave se transmite en **texto plano** en los datos del fabricante BLE
- No es un sistema criptográfico — es válido para aplicaciones de baja seguridad
- Para más seguridad: añadir cifrado AES o handshake tipo challenge-response
