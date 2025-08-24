#include <WiFi.h>
#include <WebSocketsServer.h>
#include <ESPAsyncWebServer.h>
#include "SPIFFS.h"
#include <ArduinoJson.h>

const char *ssid = "TP-Link_51F6";
const char *password = "46572615";

WebSocketsServer webSocket(81);
AsyncWebServer server(80);
HardwareSerial ArduinoSerial(2);

void requestAllStates(uint8_t num)
{
  ArduinoSerial.println("{\"request\":\"all\"}");
}

void sendToClient(uint8_t num, const char *component, bool status)
{
  StaticJsonDocument<128> doc;
  doc["component"] = component;
  doc["status"] = status;
  String json;
  serializeJson(doc, json);
  webSocket.sendTXT(num, json);
}

void broadcastState(const char *component, bool status)
{
  StaticJsonDocument<128> doc;
  doc["component"] = component;
  doc["status"] = status;
  String json;
  serializeJson(doc, json);
  webSocket.broadcastTXT(json);
}

void sendToArduino(const char *component, bool status)
{
  StaticJsonDocument<128> doc;
  doc["component"] = component;
  doc["status"] = status;
  String json;
  serializeJson(doc, json);
  ArduinoSerial.println(json);
  Serial.println("Enviado para Arduino: " + json);
}

void requestAllStates()
{
  Serial.println("Solicitando ALL ao Arduino...");
  ArduinoSerial.println("{\"request\":\"all\"}");
}

void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length)
{
  if (type == WStype_CONNECTED)
  {
    Serial.printf("Cliente %u conectado\n", num);
    requestAllStates();
  }
  else if (type == WStype_TEXT)
  {
    StaticJsonDocument<128> doc;
    if (deserializeJson(doc, payload, length))
      return;
    const char *component = doc["component"];
    bool status = doc["status"];
    Serial.printf("WS <- navegador: %s=%d\n", component, status);
    sendToArduino(component, status);
  }
}

void setup()
{
  Serial.begin(115200);
  ArduinoSerial.begin(9600, SERIAL_8N1, 25, 26);

  if (!SPIFFS.begin(true))
  {
    Serial.println("Erro ao montar SPIFFS");
    return;
  }

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(SPIFFS, "/index.html", "text/html"); });
  server.serveStatic("/style.css", SPIFFS, "/style.css");
  server.serveStatic("/script.js", SPIFFS, "/script.js");
  server.serveStatic("/favicon.ico", SPIFFS, "/favicon.ico");
  server.serveStatic("/alarm-icon.png", SPIFFS, "/alarm-icon.png");
  server.serveStatic("/bright-icon.png", SPIFFS, "/bright-icon.png");
  server.serveStatic("/plug-icon.jpg", SPIFFS, "/plug-icon.jpg");

  server.begin();

  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);
}

void loop()
{
  webSocket.loop();

  if (ArduinoSerial.available())
  {
    String msg = ArduinoSerial.readStringUntil('\n');
    msg.trim();
    if (!msg.length())
      return;

    Serial.println(String("Arduino -> ") + msg);

    StaticJsonDocument<128> doc;
    if (!deserializeJson(doc, msg))
    {
      const char *component = doc["component"];
      bool status = doc["status"];
      broadcastState(component, status);
    }
    else
    {
      Serial.println("Falha ao parsear JSON do Arduino");
    }
  }
}
