/*
  RECEPTOR - VERIFICA DATOS DEL FABRICANTE
*/

#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

// ==============================================
// CONFIGURACIÓN SENSIBLE (desde secrets.h)
// ==============================================
#include "secrets.h"

#define LED_PIN 2
#define BEACON_NAME "ESP32-KeyBeacon"
#define LLAVE_ESPERADA LLAVE_SECRETA

BLEScan* pScanner = nullptr;
bool ledActivo = false;
unsigned long tiempoLlave = 0;

class VerificadorDatos : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice dispositivo) {
    if (!dispositivo.haveName()) return;
    
    String nombre = String(dispositivo.getName().c_str());
    
    if (nombre == BEACON_NAME) {
      Serial.println("\n🎯 BEACON DETECTADO");
      Serial.println("==================");
      Serial.print("MAC: ");
      Serial.println(dispositivo.getAddress().toString().c_str());
      Serial.print("RSSI: ");
      Serial.println(dispositivo.getRSSI());
      
      // VERIFICAR DATOS DEL FABRICANTE
      if (dispositivo.haveManufacturerData()) {
        Serial.println("✅ TIENE DATOS DEL FABRICANTE");
        
        String mfgData = dispositivo.getManufacturerData();
        Serial.print("Longitud: ");
        Serial.println(mfgData.length());
        
        // Mostrar TODOS los bytes en hex
        Serial.print("Bytes HEX: ");
        for (int i = 0; i < mfgData.length(); i++) {
          char hex[3];
          sprintf(hex, "%02X", (uint8_t)mfgData[i]);
          Serial.print(hex);
          Serial.print(" ");
          
          // Nueva línea cada 8 bytes
          if ((i + 1) % 8 == 0) Serial.println();
        }
        Serial.println();
        
        // Mostrar como texto
        Serial.print("Como texto: ");
        for (int i = 0; i < mfgData.length(); i++) {
          uint8_t byteVal = mfgData[i];
          if (byteVal >= 32 && byteVal <= 126) {
            Serial.print((char)byteVal);
          } else {
            Serial.print(".");
          }
        }
        Serial.println();
        
        // Verificar que tenga al menos 18 bytes
        if (mfgData.length() >= 18) {
          // Bytes 0-1: ID del fabricante (debería ser 4C 00)
          Serial.print("ID Fabricante: ");
          Serial.print((uint8_t)mfgData[0], HEX);
          Serial.println((uint8_t)mfgData[1], HEX);
          
          // Extraer llave (bytes 2-17)
          String llaveRecibida = "";
          for (int i = 2; i < 18; i++) {
            char hex[3];
            sprintf(hex, "%02X", (uint8_t)mfgData[i]);
            llaveRecibida += hex;
          }
          
          Serial.print("Llave recibida: ");
          Serial.println(llaveRecibida);
          
          if (llaveRecibida == LLAVE_ESPERADA) {
            Serial.println("🎯 ¡LLAVE CORRECTA! Activando LED...");
            ledActivo = true;
            tiempoLlave = millis();
            digitalWrite(LED_PIN, HIGH);
            
            if (pScanner) {
              pScanner->stop();
            }
          }
        } else {
          Serial.println("⚠️  Datos insuficientes (< 18 bytes)");
        }
      } else {
        Serial.println("❌ NO TIENE DATOS DEL FABRICANTE");
        Serial.println("El emisor no está configurando manufacturerData");
      }
      
      Serial.println("==================\n");
    }
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n════════════════════════════════════════");
  Serial.println("   RECEPTOR - VERIFICANDO DATOS FABRICANTE");
  Serial.println("════════════════════════════════════════");
  
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Parpadeo inicial
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
    delay(200);
  }
  
  BLEDevice::init("ESP32-Receptor-Verifica");
  pScanner = BLEDevice::getScan();
  pScanner->setAdvertisedDeviceCallbacks(new VerificadorDatos());
  pScanner->setActiveScan(true);
  pScanner->setInterval(100);
  pScanner->setWindow(99);
  
  Serial.println("Receptor listo. Verificando datos del fabricante...\n");
}

void loop() {
  if (ledActivo) {
    if (millis() - tiempoLlave > 10000) {
      ledActivo = false;
      digitalWrite(LED_PIN, LOW);
      Serial.println("LED apagado - Reanudando escaneo");
    } else {
      digitalWrite(LED_PIN, (millis() % 1000) < 500);
      delay(100);
      return;
    }
  }
  
  Serial.println("🔍 Escaneando...");
  pScanner->start(3, false);
  pScanner->clearResults();
  delay(2000);
}
