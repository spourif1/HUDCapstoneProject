#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#define SPI_4_WIRE
//#define PAR_8080
//#define I2C

//------------------------------------------------------------------------------
#define SER_DEBUG
#ifdef PAR_8080
  #undef SER_DEBUG
#endif

//==============================================================================
#define OLED_RESET1_PIN 7
#define OLED_RESET2_PIN 6
#define OLED_CS1_PIN    3
#define OLED_CS2_PIN    4
#define OLED_DC_PIN     2

#define CLR_CS1    digitalWrite(OLED_CS1_PIN, LOW)
#define SET_CS1    digitalWrite(OLED_CS1_PIN, HIGH)

#define CLR_CS2    digitalWrite(OLED_CS2_PIN, LOW)
#define SET_CS2    digitalWrite(OLED_CS2_PIN, HIGH)

#define CLR_RESET1 digitalWrite(OLED_RESET1_PIN, LOW)
#define SET_RESET1 digitalWrite(OLED_RESET1_PIN, HIGH)

#define CLR_RESET2 digitalWrite(OLED_RESET2_PIN, LOW)
#define SET_RESET2 digitalWrite(OLED_RESET2_PIN, HIGH)

#define CLR_DC     digitalWrite(OLED_DC_PIN, LOW)
#define SET_DC     digitalWrite(OLED_DC_PIN, HIGH)

#define OLED_WIDTH 128
#define OLED_PAGES 7

uint8_t OLED_FrameBufferD1[OLED_PAGES][OLED_WIDTH];
uint8_t OLED_FrameBufferD2[OLED_PAGES][OLED_WIDTH];

#ifdef SPI_4_WIRE
  #include <SPI.h>
  #define OLED_SPI SPI1
#endif

#ifdef I2C
  #include <Wire.h>
#endif

#include "CFAL12856A0_0151_B_Splash.h"
#include "DCU.h"

void LoadFullFrameTemplates();
void FramePrintText(const char* text, uint8_t page, uint8_t column, int display);

//==============================================================================
#define MAX_BRIGHT (0x8F)

//==============================================================================
void writeCommand(uint8_t command)
{
  // Write command register for OLED 1
  CLR_DC;
  CLR_CS1;

  OLED_SPI.transfer(command);

  SET_CS1;

  // Write command register for OLED 2
  CLR_DC;
  CLR_CS2;

  OLED_SPI.transfer(command);

  SET_CS2;
}

//==============================================================================
void writeDataD1(uint8_t data)
{
  // Select OLED 1 data register
  SET_DC;
  CLR_CS1;

  OLED_SPI.transfer(data);

  SET_CS1;
}

//==============================================================================
void writeDataD2(uint8_t data)
{
  // Select OLED 2 data register
  SET_DC;
  CLR_CS2;

  OLED_SPI.transfer(data);

  SET_CS2;
}

//==============================================================================
// Instruction Setting
//==============================================================================

void Set_Start_Column(uint8_t d)
{
  // Set lower column start address
  writeCommand(0x00 + d % 16);

  // Set higher column start address
  writeCommand(0x10 + d / 16);
}

//==============================================================================
void Set_Column_Address(uint8_t a, uint8_t b)
{
  writeCommand(0x21);
  writeCommand(a);
  writeCommand(b);
}

//==============================================================================
void Set_Page_Address(uint8_t a, uint8_t b)
{
  writeCommand(0x22);
  writeCommand(a);
  writeCommand(b);
}

//==============================================================================
void Set_Start_Page(uint8_t d)
{
  writeCommand(0xB0 | d);
}

//==============================================================================
// Show Regular Pattern (Full Screen)
//==============================================================================

void Fill_RAM(uint8_t Data)
{
  OLED_SPI.beginTransaction(
    SPISettings(8000000, MSBFIRST, SPI_MODE0)
  );

  uint8_t i;
  uint8_t j;

  for (i = 0; i < 8; i++)
  {
    Set_Start_Page(i);
    Set_Start_Column(0x00);

    for (j = 0; j < 128; j++)
    {
      writeDataD1(Data);
      writeDataD2(Data);
    }
  }

  OLED_SPI.endTransaction();
}

//==============================================================================
void Fill_RAM_CheckerBoard(void)
{
  OLED_SPI.beginTransaction(
    SPISettings(8000000, MSBFIRST, SPI_MODE0)
  );

  uint8_t page;
  uint8_t column;

  for (page = 0; page < 8; page++)
  {
    Set_Start_Page(page);
    Set_Start_Column(0x00);

    for (column = 0; column < 128; column++)
    {
      if (0 == (column & 0x01))
      {
        writeDataD1(0x55);
        writeDataD2(0x55);
      }
      else
      {
        writeDataD1(0xAA);
        writeDataD2(0xAA);
      }
    }
  }

  OLED_SPI.endTransaction();
}

