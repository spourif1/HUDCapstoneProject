//////////////////////////////////////////////////////////////////////////////////
// Company: CMPE Capstone 2026-2027
// Engineer: Duncan Walsh
//
// Create Date: 12/12/2026
// Design Name: wifi_interface
// Module Name: WiFi Interface
// Project Name: Onboard Computation Unit
// Target Devices: Arduino Giga R1
// Tool Versions: Arduino IDE
// Description: An interface for the Onboard Computation unit to start a WiFi network and communicate using UDP.
//
// Dependencies: Packet.h
//
// Revision: 1
//
//////////////////////////////////////////////////////////////////////////////////
#include "ocu.h"
#include <WiFi.h>
#include <WiFiUdp.h>

WiFiUDP udp;

void WiFiSetup() {
  // Start the WiFi network
  int ap_status = WiFi.beginAP("OCU_Network", "hud12345"); // Replace with your desired SSID and password
  Serial.print("beginAP status: ");
  Serial.println(ap_status);
  if (ap_status == WL_AP_LISTENING) {
    Serial.println("AP started OK");
  } else {
    Serial.println("AP failed to start");
  }

  if (udp.begin(12345) == 1) {
    Serial.println("UDP begin OK");
  } else {
    Serial.println("UDP begin FAILED");
  }

  Serial.println("OCU Network Started");
  Serial.println(WiFi.localIP());
}

void PackageData(uint16_t engine_rpm,
                 float vehicle_speed,
                 float pitch,
                 float roll,
                 float yaw,
                 float accel_x,
                 float accel_y,
                 float accel_z,
                 float latitude,
                 float longitude,
                 const char* lora_message,
                 packet& pkt)
{
  pkt.packet_id++;
  pkt.timestamp_ms = millis();

  pkt.engine_rpm = engine_rpm;
  //pkt.OutputGear_rpm = driveshaft_rpm;

  //pkt.vehicle_speed = vehicle_speed;
  pkt.vehicle_speed = 0;

  pkt.pitch = pitch;
  pkt.roll = roll;

  pkt.accel_x = accel_x;
  pkt.accel_y = accel_y;
  pkt.accel_z = accel_z;

  pkt.latitude = latitude; // Will be zero for now
  pkt.longitude = longitude;

  memcpy(pkt.lora_message, lora_message, 32);
}

// Sends the packet over UDP. Returns true if it went out.
bool WiFiSend(const packet& pkt) {
  int began = udp.beginPacket("192.168.3.2", 12345); // Receiver IP and port
  size_t written = udp.write((uint8_t*)&pkt, sizeof(pkt));
  int ended = udp.endPacket();
  return (began > 0) && (written == sizeof(pkt)) && (ended > 0);
}