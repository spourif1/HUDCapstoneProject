#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>

// ---------------------------------------------------------------------------
// Arduino GIGA R1 configuration
// ---------------------------------------------------------------------------
// The GIGA has three I2C buses:
//   Wire  : SDA = D20, SCL = D21   (default here)
//   Wire1 : SDA1 / SCL1 header pins
//   Wire2 : D8 / D9
// If you move the IMU to another bus, change IMU_WIRE and set the two pin
// numbers below to that bus's SDA and SCL pins (check the GIGA pinout).
#define IMU_WIRE     Wire
#define IMU_SDA_PIN  20
#define IMU_SCL_PIN  21

#define IMU_ADDRESS 0x28
#define IMU_CLOCK   100000

Adafruit_BNO055 bno = Adafruit_BNO055(55, IMU_ADDRESS, &IMU_WIRE);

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


// Open-drain style pin helpers used only during bus clearing.
// "Release" lets the pull-up take the line high; "low" actively drives it low.
static void releaseLine(uint8_t pin)
{
    pinMode(pin, INPUT_PULLUP);
}

static void driveLineLow(uint8_t pin)
{
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
}


// Free a stuck I2C bus.
// If the BNO055 was interrupted mid-transfer it can hold SDA low, and simply
// restarting the Wire peripheral will not release it. Clocking SCL up to nine
// times lets the sensor finish its byte, then a STOP condition resets the bus.
// Must be called while the Wire peripheral is stopped.
void IMUBusClear()
{
    releaseLine(IMU_SDA_PIN);
    releaseLine(IMU_SCL_PIN);
    delayMicroseconds(10);

    for (int i = 0; i < 9 && digitalRead(IMU_SDA_PIN) == LOW; i++) {
        driveLineLow(IMU_SCL_PIN);
        delayMicroseconds(5);
        releaseLine(IMU_SCL_PIN);
        delayMicroseconds(5);
    }

    // Generate a STOP condition: SDA goes low to high while SCL is high
    driveLineLow(IMU_SDA_PIN);
    delayMicroseconds(5);
    releaseLine(IMU_SCL_PIN);
    delayMicroseconds(5);
    releaseLine(IMU_SDA_PIN);
    delayMicroseconds(5);
}


// Initialize the IMU
void IMUInit()
{
    imuInitialized = false;
    imuData.valid = false;

    IMU_WIRE.begin();

    delay(1000);

    // Note: bno.begin() calls Wire.begin() internally. On the GIGA core every
    // begin() recreates the bus at the default speed, so the clock is set
    // afterwards.
    if (!bno.begin()) {
        return;
    }

    delay(1000);

    bno.setExtCrystalUse(false);

    IMU_WIRE.setClock(IMU_CLOCK);

    imuInitialized = true;

    return;
}


// Restart I2C communication
void IMURecover()
{
    IMU_WIRE.end();
    delay(10);

    IMUBusClear();

    IMU_WIRE.begin();
    IMU_WIRE.setClock(IMU_CLOCK);

    delay(10);
}


// Read consecutive IMU registers
bool IMURead(uint8_t reg, uint8_t length, uint8_t* data)
{
    for (int attempt = 0; attempt < 3; attempt++) {

        IMU_WIRE.beginTransmission((uint8_t)IMU_ADDRESS);
        IMU_WIRE.write(reg);

        int error = IMU_WIRE.endTransmission(true);

        if (error == 0) {

            delay(5);

            int bytesReceived =
                IMU_WIRE.requestFrom((uint8_t)IMU_ADDRESS, (size_t)length);

            if (bytesReceived == length) {

                for (int i = 0; i < length; i++) {
                    data[i] = IMU_WIRE.read();
                }

                return true;
            }
        }

        while (IMU_WIRE.available()) {
            IMU_WIRE.read();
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

}