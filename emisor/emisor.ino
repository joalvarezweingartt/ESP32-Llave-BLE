/*
  EMISOR CON DIAGNÓSTICO - ESP32_Emisor_Diagnostico
  Versión: 2.3 - Diagnóstico completo del sistema
*/

#include <WiFi.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEAdvertising.h>
#include <BLEServer.h>

// ==============================================
// CONFIGURACIÓN SENSIBLE (desde secrets.h)
// ==============================================
#include "secrets.h"

// ==============================================
// CONFIGURACIÓN WIFI (Opcional - para diagnóstico)
// ==============================================
const unsigned long WIFI_TIMEOUT = 15000;

// ==============================================
// CONFIGURACIÓN BLE
// ==============================================
#define BEACON_NAME "ESP32-KeyBeacon"
#define SERVICE_UUID 0x1234
#define CHARACTERISTIC_LLAVE_UUID 0x1111
#define CHARACTERISTIC_CONFIRMACION_UUID 0x2222

// Llaves (desde secrets.h)
#define LLAVE_SECRETA_STR LLAVE_SECRETA
#define LLAVE_SECRETA_GENERADA LLAVE_SECRETA

// ==============================================
// CONFIGURACIÓN DE HARDWARE
// ==============================================
#define LED_WIFI 2           // GPIO2 (LED integrado)
#define LED_BLE 4            // GPIO4 - Estado BLE
#define LED_CONFIRMACION 5   // GPIO5 - Confirmación recibida
#define PULSADOR 15          // GPIO15 - Pulsador

// ==============================================
// VARIABLES GLOBALES
// ==============================================
BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristicLlave = NULL;
BLECharacteristic* pCharacteristicConfirmacion = NULL;

bool wifiConectado = false;
bool bleActivo = false;
bool confirmacionRecibida = false;
bool pulsadorPresionado = false;
bool pulsadorAnterior = HIGH;
unsigned long tiempoConfirmacion = 0;
unsigned long tiempoActivacionBLE = 0;
unsigned long ultimoDebounce = 0;
const unsigned long DEBOUNCE_DELAY = 50;

// Contadores para diagnóstico
int intentosConexion = 0;
int clientesConectados = 0;

// ==============================================
// CALLBACKS BLE CON DIAGNÓSTICO
// ==============================================
class ServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    clientesConectados++;
    Serial.println("\n✅ CLIENTE BLE CONECTADO");
    Serial.print("   Número de clientes: ");
    Serial.println(clientesConectados);
    digitalWrite(LED_BLE, HIGH);
  }

  void onDisconnect(BLEServer* pServer) {
    clientesConectados--;
    Serial.println("\n⚠️ CLIENTE BLE DESCONECTADO");
    Serial.print("   Número de clientes: ");
    Serial.println(clientesConectados);
    digitalWrite(LED_BLE, LOW);
    
    if (bleActivo && clientesConectados == 0) {
      Serial.println("🔄 Reiniciando advertising...");
      delay(500);
      pServer->getAdvertising()->start();
    }
  }
};

class ConfirmacionCallbacks: public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pCharacteristic) {
    Serial.println("\n📩 📩 📩 ¡CALLBACK DE CONFIRMACIÓN ACTIVADO! 📩 📩 📩");
    
    // Método directo para obtener el valor
    String value = pCharacteristic->getValue();
    
    Serial.print("VALOR RECIBIDO: '");
    Serial.print(value);
    Serial.println("'");
    
    Serial.print("LONGITUD: ");
    Serial.println(value.length());
    
    // Mostrar en hexadecimal
    Serial.print("HEX: ");
    for (int i = 0; i < value.length(); i++) {
      Serial.print((uint8_t)value[i], HEX);
      Serial.print(" ");
    }
    Serial.println();
    
    // Mostrar en ASCII
    Serial.print("ASCII: ");
    for (int i = 0; i < value.length(); i++) {
      if (value[i] >= 32 && value[i] <= 126) {
        Serial.print(value[i]);
      } else {
        Serial.print(".");
      }
    }
    Serial.println();
    
