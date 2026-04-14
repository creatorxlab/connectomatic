#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>
#include <map>
#include <ArduinoJson.h>

const char *wifi_SSID = "";
const char *wifi_Password = "";
int ssidAddress = 0;
int passwordAddress = ssidAddress + 32;
char storedSSID[64] = "";
char storedPassword[64] = "";

IPAddress staticIP(192, 168, 55, 55);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
ESP8266WebServer server(80);

std::map<String, int> pinNames = {
    {"D1", D1},
    {"D2", D2},
    {"D3", D3},
    {"D4", D4}};

void readCredentials()
{
  Serial.println("Reading Stored Credentials");
  EEPROM.begin(512);
  for (int i = 0; i < sizeof(storedSSID); ++i)
  {
    storedSSID[i] = EEPROM.read(ssidAddress + i);
  }
  storedSSID[sizeof(storedSSID) - 1] = '\0';
  for (int i = 0; i < sizeof(storedPassword); ++i)
  {
    storedPassword[i] = EEPROM.read(passwordAddress + i);
  }
  storedPassword[sizeof(storedPassword) - 1] = '\0';
  wifi_SSID = storedSSID;
  wifi_Password = storedPassword;
  Serial.println("Stored SSID: ");
  Serial.println(wifi_SSID);
  Serial.println("Stored Password: ");
  Serial.println(wifi_Password);
}

void writeCredentials(const char *newSSID, const char *newPassword)
{
  Serial.println("Writing Credentials");
  for (int i = 0; i < sizeof(storedSSID); ++i)
  {
    EEPROM.write(ssidAddress + i, newSSID[i]);
  }
  for (int i = 0; i < sizeof(storedPassword); ++i)
  {
    EEPROM.write(passwordAddress + i, newPassword[i]);
  }
  EEPROM.commit();
}

int getPinFromName(const String &pinName)
{
  auto it = pinNames.find(pinName);
  return (it != pinNames.end()) ? it->second : -1;
}

void handleRoot()
{
  server.send(200, "text/plain", "ConnectOMatic");
}

void handleOnOff(const String &pinName, bool isOn)
{
  int pin = getPinFromName(pinName);
  if (pin == -1)
  {
    server.send(404, "text/plain", "INVALID_PIN");
  }
  else
  {
    digitalWrite(pin, isOn ? LOW : HIGH);
    server.send(200, "text/plain", "SUCCESS");
  }
}

void handleInitWifi()
{
  String payload = server.arg("plain");
  DynamicJsonDocument doc(256);
  deserializeJson(doc, payload);
  const char *newSSID = doc["ssid"];
  const char *newPassword = doc["password"];
  writeCredentials(newSSID, newPassword);
  server.send(200, "text/plain", "SUCCESS_AND_RESTARTING");
  delay(5000);
  ESP.restart();
}

void setup()
{
  Serial.begin(115200);
  readCredentials();

  if (strcmp(wifi_SSID, "") == 0)
  {
    WiFi.softAPConfig(staticIP, gateway, subnet);
    WiFi.softAP("ConnectOMatic", "passWord");
    Serial.println("Access Point Started");
    Serial.println("Access Point IP: ");
    Serial.println(WiFi.softAPIP());
  }
  else
  {
    WiFi.begin(wifi_SSID, wifi_Password);
    Serial.println("\nWiFi Connecting");
    int retries = 0;
    while (WiFi.status() != WL_CONNECTED && retries < 10)
    {
      delay(6000);
      Serial.print(".");
      retries++;
    }
    if (WiFi.status() == WL_CONNECTED)
    {
      Serial.println("\nWiFi Connected");
      Serial.println("My IP: ");
      Serial.println(WiFi.localIP());
    }
    else
    {
      Serial.println("\nFailed To Connect To Wifi!");
      Serial.println("\nRestarting To Access Point...");
      writeCredentials("", "");
      delay(1000);
      ESP.restart();
    }
  }
  for (const auto &entry : pinNames)
  {
    pinMode(entry.second, OUTPUT);
    digitalWrite(entry.second, HIGH);
  }
  server.on("/", handleRoot);
  server.on("/on", []()
            { handleOnOff(server.arg("pin"), true); });
  server.on("/off", []()
            { handleOnOff(server.arg("pin"), false); });
  server.on("/initwifi", HTTP_POST, handleInitWifi);
  server.begin();
}

void loop()
{
  server.handleClient();
}
