#include "ping1d.h"
#include "HardwareSerial.h"
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GPS.h>

// UART-2 pins on ESP32 are GPIO 17 and 16
const int RX2_PIN = 16;  // RX2 label on ESP32 is pin 16
const int TX2_PIN = 17;  // TX2 label on ESP32 is pin 17
const int LED_PIN = 2;   // onboard LED is pin 2

HardwareSerial pingSerial(2);  // create hardware serial stream for Ping2 data
Ping1D ping { pingSerial };    // initialize data stream

Adafruit_GPS GPS(&Wire);       // initialize GPS data stream

const char* ssid = "ESP32";    // access point username and password, NULL for open AP
const char* password = "FortLewisEdu";

WiFiServer server(1234);       // port 1234 for TCP traffic

String output = "";

void setup() {
    // start sonar hardware serial stream at 9600 baud (max for Ping2)
    pingSerial.begin(9600, SERIAL_8N1, RX2_PIN, TX2_PIN);

    // start GPS hardware I2C stream at 0x10
    GPS.begin(0x10);
    GPS.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCONLY); // selects minimum data logging for faster speeds
    GPS.sendCommand(PMTK_SET_NMEA_UPDATE_1HZ);    // 1 Hz update rate 

    // serial port at 115200 baud 
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);  // set LED pin as output
    Serial.println("Initialized program");

    // initialize access point
    Serial.print("Initializing access point");
    WiFi.softAP(ssid, password);

    // print the IP address
    IPAddress IP = WiFi.softAPIP(); // default address
    Serial.println("Access point IP: ");
    Serial.println(IP);

    server.begin();

    // attempt initialization of Ping1D sensor
    while (!ping.initialize()) {
        Serial.println("Ping2 error");
        delay(2000);
    }
}

void loop() {
    WiFiClient client = server.available(); // check for client
    if (client) {
      Serial.println("New connection"); 
      while (client.connected()) {
        if (GPS.available()) {              // check for GPS data
          char c = GPS.read();
          if (GPS.newNMEAreceived()) {
            if (GPS.parse(GPS.lastNMEA())) {  
                output = "";
                output +=  String(GPS.hour) + "," + String(GPS.minute) + "," + String(GPS.seconds);
                if (GPS.fix) {
                  //originally in DDMM.MMMM... format, divide by 100 to get DD.MMMM... 
                  float latitude = GPS.latitude / 100.0;
                  float longitude = GPS.longitude / 100.0;
                  output += "," + String(latitude, 8) + "," + String(longitude, 8);
                } 
                else {
                    output += ",nofx,nofx";
                }
            }
          }
        }
    

        // update Ping sensor (if ping sensor is not working data wont be transmitted
        if (ping.update()) {
          int dist = ping.distance();
    

          // Print values to serial monitor
          Serial.print("Distance: ");
          Serial.print(dist);
          Serial.print("\tGPS: ");
          Serial.println(output);

          client.println(String(dist) + "," + output);    // output data to client in the format DEPTH,LAT,LON
        

        } 
        else {
          Serial.println("No update received from Ping2");
          digitalWrite(LED_PIN, !digitalRead(LED_PIN));
          delay(1000);
        }
      }
    }


    
    else if (!client){      //repeat of code above without client output (CHANGE THIS TO FUNCTIONS YOU ANIMAL)
      if (GPS.available()) {
          char c = GPS.read();
          if (GPS.newNMEAreceived()) {
            if (GPS.parse(GPS.lastNMEA())) {
                output = "";
                output +=  String(GPS.hour) + "," + String(GPS.minute) + "," + String(GPS.seconds);
                if (GPS.fix) {
                  //originally in DDMM.MMMM... format, divide by 100 to get DD.MMMM... lat & lon = N & W or S & E etc, signal sign of coordinaes
                  int latsn;
                  int lonsn;
                  
                  if (GPS.lat == 'N'){
                    latsn = 1;
                  }
                  else latsn = -1;

                  if(GPS.lon == 'E'){
                    lonsn = 1;
                  }
                  else lonsn = -1;
                  
                  float latitude = (GPS.latitude / 100.0) * latsn;
                  float longitude = (GPS.longitude / 100.0) * lonsn;
                  output += "," + String(latitude, 8) + "," + String(longitude, 8);
                } 
                else {
                    output += ",nofx,nofx";
                }
            }
          }
        }
    

        // update Ping sensor
        if (ping.update()) {
          int dist = ping.distance();
    

          // Print values to serial monitor
          Serial.print("Distance: ");
          Serial.print(dist);
          Serial.print("\tGPS: ");
          Serial.println(output);        

        } 
        else {
          Serial.println("No update received from Ping2");
          digitalWrite(LED_PIN, !digitalRead(LED_PIN));
          delay(1000);
        }
    }
}