    // Verificar confirmación
    if (value == "OK") {
      Serial.println("\n🎯 🎯 🎯 CONFIRMACIÓN 'OK' RECIBIDA 🎯 🎯 🎯");
      confirmacionRecibida = true;
      tiempoConfirmacion = millis();
      digitalWrite(LED_CONFIRMACION, HIGH);
      Serial.println("💡 LED GPIO5 ENCENDIDO");
    } 
    else if (value == "CONFIRMADO") {
      Serial.println("\n🎯 CONFIRMACIÓN 'CONFIRMADO' RECIBIDA");
      confirmacionRecibida = true;
      tiempoConfirmacion = millis();
      digitalWrite(LED_CONFIRMACION, HIGH);
      Serial.println("💡 LED GPIO5 ENCENDIDO");
    }
    else if (value == "1") {
      Serial.println("\n🎯 CONFIRMACIÓN '1' RECIBIDA");
      confirmacionRecibida = true;
      tiempoConfirmacion = millis();
      digitalWrite(LED_CONFIRMACION, HIGH);
      Serial.println("💡 LED GPIO5 ENCENDIDO");
    }
    else {
      Serial.println("\n❌ VALOR NO RECONOCIDO");
      Serial.println("Valores aceptados: 'OK', 'CONFIRMADO', '1'");
    }
  }
};

// ==============================================
// FUNCIONES AUXILIARES
// ==============================================
bool conectarWiFi() {
  Serial.print("📶 Conectando a WiFi: ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  
  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < WIFI_TIMEOUT) {
    delay(500);
    Serial.print(".");
    digitalWrite(LED_WIFI, !digitalRead(LED_WIFI));
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi CONECTADO");
    Serial.print("📡 IP: ");
    Serial.println(WiFi.localIP());
    digitalWrite(LED_WIFI, HIGH);
    return true;
  } else {
    Serial.println("\n❌ Error conectando a WiFi");
    digitalWrite(LED_WIFI, LOW);
    return false;
  }
}

void activarBLE() {
  Serial.println("\n🚀 =========================================");
  Serial.println("🚀 ACTIVANDO SISTEMA BLE COMPLETO");
  Serial.println("🚀 =========================================");
  
  intentosConexion++;
  Serial.print("📊 Intento de activación #");
  Serial.println(intentosConexion);
  
  // 1. Inicializar BLE
  Serial.println("[1] Inicializando dispositivo BLE...");
  BLEDevice::init(BEACON_NAME);
  BLEDevice::setPower(ESP_PWR_LVL_P9);
  Serial.print("   Nombre: ");
  Serial.println(BEACON_NAME);
  
  // 2. Crear servidor
  Serial.println("[2] Creando servidor BLE...");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());
  
  // 3. Crear servicio
  Serial.println("[3] Creando servicio BLE...");
  Serial.print("   UUID Servicio: 0x");
  Serial.println(SERVICE_UUID, HEX);
  BLEService* pService = pServer->createService(BLEUUID((uint16_t)SERVICE_UUID));
  
  // 4. Crear característica de LLAVE
  Serial.println("[4] Creando característica de LLAVE...");
  Serial.print("   UUID Característica: 0x");
  Serial.println(CHARACTERISTIC_LLAVE_UUID, HEX);
  Serial.print("   Propiedades: READ");
  
  pCharacteristicLlave = pService->createCharacteristic(
    BLEUUID((uint16_t)CHARACTERISTIC_LLAVE_UUID),
    BLECharacteristic::PROPERTY_READ
  );
  
  // Configurar valor de la llave
  String llaveGenerada = "";
  for (int i = 0; i < 32; i += 2) {
    char hexByte[3] = {LLAVE_SECRETA_GENERADA[i], LLAVE_SECRETA_GENERADA[i+1], '\0'};
    llaveGenerada += (char)strtoul(hexByte, NULL, 16);
  }
  
  pCharacteristicLlave->setValue(llaveGenerada);
  Serial.print("   Llave configurada: ");
  Serial.print(llaveGenerada.length());
  Serial.println(" bytes");
  
  // 5. Crear característica de CONFIRMACIÓN
  Serial.println("[5] Creando característica de CONFIRMACIÓN...");
  Serial.print("   UUID Característica: 0x");
  Serial.println(CHARACTERISTIC_CONFIRMACION_UUID, HEX);
  Serial.print("   Propiedades: WRITE");
  Serial.println(" (Callback registrado)");
  
  pCharacteristicConfirmacion = pService->createCharacteristic(
    BLEUUID((uint16_t)CHARACTERISTIC_CONFIRMACION_UUID),
    BLECharacteristic::PROPERTY_WRITE
  );
  pCharacteristicConfirmacion->setCallbacks(new ConfirmacionCallbacks());
  
  // 6. Iniciar servicio
  Serial.println("[6] Iniciando servicio...");
  pService->start();
  
  // 7. Configurar advertising
  Serial.println("[7] Configurando advertising...");
  BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
  
  BLEAdvertisementData advertisementData;
  advertisementData.setFlags(0x06);
  advertisementData.setName(BEACON_NAME);
  advertisementData.setCompleteServices(BLEUUID((uint16_t)SERVICE_UUID));
  
  // Datos del fabricante
  String manufacturerData = "";
  manufacturerData += (char)0x4C;
  manufacturerData += (char)0x00;
  for (int i = 0; i < 32; i += 2) {
    char hexByte[3] = {LLAVE_SECRETA_GENERADA[i], LLAVE_SECRETA_GENERADA[i+1], '\0'};
    manufacturerData += (char)strtoul(hexByte, NULL, 16);
  }
  advertisementData.setManufacturerData(manufacturerData);
  
  pAdvertising->setAdvertisementData(advertisementData);
  
  BLEAdvertisementData scanResponseData;
  scanResponseData.addTxPower();
  scanResponseData.setName(BEACON_NAME);
  pAdvertising->setScanResponseData(scanResponseData);
  
  // 8. Iniciar advertising
  Serial.println("[8] Iniciando advertising BLE...");
  pAdvertising->start();
  
  bleActivo = true;
  tiempoActivacionBLE = millis();
  clientesConectados = 0;
  
  Serial.println("\n✅ SISTEMA BLE ACTIVADO CORRECTAMENTE");
  Serial.println("========================================");
  Serial.println("INFORMACIÓN PARA EL RECEPTOR:");
  Serial.println("• Nombre: ESP32-KeyBeacon");
  Serial.println("• Servicio UUID: 0x1234");
  Serial.println("• Característica LLAVE: 0x1111 (READ)");
  Serial.println("• Característica CONFIRMACIÓN: 0x2222 (WRITE)");
  Serial.println("========================================\n");
  Serial.println("⚠️ ESPERANDO CONEXIÓN Y CONFIRMACIÓN...");
}

