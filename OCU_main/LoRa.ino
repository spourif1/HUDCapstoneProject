#include "ocu.h"
#define LORA_LINE_MAX 128                    // Longest raw line we accept from the Heltec

const char lora_waiting[LORA_MSG_SIZE] = "Waiting...";
char lora_msg[LORA_MSG_SIZE] = "";           // Latest message text, always null-terminated
char lora_line[LORA_LINE_MAX];               // Line currently being received
size_t lora_line_len = 0;

void LoRaSetup() {
  Serial1.begin(9600);                       // Must match the Meshtastic serial baud
}

// Call once per loop(). Reads whatever has arrived without waiting.
// Returns true if a new message was stored this call.
bool LoRaPoll() {
  bool got_new = false;

  while (Serial1.available()) {
    char c = Serial1.read();

    if (c == '\n') {                         // End of line: process it
      lora_line[lora_line_len] = '\0';
      if (LoRaHandleLine(lora_line)) {
        got_new = true;
      }
      lora_line_len = 0;
    } else if (c != '\r') {                  // Ignore carriage returns
      if (lora_line_len < LORA_LINE_MAX - 1) {
        lora_line[lora_line_len++] = c;      // Extra characters past the limit are dropped
      }
    }
  }

  return got_new;
}

// Pulls the text out of a "sender: text" line and stores it in lora_msg.
bool LoRaHandleLine(const char* line) {
  if (line[0] == '\0') return false;         // Skip blank lines

  const char* sep = strstr(line, ": ");
  if (sep == NULL) return false;             // Not a text message

  const char* text = sep + 2;                // Drop the broken sender name

  strncpy(lora_msg, text, LORA_MSG_SIZE - 1);  // Longer messages are cut to 31 characters
  lora_msg[LORA_MSG_SIZE - 1] = '\0';
  return true;
}

// Latest message received, or "" if none yet.
const char* LoRaGetMessage() {
    if (lora_msg[0] == '\0') {
    return lora_waiting;
  } else {
    return lora_msg;
  }
}