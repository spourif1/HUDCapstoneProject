#include "ocu.h"

int EngineRPM = 0;
int prev_RPM = 0;
float Speed = 0.0;
const char* LoRa_MSG = "";

// Hall effect pin: 7

packet pkt = {};
float pitch = 0.0;
float roll = 0.0;
float yaw = 0.0;

float accel_x = 0.0;
float accel_y = 0.0;
float accel_z = 0.0;
float GForce = 0.0;

const unsigned long SEND_INTERVAL_MS = 100;   // 10? packets per second
unsigned long last_send_ms = 0;

void setup() {
  HandleHallEffectSetup();
  WiFiSetup();
  LoRaSetup();
  IMUInit();

  Serial.print("Packet size: ");   // Should match sizeof(packet) on the receiver
  Serial.println(sizeof(packet));
}

void loop() {
  EngineRPM = HallEffectSampleEngine();
  Speed = HallEffectSampleDriveshaftToSpeed();
  IMUSampleHandler(pitch, roll,yaw, accel_x,accel_y,accel_z);
  LoRaPoll();
  GForce = (sqrt(sq(accel_x) + sq(accel_y) + sq(accel_z))) / 9.80665;

  // Package and send at a fixed rate instead of every loop
  if (millis() - last_send_ms >= SEND_INTERVAL_MS) {
    last_send_ms = millis();
    LoRa_MSG = LoRaGetMessage();
    PackageData(EngineRPM, 0, pitch, roll, yaw, GForce, 0, 0, LoRa_MSG, pkt); // EngineRPM, Speed, Pitch, Roll, Yaw, Lat, Long, LoRa, Packet
    WiFiSend(pkt);
  }
}