void desactivarBLE() {
  if (bleActivo) {
    Serial.println("⏹️ Desactivando BLE...");
    BLEDevice::getAdvertising()->stop();
    digitalWrite(LED_BLE, LOW);
    digitalWrite(LED_CONFIRMACION, LOW);
    confirmacionRecibida = false;
    bleActivo = false;
    Serial.println("✅ BLE desactivado");
  }
}

void leerPulsador() {
  bool lectura = digitalRead(PULSADOR);
  
  if (lectura != pulsadorAnterior) {
    ultimoDebounce = millis();
  }
  
  if ((millis() - ultimoDebounce) > DEBOUNCE_DELAY) {
    if (lectura == LOW && !pulsadorPresionado) {
      pulsadorPresionado = true;
      Serial.println("\n🔘 🔘 🔘 PULSADOR PRESIONADO 🔘 🔘 🔘");
      Serial.println("Activando transmisión BLE...");
    }
    
    if (lectura == HIGH && pulsadorPresionado) {
      pulsadorPresionado = false;
    }
  }
  
  pulsadorAnterior = lectura;
}

// ==============================================
// SETUP
// ==============================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n════════════════════════════════════════");
  Serial.println("   EMISOR - DIAGNÓSTICO COMPLETO");
  Serial.println("   Versión 2.3 - Debug avanzado");
  Serial.println("════════════════════════════════════════");
  
  // Configurar pines GPIO
  pinMode(LED_WIFI, OUTPUT);
  pinMode(LED_BLE, OUTPUT);
  pinMode(LED_CONFIRMACION, OUTPUT);
  pinMode(PULSADOR, INPUT_PULLUP);
  
  // Apagar LEDs
  digitalWrite(LED_WIFI, LOW);
  digitalWrite(LED_BLE, LOW);
  digitalWrite(LED_CONFIRMACION, LOW);
  
  // Secuencia de inicio
  Serial.println("💡 Secuencia de inicio LEDs...");
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_WIFI, HIGH);
    digitalWrite(LED_BLE, HIGH);
    digitalWrite(LED_CONFIRMACION, HIGH);
    delay(200);
    digitalWrite(LED_WIFI, LOW);
    digitalWrite(LED_BLE, LOW);
    digitalWrite(LED_CONFIRMACION, LOW);
    delay(200);
  }
  
  // Conectar WiFi (opcional)
  Serial.println("\n[INICIO] Conectando WiFi...");
  wifiConectado = conectarWiFi();
  
  if (!wifiConectado) {
    Serial.println("⚠️ Operando sin WiFi - Solo BLE");
  }
  
  Serial.println("\n✅ SISTEMA LISTO");
  Serial.println("========================================");
  Serial.println("INSTRUCCIONES:");
  Serial.println("1. Presiona el PULSADOR (GPIO15 a GND)");
  Serial.println("2. LED GPIO4 parpadeará (BLE activo)");
  Serial.println("3. Conecta el RECEPTOR");
  Serial.println("4. El receptor debe enviar 'OK'");
  Serial.println("5. LED GPIO5 se encenderá si recibe 'OK'");
  Serial.println("========================================\n");
}

