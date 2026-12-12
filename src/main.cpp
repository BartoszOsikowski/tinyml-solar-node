#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include "Adafruit_VEML7700.h"
#include "INA226.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "pass.h"

#define uS_TO_S_FACTOR 1000000ULL 
#define TIME_TO_SLEEP  300


Adafruit_BME280 bme;
Adafruit_VEML7700 veml;
INA226 INA0(0x40);
INA226 INA1(0x41);
struct dataFromSensors
{
  float temp;
  float hum;
  float press;
  float lux;
  float v_sol, i_sol, p_sol;
  float v_bat, i_bat, p_bat;
};

unsigned long delayTime;
bool okBME = false, okVEML = false, okINA0 = false, okINA1 = false;
void bme280readings(dataFromSensors &d);
void veml7700readings(dataFromSensors &d);
void ina226readings(dataFromSensors &d);
void jsonAndMQTT(const dataFromSensors &d);


const char* ssid = SECRET_SSID;
const char* password = SECRET_PASSWORD;
const char* server = SECRET_SERVER;

WiFiClient wificlient;
PubSubClient client(wificlient);

bool connectNetwork() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(ssid, password);
    int tries = 0;
    while (WiFi.status() != WL_CONNECTED && tries < 25) { 
      delay(200);
      tries++;
    }
    if (WiFi.status() != WL_CONNECTED) return false;
  }

  if (!client.connected()) {
    client.setServer(server, 1883);
    if (!client.connect("ESP32-A")) {
      return false;
    }
  }
  return true;
}


void setup() {
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(50000); //some sensors only works with this clockspeed
  
  

  okBME  = bme.begin(0x76, &Wire);
  okVEML = veml.begin();

  okINA0 = INA0.begin();
  okINA1 = INA1.begin();

  if (!okBME){
    Serial.println("Could not find a valid BME280");
  }  
  if (!okVEML){
    Serial.println("Could not find a valid VEML7700");
  } 
  if (!okINA0){
    Serial.println("Could not find a valid first INA226");
  } 
  if (!okINA1){
    Serial.println("Could not find a valid second INA226");
  }
  
  
  bme.setSampling(Adafruit_BME280::MODE_FORCED, Adafruit_BME280::SAMPLING_X1, Adafruit_BME280::SAMPLING_X1, Adafruit_BME280::SAMPLING_X1, Adafruit_BME280::FILTER_OFF);
  //weather station mode from datasheet
  INA0.setMaxCurrentShunt(0.8, 0.1);
  INA1.setMaxCurrentShunt(0.8, 0.1);
  
  delay(150);
  //delayTime = 3000; //recommended delay time from datasheet for bme 60000
  
}

void loop() {
  bme.takeForcedMeasurement(); //using force mode
  dataFromSensors d = {};
  bme280readings(d);
  veml7700readings(d);
  ina226readings(d);
  
  jsonAndMQTT(d);
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  esp_deep_sleep_start();
}



void ina226readings(dataFromSensors &d) {
  
  d.v_bat = INA0.getBusVoltage_mV();
  d.i_bat = INA0.getCurrent_mA();
  d.p_bat = INA0.getPower_mW();
  d.v_sol = INA1.getBusVoltage_mV();
  d.i_sol = INA1.getCurrent_mA();
  d.p_sol = INA1.getPower_mW();
}

void veml7700readings(dataFromSensors &d) {
 
  d.lux = veml.readLux(VEML_LUX_AUTO); //lux readings
  //future i can get gain and integration time (if nessesery)
}

void bme280readings(dataFromSensors &d) {
  
  d.temp = bme.readTemperature();
  d.press = bme.readPressure() / 100.0F;
  d.hum = bme.readHumidity();
}

void jsonAndMQTT(const dataFromSensors &d){
  JsonDocument doc;

  doc["temp"] = d.temp;
  doc["hum"] = d.hum;
  doc["press"] = d.press;
  doc["lux"] = d.lux;
  doc["v_sol"] = d.v_sol;
  doc["i_sol"] = d.i_sol;
  doc["p_sol"] = d.p_sol;
  doc["v_bat"] = d.v_bat;
  doc["i_bat"] = d.i_bat;
  doc["p_bat"] = d.p_bat;

  char output[256];

  serializeJson(doc, output);

  if (connectNetwork()) {
    
    client.publish("dom/dane", output);
    client.loop();
    delay(100);
    client.disconnect();
    WiFi.disconnect(false);
    WiFi.mode(WIFI_OFF);
  }
    
  

}

