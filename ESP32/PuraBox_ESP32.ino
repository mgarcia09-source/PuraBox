#include <WiFi.h>
#include <WebServer.h>
#include "BluetoothSerial.h"

// Verificación de Bluetooth habilitado en la placa
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run make menuconfig to enable it
#endif

BluetoothSerial SerialBT;

// Configuración WiFi AP
const char* ssid = "PuraBox_WiFi";
IPAddress local_ip(192, 168, 4, 1);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);
WebServer server(80);

String lastStatus = "TAPA:CERRADA";

void setup() {
  // Comunicación con el Arduino UNO (G19=RX2, G18=TX2)
  Serial2.begin(9600, SERIAL_8N1, 19, 18);

  // 1. Iniciar Bluetooth Classic (SPP)
  SerialBT.begin("PuraBox-BT");

  // 2. Iniciar WiFi AP
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(local_ip, gateway, subnet);
  WiFi.softAP(ssid);

  // Endpoint para enviar comandos desde la App por WiFi
  server.on("/cmd", [](){
    if (server.hasArg("val")) {
      String cmd = server.arg("val");
      Serial2.println(cmd); // Enviar al Arduino
    }
    server.send(200, "text/plain", "OK");
  });

  // Endpoint para consultar estado desde la App por WiFi
  server.on("/status", [](){
    server.send(200, "text/plain", lastStatus);
  });

  server.begin();
}

void loop() {
  // Atender peticiones WiFi HTTP
  server.handleClient();

  // 1. Escuchar si la App envía algo por Bluetooth Classic
  if (SerialBT.available()) {
    String cmdBT = SerialBT.readStringUntil('\n');
    cmdBT.trim();
    if (cmdBT.length() > 0) {
      Serial2.println(cmdBT); // Enviar directo al Arduino
    }
  }

  // 2. Escuchar lo que responde el Arduino y reenviarlo a WiFi y Bluetooth
  if (Serial2.available()) {
    String status = Serial2.readStringUntil('\n');
    status.trim();

    if (status.length() > 0) {
      lastStatus = status;
      // Reenviar respuesta del Arduino a la app por Bluetooth
      SerialBT.println(lastStatus);
    }
  }
}
