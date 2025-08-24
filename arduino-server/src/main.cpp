#include <ArduinoJson.h>
#include <SoftwareSerial.h>

SoftwareSerial Esp(3, 2); // RX, TX

bool brightStatus = false;
bool plugStatus = false;
bool alarmStatus = false;

void applyOutputs()
{
  digitalWrite(13, brightStatus);
  digitalWrite(12, plugStatus);
  digitalWrite(11, alarmStatus);
}

void sendState(const char *component, bool status)
{
  StaticJsonDocument<128> doc;
  doc["component"] = component;
  doc["status"] = status;
  serializeJson(doc, Esp);
  Esp.println();
}

void sendAllStates()
{
  sendState("bright", brightStatus);
  sendState("plug", plugStatus);
  sendState("alarm", alarmStatus);
}

void handleMsg(const String &msg)
{
  StaticJsonDocument<128> doc;
  auto err = deserializeJson(doc, msg);
  if (err)
  {
    Serial.print("JSON err: ");
    Serial.println(err.c_str());
    return;
  }

  if (doc.containsKey("request"))
  {
    if (strcmp(doc["request"], "all") == 0)
    {
      Serial.println(">> Req all: enviando estados");
      sendAllStates();
    }
    return;
  }

  const char *name = doc["component"];
  bool status = doc["status"];

  if (strcmp(name, "bright") == 0)
    brightStatus = status;
  else if (strcmp(name, "plug") == 0)
    plugStatus = status;
  else if (strcmp(name, "alarm") == 0)
    alarmStatus = status;

  applyOutputs();
  sendState(name, status);
}

void setup()
{
  Serial.begin(9600);
  Esp.begin(9600);

  pinMode(13, OUTPUT);
  pinMode(12, OUTPUT);
  pinMode(11, OUTPUT);
  applyOutputs();

  Serial.println("Arduino pronto (UNO + SoftwareSerial em 10/11).");
}

void loop()
{
  if (Esp.available())
  {
    String msg = Esp.readStringUntil('\n');
    msg.trim();
    if (msg.length())
    {
      Serial.print("<- ESP32: ");
      Serial.println(msg);
      handleMsg(msg);
    }
  }
}
