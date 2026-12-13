//////////////////////////////////////////////////////////////////////////////////
// Company: CMPE Capstone 2026-2027
// Engineer: Duncan Walsh
// 
// Create Date: 12/12/2026
// Design Name: packet
// Module Name: Packet
// Project Name: HUD Unified
// Target Devices: Arduino Giga R1
// Tool Versions: Arduino IDE
// Description: Packet structure definition for UDP communication
// 
// Dependencies: Packet.h
// 
// Revision: 1
// 
//////////////////////////////////////////////////////////////////////////////////

#ifndef PACKET_H
#define PACKET_H

#include <stdint.h>

#define LORA_MSG_SIZE 32

typedef struct
{
    uint32_t packet_id;
    uint32_t timestamp_ms;

    uint16_t engine_rpm;
    
    float vehicle_speed;
    
    float pitch;
    float roll;

    float accel_x;
    float accel_y;
    float accel_z;

    float latitude;
    float longitude;

    char lora_message[LORA_MSG_SIZE];

} packet;

#endif