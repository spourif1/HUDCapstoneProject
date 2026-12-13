#ifndef OCU_H
#define OCU_H

#include <Arduino.h>
#include "packet.h"

// hall_effect.ino
void HandleHallEffectSetup();
int  HallEffectSampleEngine();
int  HallEffectSampleDriveshaftToSpeed();


// imu.ino
void IMUInit();
void IMUSampleHandler(float& pitch, float& roll, float& yaw, float& accel_x, float& accel_y, float& accel_z);

// LoRa.ino
void LoRaSetup();
bool LoRaPoll();
const char* LoRaGetMessage();

// wifi_interface_OCU.ino
void WiFiSetup();
void PackageData(uint16_t engine_rpm, float vehicle_speed, float pitch, float roll,
                 float yaw, float accel_x, float accel_y,
                 float accel_z, float latitude, float longitude,
                 const char* lora_message, packet& pkt);
bool WiFiSend(const packet& pkt);

#endif