//==============================================================================
#define XLevelL    0x00
#define XLevelH    0x10
#define XLevel     ((XLevelH & 0x0F) * 16 + XLevelL)
#define HRES       128
#define VRES       56
#define Brightness 0xBF

//==============================================================================
// OLED Initialization
//==============================================================================

void OLED_Init()
{
  // Reset both OLEDs
  CLR_RESET1;
  CLR_RESET2;

  delay(1);

  SET_RESET1;
  SET_RESET2;

  delay(120);

  OLED_SPI.beginTransaction(
    SPISettings(8000000, MSBFIRST, SPI_MODE0)
  );

  // Set Command Lock
  writeCommand(0xFD);
  writeCommand(0x12);

  // Display Off
  writeCommand(0xAE);

  // Set Display Clock Divide Ratio / Oscillator Frequency
  writeCommand(0xD5);
  writeCommand(0x30);

  // Set Multiplex Ratio
  writeCommand(0xA8);
  writeCommand(0x37);

  // Set Display Offset
  writeCommand(0xD3);
  writeCommand(0x08);

  // Set Mapping RAM Display Start Line
  writeCommand(0x40);

  // Set SEG / Column Mapping
  writeCommand(0xA1);

  // Set COM / Row Scan Direction
  writeCommand(0xC8);

  // Set COM Pins Hardware Configuration
  writeCommand(0xDA);
  writeCommand(0x12);

  // Set Contrast Control
  writeCommand(0x81);
  writeCommand(0x8F);

  // Set Pre-Charge and Discharge Period
  writeCommand(0xD9);
  writeCommand(0x25);

  // Set VCOMH Deselect Level
  writeCommand(0xDB);
  writeCommand(0x34);

  // Set Entire Display On / Off
  writeCommand(0xA4);

  // Set Normal Display
  writeCommand(0xA6);

  OLED_SPI.endTransaction();

  // Clear both displays
  Fill_RAM(0x00);

  // Load OLED frame templates into RAM
  LoadFullFrameTemplates();

  OLED_SPI.beginTransaction(
    SPISettings(8000000, MSBFIRST, SPI_MODE0)
  );

  // Display On
  writeCommand(0xAF);

  OLED_SPI.endTransaction();
}

//==============================================================================
// Reverse Bits
//==============================================================================

uint8_t reverseBits(uint8_t b)
{
  b = (b >> 4) | (b << 4);
  b = ((b & 0xCC) >> 2) | ((b & 0x33) << 2);
  b = ((b & 0xAA) >> 1) | ((b & 0x55) << 1);

  return b;
}

//==============================================================================
// Send Command to an Individual OLED
//==============================================================================

void writeCommandToDisplay(uint8_t command, int display)
{
  CLR_DC;

  if (display == 1)
  {
    CLR_CS1;

    OLED_SPI.transfer(command);

    SET_CS1;
  }
  else if (display == 2)
  {
    CLR_CS2;

    OLED_SPI.transfer(command);

    SET_CS2;
  }
}

//==============================================================================
// Send Full Frame to Selected OLED
//==============================================================================

void showImage(const uint8_t image[OLED_PAGES][OLED_WIDTH], int display)
{
  if (display != 1 && display != 2)
    return;

  OLED_SPI.beginTransaction(
    SPISettings(8000000, MSBFIRST, SPI_MODE0)
  );

  // Send seven visible pages and clear the eighth controller page
  for (uint8_t y = 0; y <= OLED_PAGES; y++)
  {
    // Set page and column addresses
    writeCommandToDisplay(0xB0 | y, display);
    writeCommandToDisplay(0x00, display);
    writeCommandToDisplay(0x10, display);

    // Select data register
    SET_DC;

    // Select the OLED
    if (display == 1)
      CLR_CS1;
    else
      CLR_CS2;

    // Send the entire page while chip select remains asserted
    for (uint8_t x = 0; x < OLED_WIDTH; x++)
    {
      uint8_t data = 0x00;

      if (y < OLED_PAGES)
        data = image[OLED_PAGES - 1 - y][x];

      OLED_SPI.transfer(data);
    }

    // Deselect the OLED
    if (display == 1)
      SET_CS1;
    else
      SET_CS2;
  }

  OLED_SPI.endTransaction();
}

//==============================================================================
// Load Frame Templates
//==============================================================================

void LoadFullFrameTemplates()
{
  for (uint8_t page = 0; page < OLED_PAGES; page++)
  {
    for (uint8_t column = 0; column < OLED_WIDTH; column++)
    {
      OLED_FrameBufferD1[page][column] =
        FullFrameD1[page][column];

      OLED_FrameBufferD2[page][column] =
        FullFrameD2[page][column];
    }
  }
}

//==============================================================================
// Write Character into OLED Frame Buffer
//==============================================================================

