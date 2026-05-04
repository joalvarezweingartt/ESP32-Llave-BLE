# ESP32 Llave BLE — Receptor

Escanea el entorno BLE en busca del beacon `ESP32-KeyBeacon` y verifica la llave secreta.

## ¿Qué hace?

1. **Escanea** continuamente dispositivos BLE cercanos
2. Al detectar el beacon con nombre `ESP32-KeyBeacon`, extrae los datos del fabricante
3. **Compara la llave** recibida con la almacenada en `secrets.h`
4. Si coincide → enciende el LED (GPIO2) durante 10 segundos
5. Si no coincide → sigue escaneando

## Pines

| Componente | Pin ESP32 | Señal |
|-----------|-----------|-------|
| LED integrado (o externo) | GPIO2 | OUTPUT |

*Solo necesitas el ESP32 pelado — no requiere componentes externos.*

## Cómo ponerlo en funcionamiento

### 1. Conexiones
- Solo conecta el ESP32 vía USB
- El LED integrado ya está en GPIO2 en la mayoría de placas ESP32

### 2. Código
```bash
# Copia la plantilla de secrets
cp secrets.h.example secrets.h

# Edita secrets.h con la MISMA llave que usas en el emisor
nano secrets.h
```

### 3. Subir con Arduino IDE
1. Abre la carpeta `receptor/`
2. Abre `receptor.ino`
3. Selecciona placa: **ESP32 Dev Module**
4. Puerto: el que corresponda
5. Sube

### 4. Probar
1. Abre el Monitor Serie (115200 baud)
2. Verás "🔍 Escaneando..." cada 3 segundos
3. Acerca el emisor y presiona el pulsador
4. El receptor mostrará los datos recibidos y si la llave es correcta

## Estados LED

| LED | Estado | Significado |
|-----|--------|-------------|
| GPIO2 | Apagado | Escaneando, sin beacon detectado |
| GPIO2 | Parpadeo rápido (10s) | 🔓 Llave correcta — acceso concedido |

## Notas

- La llave en `secrets.h` debe ser **EXACTAMENTE la misma** que en el emisor
- Si el emisor no transmite datos del fabricante, el receptor mostrará "❌ NO TIENE DATOS DEL FABRICANTE"
- El receptor es independiente — no necesita WiFi ni nada más
