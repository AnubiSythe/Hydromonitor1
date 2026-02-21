//##################################################################################################################
//##                                      ELET2415 DATA ACQUISITION SYSTEM CODE                                   ##
//##                                                                                                              ##
//##################################################################################################################

// LIBRARY IMPORTS
#include <rom/rtc.h> 
#include <math.h>  // https://www.tutorialspoint.com/c_standard_library/math_h.htm 
#include <ctype.h>

// ADD YOUR IMPORTS HERE
#include <PubSubClient.h>
#include <FastLED.h>
#include <DHT.h>


#ifndef _WIFI_H 
#include <WiFi.h>
#endif

#ifndef STDLIB_H
#include <stdlib.h>
#endif

#ifndef STDIO_H
#include <stdio.h>
#endif

#ifndef ARDUINO_H
#include <Arduino.h>
#endif 
 
#ifndef ARDUINOJSON_H
#include <ArduinoJson.h>
#endif

 

// DEFINE VARIABLES
#define ARDUINOJSON_USE_DOUBLE      1 

// DEFINE THE CONTROL PINS FOR THE DHT22 
#define NUM_LEDS 7

#define DATA_PIN 27

#define DHTPIN 26

#define DHTTYPE DHT22



// MQTT CLIENT CONFIG  
static const char* pubtopic      = "620174440";                    // Add your ID number here
static const char* subtopic[]    = {"620174440_sub","/elet2415"};  // Array of Topics(Strings) to subscribe to
static const char* mqtt_server   = "www.yanacreations.com";         // Broker IP address or Domain name as a String 
static uint16_t mqtt_port        = 1883;

// WIFI CREDENTIALS
const char* ssid       = "MonaConnect";     // Add your Wi-Fi ssid
const char* password   = ""; // Add your Wi-Fi password 




// TASK HANDLES 
TaskHandle_t xMQTT_Connect          = NULL; 
TaskHandle_t xNTPHandle             = NULL;  
TaskHandle_t xLOOPHandle            = NULL;  
TaskHandle_t xUpdateHandle          = NULL;
TaskHandle_t xButtonCheckeHandle    = NULL;  

// FUNCTION DECLARATION   
void checkHEAP(const char* Name);   // RETURN REMAINING HEAP SIZE FOR A TASK
void initMQTT(void);                // CONFIG AND INITIALIZE MQTT PROTOCOL
unsigned long getTimeStamp(void);   // GET 10 DIGIT TIMESTAMP FOR CURRENT TIME
void callback(char* topic, byte* payload, unsigned int length);
void initialize(void);
bool publish(const char *topic, const char *payload); // PUBLISH MQTT MESSAGE(PAYLOAD) TO A TOPIC
void vButtonCheck( void * pvParameters );
void vUpdate( void * pvParameters );  
bool isNumber(double number);
 

/* Declare your functions below */ 
double convert_Celsius_to_fahrenheit(double c);
double convert_fahrenheit_to_Celsius(double f);
double calcHeatIndex(double Temp, double Humid);


/* Init class Instances for the DHT22 etcc */
 DHT dht(DHTPIN, DHTTYPE);
  

//############### IMPORT HEADER FILES ##################
#ifndef NTP_H
#include "NTP.h"
#endif

#ifndef MQTT_H
#include "mqtt.h"
#endif

// Temporary Variables 
CRGB ledArray[NUM_LEDS];
double lastValidT = 0.0;
double lastValidH = 0.0;

void setup() {
  Serial.begin(115200);  // INIT SERIAL  

  // INITIALIZE ALL SENSORS AND DEVICES
    FastLED.addLeds<WS2812B, DATA_PIN>(ledArray, NUM_LEDS);  // GRB ordering is assumed
  
  Serial.println(F("DHTxx test!"));

  dht.begin();
  
  /* Add all other necessary sensor Initializations and Configurations here */
  for(int x=0; x<7; x++){
      ledArray[x] = CRGB( 240, 0, 240); // R, G, B range for each value is 0 to 255
      FastLED.setBrightness( 200 ); // Ranges from 0 to 255
      FastLED.show(); // Send changes to LED array
      vTaskDelay(50 / portTICK_PERIOD_MS);
    }

    // 3. ITERATIVELY, TURN OFF ALL REMAINING LED(s).
    for(int x=0; x<NUM_LEDS; x++){
      ledArray[x] = CRGB::Black;
      FastLED.setBrightness( 200 );
      FastLED.show();
      vTaskDelay(50 / portTICK_PERIOD_MS);
    }

  initialize();     // INIT WIFI, MQTT & NTP 
  // vButtonCheckFunction(); // UNCOMMENT IF USING BUTTONS INT THIS LAB, THEN ADD LOGIC FOR INTERFACING WITH BUTTONS IN THE vButtonCheck FUNCTION
    xTaskCreate(
  vUpdate,
  "UpdateTask",
  4096,
  (void*)1,
  1,
  &xUpdateHandle
);
  }
  


void loop() {
    // put your main code here, to run repeatedly:  
       if (!mqtt.connected()) {
    initMQTT();   // or reconnect()
  }
  mqtt.loop();
   
    vTaskDelay(1000 / portTICK_PERIOD_MS);    
}


unsigned long getTimeStamp(void) {
    time_t now;
    time(&now);
    return now;
}
  
