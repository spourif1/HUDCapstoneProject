#include "packet.h"
#include <WiFi.h>
#include <WiFiUdp.h>

int EngineRPM = 0;

int prev_RPM = 0;

char* LORA_MSG = "Sample LORA Message"; // 19 Characters is MAX

float engine_rpm = 0;
float vehicle_speed = 0;

// IMU Data
float pitch = 0;
float roll = 0;

// GPS Data
float latitude = 0;
float longitude = 0;

packet pkt;
WiFiUDP udp;

void setup() {
  HandleOLEDSetup(); 
  HandleOLEDUpdateD1(0, "");
  HandleOLEDUpdateD2(0, "");
  // need to handle wifi setup
  WiFiSetup();
}

void loop() {

  if (WiFiReceive(pkt))
  {

    Serial.print("Packet ID: ");
    Serial.println(pkt.packet_id);

    Serial.print("Engine RPM: ");
    Serial.println(pkt.engine_rpm);

    Serial.print("Pitch: ");
    Serial.println(pkt.pitch);

    Serial.print("Roll: ");
    Serial.println(pkt.roll);

    Serial.print("LoRa Message: ");
    Serial.println(pkt.lora_message);

    Serial.println("-----------------------");
    // if (prev_RPM != EngineRPM)
    // {
    //   HandleOLEDUpdateD1(EngineRPM, LORA_MSG);
    // }
    HandleOLEDUpdateD1(pkt.engine_rpm, pkt.lora_message);
    HandleOLEDUpdateD2(0, pkt.lora_message);
  }
  prev_RPM = EngineRPM;
}
