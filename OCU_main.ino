int EngineRPM = 0;
int prev_RPM = 0;
float Speed = 0.0;

// Hall effect pin: 7

const char* LORA_MSG = "Sample LORA Message"; // 19 Characters is MAX

packet pkt = {};
float pitch = 0.0;
float roll = 0.0;
float yaw = 0.0;

void setup() {
  HandleHallEffectSetup();
  WiFiSetup();
  LoRaSetup();
  // need to handle wifi setup
}

void loop() {
  EngineRPM = HallEffectSampleEngine();
  Speed = HallEffectSampleDriveshaftToSpeed();
  IMUSampleHandler(pitch, roll, yaw);
  LoRaPoll();
  // need to handle wifi send
  PackageData(EngineRPM, 0, 0, 0, 0, 0, 0, LoRaGetMessage(), pkt); // EngineRPM, Speed, Pitch, Roll, Yaw, Lat, Long, LoRa, Packet
  WiFiSend(pkt);
}