//####################################################################
//#                          UTIL FUNCTIONS                          #       
//####################################################################
void vButtonCheck( void * pvParameters )  {
    configASSERT( ( ( uint32_t ) pvParameters ) == 1 );     
      
    for( ;; ) {
        // Add code here to check if a button(S) is pressed
        // then execute appropriate function if a button is pressed  

        vTaskDelay(200 / portTICK_PERIOD_MS);  
    }
}

void vUpdate( void * pvParameters )  {
    configASSERT( ( ( uint32_t ) pvParameters ) == 1 );    
      
    vTaskDelay(3000 / portTICK_PERIOD_MS);  // let DHT stabilize

   for( ;; ) {

    double h = dht.readHumidity();
    double t = dht.readTemperature();

    // If failed OR zero OR unreasonable → use previous values
    if (isnan(t) || isnan(h) || t == 0 || h == 0) {
        Serial.println("⚠ Invalid DHT reading — using last valid values");

        t = lastValidT;
        h = lastValidH;
    }
    else {
        // Save new valid readings
        lastValidT = t;
        lastValidH = h;

        Serial.print("Temperature: ");
        Serial.print(t);
        Serial.println(" °C");

        Serial.print("Humidity: ");
        Serial.print(h);
        Serial.println(" %");
    }

    // Now safe to calculate heat index
    double Tf = convert_Celsius_to_fahrenheit(t);
    double heatIndexF = calcHeatIndex(Tf, h);
    double heatIndex = convert_fahrenheit_to_Celsius(heatIndexF);

    StaticJsonDocument<256> doc;
    doc["id"] = 620174440;
    doc["timestamp"] = getTimeStamp();
    doc["temperature"] = t;
    doc["humidity"] = h;
    doc["heatindex"] = heatIndex;

    char buffer[256];
    serializeJson(doc, buffer);

    Serial.print("MQTT JSON: ");
    Serial.println(buffer);

    if (mqtt.connected()) {
        publish(pubtopic, buffer);
    } else {
        Serial.println("⚠ MQTT not connected");
    }

    vTaskDelay(2000 / portTICK_PERIOD_MS);
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  // PROCESS MESSAGE
  StaticJsonDocument<256> doc;
  deserializeJson(doc, payload, length);
  
  const char* type = doc["type"]; 

  if (strcmp(type, "controls") == 0){
    // 1. EXTRACT ALL PARAMETERS: NODES, RED,GREEN, BLUE, AND BRIGHTNESS FROM JSON OBJECT
    const int brightness = doc["brightness"];
    const int leds = doc["leds"];
    const int red = doc["color"]["r"];
    const int green = doc["color"]["g"];
    const int blue = doc["color"]["b"];
    const int alpha = doc["color"]["a"];
    // 2. ITERATIVELY, TURN ON LED(s) BASED ON THE VALUE OF NODES. Ex IF NODES = 2, TURN ON 2 LED(s)
     for(int x=0; x<leds; x++){
      ledArray[x] = CRGB( green, red, blue); // R, G, B range for each value is 0 to 255
      FastLED.setBrightness( brightness ); // Ranges from 0 to 255
      FastLED.show(); // Send changes to LED array
      vTaskDelay(50 / portTICK_PERIOD_MS);
    }
    // 3. ITERATIVELY, TURN OFF ALL REMAINING LED(s).
        for(int x=leds; x<NUM_LEDS; x++){
      ledArray[x] = CRGB::Black;
      FastLED.setBrightness( brightness );
      FastLED.show();
      vTaskDelay(50 / portTICK_PERIOD_MS);
    }
  }
}

bool publish(const char *topic, const char *payload){   
     bool res = false;
     try{
        res = mqtt.publish(topic,payload);
        // Serial.printf("\nres : %d\n",res);
        if(!res){
          res = false;
          throw false;
        }
     }
     catch(...){
      Serial.printf("\nError (%d) >> Unable to publish message\n", res);
     }
  return res;
}



//***** Complete the util functions below ******

double convert_Celsius_to_fahrenheit(double c){    
    // CONVERTS INPUT FROM °C TO °F. RETURN RESULTS   
    return (9.0/5.0)*c + 32.0;    
}

double convert_fahrenheit_to_Celsius(double f){    
    // CONVERTS INPUT FROM °F TO °C. RETURN RESULT 
    return (f - 32.0) * 5.0 / 9.0;   
}

double calcHeatIndex(double Temp, double Humid){
    // CALCULATE AND RETURN HEAT INDEX USING EQUATION FOUND AT https://byjus.com/heat-index-formula/#:~:text=The%20heat%20index%20formula%20is,an%20implied%20humidity%20of%2020%25
    return -42.379 + (2.04901523 * Temp) + (10.14333127 * Humid) - (0.22475541 * Temp * Humid) - (0.00683783 * Temp * Temp) - (0.05481717 * Humid * Humid) + (0.00122874 * Temp * Temp * Humid) + (0.00085282 * Temp * Humid * Humid) - (0.00000199 * Temp * Temp * Humid * Humid);
}
 

bool isNumber(double number){       
        char item[20];
        snprintf(item, sizeof(item), "%f\n", number);
        if( isdigit(item[0]) )
          return true;
        return false; 
} 