void FramePrintChar(char character,
                    uint8_t page,
                    uint8_t column,
                    int display)
{
  if (page >= OLED_PAGES ||
      column >= OLED_WIDTH ||
      (display != 1 && display != 2))
  {
    return;
  }

  // Convert lowercase letters to uppercase
  if (character >= 'a' && character <= 'z')
    character -= 32;

  const uint8_t* font = nullptr;

  // Select alphabet font
  if (character >= 'A' && character <= 'Z')
  {
    font = alphabetFont[character - 'A'];
  }

  // Select numerical font
  else if (character >= '0' && character <= '9')
  {
    font = numberFont[character - '0'];
  }

  // Select miscellaneous font
  else if (character == ':')
  {
    font = miscFont[0];
  }
  else if (character == '/')
  {
    font = miscFont[1];
  }

  // Write five character columns and one blank column
  for (uint8_t x = 0; x < 6; x++)
  {
    uint8_t targetColumn = column + x;

    if (targetColumn >= OLED_WIDTH)
      break;

    uint8_t data = 0x00;

    if (font != nullptr && x < 5)
    {
      data = font[x];
    }
    else if (character == '-' && x < 5)
    {
      data = 0x08;
    }

    // Write to the selected frame buffer
    if (display == 1)
    {
      OLED_FrameBufferD1[page][targetColumn] = data;
    }
    else
    {
      OLED_FrameBufferD2[page][targetColumn] = data;
    }
  }
}

//==============================================================================
// Write Number into OLED Frame Buffer
//==============================================================================

void FramePrintNumber(int number,
                      uint8_t page,
                      uint8_t column,
                      int display)
{
  char buffer[12];

  snprintf(buffer, sizeof(buffer), "%d", number);

  FramePrintText(buffer, page, column, display);
}

//==============================================================================
// Write String into OLED Frame Buffer
//==============================================================================

void FramePrintText(const char* text,
                    uint8_t page,
                    uint8_t column,
                    int display)
{
  if (text == nullptr)
    return;

  while (*text != '\0')
  {
    if (column >= OLED_WIDTH)
      break;

    FramePrintChar(*text, page, column, display);

    column += 6;
    text++;
  }
}

//==============================================================================
// OLED Setup
//==============================================================================

void HandleOLEDSetup()
{
  // Configure GPIO pins
  pinMode(OLED_RESET1_PIN, OUTPUT);
  pinMode(OLED_RESET2_PIN, OUTPUT);
  pinMode(OLED_CS1_PIN, OUTPUT);
  pinMode(OLED_CS2_PIN, OUTPUT);
  pinMode(OLED_DC_PIN, OUTPUT);

  // Set initial GPIO states
  SET_CS1;
  SET_CS2;
  SET_RESET1;
  SET_RESET2;
  CLR_DC;

  // Initialize alternate SPI interface
  OLED_SPI.begin();

  // Initialize both OLEDs
  OLED_Init();

  // Display initial frame templates
  showImage(OLED_FrameBufferD1, 1);
  showImage(OLED_FrameBufferD2, 2);

  #ifdef SER_DEBUG
    Serial.println("OLED Init Done");
  #endif
}

//==============================================================================
// Update OLED Display 1
//==============================================================================

void HandleOLEDUpdateD1(int RPM_Data, char* LORA_MSG)
{
  // Restore display 1 frame template
  memcpy(OLED_FrameBufferD1,
         FullFrameD1,
         sizeof(OLED_FrameBufferD1));

  // Display RPM label
  FramePrintText("RPM:", 1, 10, 1);

  // Limit maximum displayed RPM
  if (RPM_Data > 9999)
    RPM_Data = 9999;

  // Display RPM data
  if (RPM_Data >= 100)
  {
    FramePrintNumber(RPM_Data, 1, 35, 1);
  }
  else
  {
    FramePrintText("N/A", 1, 35, 1);
  }

  // Display up to 32 LoRa characters across two pages
  if (LORA_MSG != nullptr)
  {
    for (uint8_t i = 0; i < 32 && LORA_MSG[i] != '\0'; i++)
    {
      uint8_t page = 4 + i / 19;
      uint8_t column = 10 + (i % 19) * 6;

      FramePrintChar(LORA_MSG[i], page, column, 1);
    }
  }

  // Send completed frame
  showImage(OLED_FrameBufferD1, 1);
}

//==============================================================================
// Update OLED Display 2
//==============================================================================

void HandleOLEDUpdateD2(int RPM_Data, char* LORA_MSG)
{
  // Display 2 remains a test display
  (void)RPM_Data;
  (void)LORA_MSG;

  // Restore display 2 frame template
  memcpy(OLED_FrameBufferD2,
         FullFrameD2,
         sizeof(OLED_FrameBufferD2));

  FramePrintText("DISPLAY 2", 1, 10, 2);

  // Send completed frame
  showImage(OLED_FrameBufferD2, 2);
}

//==============================================================================