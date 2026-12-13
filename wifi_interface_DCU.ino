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
#include "packet.h"
#include <WiFi.h>
#include <WiFiUdp.h>

#define UDP_PORT 12345

void WiFiSetup()
{
    // Connect to the OCU WiFi network
    WiFi.begin("OCU_Network", "hud12345");

    // Print the DCU's assigned IP address
    Serial.print("DCU IP Address: ");
    Serial.println(WiFi.localIP());

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(1000);
        Serial.println("Connecting to OCU...");
    }

    Serial.println("Connected to OCU");
    Serial.println(WiFi.localIP());

    int result = udp.begin(UDP_PORT);

    Serial.print("UDP Initialization Result: ");
    Serial.println(result);
    Serial.flush();
}

bool WiFiReceive(packet& pkt)
{
    // int packet_size = udp.parsePacket();

    // // Verify that the incoming packet is the correct size
    // if (packet_size == sizeof(packet))
    // {
    //     return udp.read((uint8_t*)&pkt, sizeof(packet))
    //            == sizeof(packet);
    // }

    // // Discard incorrectly sized packets
    // if (packet_size > 0)
    // {
    //     while (udp.available())
    //     {
    //         udp.read();
    //     }
    // }

    // return false;
    int packet_size = udp.parsePacket();

    if (packet_size <= 0)
    {
        return false;
    }

    // Verify that the incoming packet is the correct size
    if (packet_size == sizeof(packet))
    {
        return udp.read((uint8_t*)&pkt, sizeof(packet))
               == sizeof(packet);
    }

    // Discard incorrectly sized packets
    Serial.print("Packet Size Mismatch: ");
    Serial.println(packet_size);

    uint8_t discard_buffer[64];

    while (packet_size > 0)
    {
        int read_size = packet_size;

        if (read_size > sizeof(discard_buffer))
        {
            read_size = sizeof(discard_buffer);
        }

        int bytes_read = udp.read(discard_buffer, read_size);

        if (bytes_read <= 0)
        {
            break;
        }

        packet_size -= bytes_read;
    }

    return false;
}

void UnpackageData(const packet& pkt)
{
    // Vehicle Telemetry
    engine_rpm = pkt.engine_rpm;
    vehicle_speed = pkt.vehicle_speed;

    // IMU Data
    pitch = pkt.pitch;
    roll = pkt.roll;

    // GPS Data
    latitude = pkt.latitude;
    longitude = pkt.longitude;

    // LoRa Data
    memcpy(LORA_MSG, pkt.lora_message, 32);
    LORA_MSG[32] = '\0';
}