// ==============================================
// LOOP PRINCIPAL
// ==============================================
void loop() {
  // 1. Leer pulsador
  leerPulsador();
  
  // 2. Si se presionó el pulsador y BLE no está activo, activarlo
  if (pulsadorPresionado && !bleActivo) {
    activarBLE();
    pulsadorPresionado = false; // Resetear para evitar múltiples activaciones
  }
  
  // 3. Control de LEDs
  static unsigned long ultimoParpadeo = 0;
  static bool ledEstado = false;
  
  if (bleActivo && clientesConectados == 0) {
    // Parpadeo rápido si BLE activo pero sin clientes
    if (millis() - ultimoParpadeo > 200) {
      ledEstado = !ledEstado;
      digitalWrite(LED_BLE, ledEstado);
      ultimoParpadeo = millis();
    }
  } else if (bleActivo && clientesConectados > 0) {
    // LED fijo si hay clientes conectados
    digitalWrite(LED_BLE, HIGH);
  }
  
  // 4. Manejar confirmación recibida
  if (confirmacionRecibida) {
    // LED confirmación FIJO por 10 segundos
    digitalWrite(LED_CONFIRMACION, HIGH);
    
    // Mostrar tiempo restante
    static unsigned long ultimoReporte = 0;
    if (millis() - ultimoReporte > 1000) {
      int segundosRestantes = 10 - ((millis() - tiempoConfirmacion) / 1000);
      if (segundosRestantes > 0) {
        Serial.print("⏳ LED confirmación activo: ");
        Serial.print(segundosRestantes);
        Serial.println("s");
      }
      ultimoReporte = millis();
    }
    
    // Desactivar después de 10 segundos
    if (millis() - tiempoConfirmacion > 10000) {
      Serial.println("✅ Ciclo completado - Desactivando BLE");
      desactivarBLE();
    }
  }
  
  // 5. Timeout de seguridad (30 segundos sin confirmación)
  if (bleActivo && !confirmacionRecibida && (millis() - tiempoActivacionBLE > 30000)) {
    Serial.println("⏰ TIMEOUT: 30 segundos sin confirmación");
    desactivarBLE();
  }
  
  // 6. Mostrar estado periódicamente
  static unsigned long ultimoEstado = 0;
  if (millis() - ultimoEstado > 3000) {
    Serial.print("\n📊 ESTADO ACTUAL: ");
    
    if (bleActivo) {
      Serial.print("BLE ACTIVO - ");
      Serial.print(clientesConectados);
      Serial.print(" cliente(s) - ");
      
      if (confirmacionRecibida) {
        int segundos = 10 - ((millis() - tiempoConfirmacion) / 1000);
        Serial.print("Confirmación recibida (");
        Serial.print(segundos);
        Serial.print("s restantes)");
      } else {
        int segundos = 30 - ((millis() - tiempoActivacionBLE) / 1000);
        Serial.print("Esperando confirmación (");
        Serial.print(segundos);
        Serial.print("s timeout)");
      }
    } else {
      Serial.print("ESPERANDO PULSADOR");
    }
    
    Serial.println();
    ultimoEstado = millis();
  }
  
  delay(10);
}
