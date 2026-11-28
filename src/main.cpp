#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include "Adafruit_VEML7700.h"
#include "INA226.h"
#include <ArduinoJson.h>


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
  
  delayTime = 3000; //recommended delay time from datasheet for bme 60000
  
}

void loop() {
  bme.takeForcedMeasurement(); //using force mode
  dataFromSensors d;
  bme280readings(d);
  veml7700readings(d);
  ina226readings(d);
  delay(delayTime);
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



