#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>

#define IMU_ADDRESS 0x28
#define IMU_CLOCK 100000

Adafruit_BNO055 bno = Adafruit_BNO055(55, IMU_ADDRESS, &Wire);

// Structure for storing all IMU measurements
struct IMUData
{
    // Orientation (degrees)
    float pitch;
    float roll;
    float yaw;

    // Acceleration including gravity (m/s^2)
    float accelX;
    float accelY;
    float accelZ;

    // Linear acceleration (m/s^2)
    float linearAccelX;
    float linearAccelY;
    float linearAccelZ;

    // Angular velocity (deg/s)
    float gyroX;
    float gyroY;
    float gyroZ;

    // Magnetic field (uT)
    float magX;
    float magY;
    float magZ;

    // Gravity (m/s^2)
    float gravityX;
    float gravityY;
    float gravityZ;

    // Quaternion
    float quatW;
    float quatX;
    float quatY;
    float quatZ;

    // Temperature (Celsius)
    int8_t temperature;

    // Calibration
    uint8_t systemCal;
    uint8_t gyroCal;
    uint8_t accelCal;
    uint8_t magCal;

    // Diagnostics
    uint8_t systemStatus;
    uint8_t systemError;
    uint8_t selfTest;

    // Communication information
    bool valid;
    unsigned long timestamp;
    unsigned long errorCount;
};

IMUData imuData = {};

bool imuInitialized = false;


// Initialize the IMU
void IMUInit()
{
    imuInitialized = false;
    imuData.valid = false;

    Wire.begin();

    delay(1000);

    if (!bno.begin()) {
        return;
    }

    delay(1000);

    bno.setExtCrystalUse(false);

    Wire.setClock(IMU_CLOCK);

    imuInitialized = true;

    return;
}


// Restart I2C communication
void IMURecover()
{
    Wire.end();
    delay(10);

    Wire.begin();
    Wire.setClock(IMU_CLOCK);

    delay(10);
}


// Read consecutive IMU registers
bool IMURead(uint8_t reg, uint8_t length, uint8_t* data)
{
    for (int attempt = 0; attempt < 3; attempt++) {

        Wire.beginTransmission(IMU_ADDRESS);
        Wire.write(reg);

        int error = Wire.endTransmission(true);

        if (error == 0) {

            delay(5);

            int bytesReceived =
                Wire.requestFrom(IMU_ADDRESS, length);

            if (bytesReceived == length) {

                for (int i = 0; i < length; i++) {
                    data[i] = Wire.read();
                }

                return true;
            }
        }

        while (Wire.available()) {
            Wire.read();
        }

        // Restart communication before retrying
        if (attempt < 2) {
            IMURecover();
        }
    }

    return false;
}


// Combine two bytes into a signed integer
int16_t combineBytes(uint8_t low, uint8_t high)
{
    return (int16_t)(((uint16_t)high << 8) | low);
}


// Retrieve and store all IMU measurements
void IMUSampleHandler(float& pitch, float& roll, float& yaw, float& accel_x, float& accel_y, float& accel_z)
{
    if (!imuInitialized) {
        imuData.valid = false;
        return;
    }

    IMUData& data = imuData;

    uint8_t raw1[24];
    uint8_t raw2[27];

    // Read accelerometer, magnetometer,
    // gyroscope and orientation
    if (!IMURead(0x08, 24, raw1)) {
        data.valid = false;
        data.errorCount++;
        IMURecover();
        return;
    }

    // Read quaternion, linear acceleration,
    // gravity, temperature and diagnostics
    if (!IMURead(0x20, 27, raw2)) {
        data.valid = false;
        data.errorCount++;
        IMURecover();
        return;
    }

    // Accelerometer
    data.accelX = combineBytes(raw1[0], raw1[1]) / 100.0;
    data.accelY = combineBytes(raw1[2], raw1[3]) / 100.0;
    data.accelZ = combineBytes(raw1[4], raw1[5]) / 100.0;

    // Magnetometer
    data.magX = combineBytes(raw1[6], raw1[7]) / 16.0;
    data.magY = combineBytes(raw1[8], raw1[9]) / 16.0;
    data.magZ = combineBytes(raw1[10], raw1[11]) / 16.0;

    // Gyroscope
    data.gyroX = combineBytes(raw1[12], raw1[13]) / 16.0;
    data.gyroY = combineBytes(raw1[14], raw1[15]) / 16.0;
    data.gyroZ = combineBytes(raw1[16], raw1[17]) / 16.0;

    // Orientation
    data.yaw = combineBytes(raw1[18], raw1[19]) / 16.0;
    data.roll = combineBytes(raw1[20], raw1[21]) / 16.0;
    data.pitch = combineBytes(raw1[22], raw1[23]) / 16.0;

    // Quaternion
    data.quatW = combineBytes(raw2[0], raw2[1]) / 16384.0;
    data.quatX = combineBytes(raw2[2], raw2[3]) / 16384.0;
    data.quatY = combineBytes(raw2[4], raw2[5]) / 16384.0;
    data.quatZ = combineBytes(raw2[6], raw2[7]) / 16384.0;

    // Linear acceleration
    data.linearAccelX =
        combineBytes(raw2[8], raw2[9]) / 100.0;

    data.linearAccelY =
        combineBytes(raw2[10], raw2[11]) / 100.0;

    data.linearAccelZ =
        combineBytes(raw2[12], raw2[13]) / 100.0;

    // Gravity
    data.gravityX = combineBytes(raw2[14], raw2[15]) / 100.0;
    data.gravityY = combineBytes(raw2[16], raw2[17]) / 100.0;
    data.gravityZ = combineBytes(raw2[18], raw2[19]) / 100.0;

    // Temperature
    data.temperature = (int8_t)raw2[20];

    // Calibration
    uint8_t calibration = raw2[21];

    data.systemCal = (calibration >> 6) & 0x03;
    data.gyroCal = (calibration >> 4) & 0x03;
    data.accelCal = (calibration >> 2) & 0x03;
    data.magCal = calibration & 0x03;

    // Diagnostics
    data.selfTest = raw2[22];
    data.systemStatus = raw2[25];
    data.systemError = raw2[26];

    // Update original function parameters
    pitch = data.pitch;
    roll = data.roll;
    yaw = data.yaw;
    accel_x = data.accelX;
    accel_y = data.accelY;
    accel_z = data.accelZ;

    // Successful measurement
    data.valid = true;
    data.timestamp = millis();
}
