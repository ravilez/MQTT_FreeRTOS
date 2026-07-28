/*
  Example animated analogue meters

  Needs Font 2 (also Font 4 if using large scale label)

  Make sure all the display driver and pin connections are correct by
  editing the User_Setup.h file in the TFT_eSPI library folder.

  #########################################################################
  ###### DON'T FORGET TO UPDATE THE User_Setup.h FILE IN THE LIBRARY ######
  #########################################################################

  Requires widget library here:
  https://github.com/Bodmer/TFT_eWidget
*/

#include <Arduino.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <PubSubClient.h>

#include <TFT_eSPI.h>     // Hardware-specific library
#include <TFT_eWidget.h>  // Widget library

WiFiMulti wifiMulti;
WiFiClient espClient;
PubSubClient mqtt_client(espClient);

const char* ssid_1 = "MEO-4D7760";      // The SSID (name) of the Wi-Fi network you want to connect to
const char* password_1 = "ec64bd04cc";  // The password of the Wi-Fi network
const char* ssid_2 = "ZTE_70C5C4";      // The SSID (name) of the Wi-Fi network you want to connect to
const char* password_2 = "00119739";    // The password of the Wi-Fi network
const char* ssid_3 = "ZTE_70C5C4_RPT";  // The SSID (name) of the Wi-Fi network you want to connect to
const char* password_3 = "00119739";    // The password of the Wi-Fi network

const char* mqtt_broker = "microspx.ddns.net";
const int mqtt_port = 1883;
const char* mqtt_topic = "NodeMCU-Portalegre-1/telemetry";


TFT_eSPI tft  = TFT_eSPI();      // Invoke custom library

MeterWidget   temp  = MeterWidget(&tft);

#define LOOP_PERIOD 35 // Display updates every 35 ms

float temperature = 0.0;

// 8 - define function for highwater mark
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t xTask);
TimerHandle_t highwaterTimer; // define data types for the highwater mark timer
BaseType_t hwTimerStarted; 

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message received on topic: ");
  Serial.println(topic);
  processPayload(payload, length);
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

void setup(void) 
{
  tft.init();
  tft.setRotation(0);
  Serial.begin(115200); // For debug

  startWiFi();  // Start a Wi-Fi access point, and try to connect to some given access points. Then wait for either an AP or STA connection
  mqtt_client.setServer(mqtt_broker, mqtt_port);
  mqtt_client.setServer(mqtt_broker, mqtt_port);
  mqtt_client.setCallback(mqttCallback);
  connectToMQTT();
  
  // Colour zones are set as a start and end percentage of full scale (0-100)
  // If start and end of a colour zone are the same then that colour is not used
  //            --Red--  -Org-   -Yell-  -Grn-
  temp.setZones(75, 100, 50, 75, 25, 50, 0, 25); // Example here red starts at 75% and ends at 100% of full scale
  // Meter is 239 pixels wide and 126 pixels high
  temp.analogMeter(40, 0, 40, "ºC", "0", "10", "20", "30", "40");    // Draw analogue meter at 0, 0
}


void connectToMQTT() {
  int retries = 5;
  while (!mqtt_client.connected() && retries >= 0) {
    String client_id = "esp32-" + String(WiFi.macAddress());
    if (mqtt_client.connect(client_id.c_str())) {
      mqtt_client.subscribe(mqtt_topic);
    } else {
      delay(5000);
    }
    retries--;
  }

  if (!mqtt_client.connected())
    Serial.println("MQTT connection failed");
}

void loop() 
{
  static int d = 0;
  static uint32_t updateTime = 0; 
 

  if (millis() - updateTime >= LOOP_PERIOD) 
  {

    // Handle MQTT engine health
    if (!mqtt_client.connected()) {
      Serial.println("MQTT connection lost. Resetting socket...");
      mqtt_client.disconnect(); 
      delay(10); // Tiny pause just to let the network socket clear
      
      connectToMQTT();  
    }

    // Keep the MQTT connection alive. This now runs thousands of times 
    // per second without the delay(1000) blocking it!
    mqtt_client.loop();
  
    updateTime = millis();

    d += 4; if (d > 360) d = 0;

    amps.updateNeedle(temperature, 0);

    // Create a Sine wave for testing, value is in range 0 - 100
    float value = 50.0 + 50.0 * sin((d + 0) * 0.0174532925);

    float voltage;
    voltage = mapValue(value, (float)0.0, (float)100.0, (float)0.0, (float)10.0);
    //Serial.print(", V = "); Serial.println(voltage);
    volts.updateNeedle(voltage, 0);
    
    float resistance;
    resistance = mapValue(value, (float)0.0, (float)100.0, (float)0.0, (float)100.0);
    //Serial.print(", R = "); Serial.println(resistance);
    ohms.updateNeedle(resistance, 0);
  }
}

float mapValue(float ip, float ipmin, float ipmax, float tomin, float tomax)
{
  return tomin + (((tomax - tomin) * (ip - ipmin))/ (ipmax - ipmin));
}

void startWiFi() {                      // Try to connect to some given access points. Then wait for a connection
  wifiMulti.addAP(ssid_1, password_1);  // add Wi-Fi networks you want to connect to
  wifiMulti.addAP(ssid_2, password_2);
  wifiMulti.addAP(ssid_3, password_3);

  uint8_t counter = 0;
  Serial.println("Connecting");
  while (wifiMulti.run() != WL_CONNECTED && counter < 5) {  // Wait for the Wi-Fi to connect
    delay(250);
    Serial.print('.');
    counter++;
  }

  if (wifiMulti.run() != WL_CONNECTED) {
    Serial.println("\r\n");
    Serial.print("Wifi NOT connected");
  } else {
    Serial.println("\r\n");
    Serial.print("Connected to ");
    Serial.println(WiFi.SSID());  // Tell us what network we're connected to
    Serial.print("IP address:\t");
    Serial.print(WiFi.localIP());  // Send the IP address of the ESP8266 to the computer
    Serial.println("\r\n");
 }
}

void processPayload(byte* payload, int length) {
  // Convert byte array to string
  String jsonString = String((char*)payload);

  // Allocate JSON document
  DynamicJsonDocument doc(512);

  // Parse JSON
  DeserializationError error = deserializeJson(doc, jsonString);
  if (error) {
    Serial.print("JSON parse failed: ");
    Serial.println(error.c_str());
    return;
  }

  // Extract temperature
  temperature = doc["weather"]["temperature"];

  Serial.print("Temperature: ");
  Serial.println(temperature);
}