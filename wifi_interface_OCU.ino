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

#include <pkt.h>
#include <WiFi.h>
#include <WiFiUdp.h>  

WiFiUDP udp;

void WiFiSetup() {
  // Start the WiFi network
  WiFi.beginAP("OCU_Network", "hud"); // Replace with your desired SSID and password
  udp.begin(12345);
  Serial.println("OCU Network Started");
  Serial.println(WiFi.localIP());
}

void PackageData(uint16_t engine_rpm,
                 float vehicle_speed,
                 float pitch,
                 float roll,
                 float yaw,
                 float latitude,
                 float longitude,
                 const char* lora_message
                 packet& pkt)
{
  pkt.packet_id++;
  pkt.timestamp_ms = millis();

  pkt.engine_rpm = engine_rpm;
  pkt.driveshaft_rpm = driveshaft_rpm;
  pkt.vehicle_speed = vehicle_speed;

  pkt.pitch = pitch;
  pkt.roll = roll;
  pkt.yaw  = yaw;

  pkt.latitude = latitude; // Will be zero for now
  pkt.longitude = longitude;

  memcpy(pkt.lora_message, lora_message, 32);
}

void WiFiSend(const packet& pkt) {
  // Send the packet over UDP
  WiFiUDP udp;
  udp.beginPacket("192.168.1.100", 12345); // Replace with the target IP address and port
  udp.write((uint8_t*)&pkt, sizeof(pkt));
  udp.endPacket();
}