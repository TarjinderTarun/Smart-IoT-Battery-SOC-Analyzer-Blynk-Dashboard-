// --- Blynk and WiFi Credentials ---
#define BLYNK_TEMPLATE_ID   "xxxx"
#define BLYNK_TEMPLATE_NAME "Smart Battery"
#define BLYNK_AUTH_TOKEN    "XXXXXXX"

char ssid[] = "Airel_lali_1699";          // Your WiFi Network Name
char pass[] = "9988bk7dh";       // Your WiFi Password

// --- Library Includes ---
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <SoftwareSerial.h>

// --- SoftwareSerial Setup (Used for PC Debugging on NodeMCU) ---
// NodeMCU D8 (TX) is used for a separate SoftwareSerial debug output.
#define DEBUG_RX D7 
#define DEBUG_TX D8 

// The 'uno' object is now used for PC debug output (optional)
SoftwareSerial uno(DEBUG_RX, DEBUG_TX); 
BlynkTimer timer;

// --- Virtual Pin Definitions for Blynk Widgets ---
#define VIRTUAL_PIN_VOLTAGE V1 
#define VIRTUAL_PIN_CURRENT V2 
#define VIRTUAL_PIN_SOC V3     
#define VIRTUAL_PIN_STATUS V4  

// --- Thresholds (MUST MATCH UNO thresholds) ---
#define VOLTAGE_HIGH_THRESHOLD 4.09 
#define VOLTAGE_LOW_THRESHOLD 3.20  

// Global variable to store the latest voltage for status checks
float latestVoltage = 0.0;

BLYNK_CONNECTED() {
  uno.println("✔ Blynk Connected"); // Output debug to the SoftwareSerial port
}

/**
 * @brief Reads data from the Arduino Uno using the NodeMCU's Hardware Serial (RX/TX).
 * This ensures fast, reliable data reception.
 */
void readUNO() {
  // Check NodeMCU's Hardware Serial for incoming data (from UNO D1/TX)
  if (Serial.available()) {
    // Read the incoming string until the newline character
    String data = Serial.readStringUntil('\n'); 
    data.trim(); 
    
    // Check if the string has the expected format (at least two commas)
    int c1 = data.indexOf(',');
    int c2 = data.indexOf(',', c1 + 1);

    if (c1 > 0 && c2 > 0) {
      latestVoltage = data.substring(0, c1).toFloat(); 
      float current = data.substring(c1 + 1, c2).toFloat(); 
      float soc = data.substring(c2 + 1).toFloat();

      // Send sensor data to Blynk
      Blynk.virtualWrite(VIRTUAL_PIN_VOLTAGE, latestVoltage);
      Blynk.virtualWrite(VIRTUAL_PIN_CURRENT, current);
      Blynk.virtualWrite(VIRTUAL_PIN_SOC, soc);
      
      uno.print("Data Received & Sent: V=");
      uno.println(latestVoltage);
    } else {
      uno.print("Error: Incomplete data received: ");
      uno.println(data);
    }
  }
}

/**
 * @brief Checks the voltage and sends a status text to Blynk V4.
 */
void checkStatusAndDisplay() {
  String statusMessage = "WAITING FOR DATA"; // Default status
  
  // Only check thresholds if we have received a valid voltage
  if (latestVoltage > 0.1) {
    statusMessage = "OK";
    if (latestVoltage >= VOLTAGE_HIGH_THRESHOLD) {
      statusMessage = "BATTERY HIGH";
    } else if (latestVoltage <= VOLTAGE_LOW_THRESHOLD) {
      statusMessage = "BATTERY LOW";
    }
  }
  
  // Update Blynk Virtual Pin V4
  Blynk.virtualWrite(VIRTUAL_PIN_STATUS, statusMessage);
  
  // Debug output
  uno.print("Blynk Status: ");
  uno.println(statusMessage);
}

void setup() {
  // 1. Initialize SoftwareSerial for PC debugging (optional)
  uno.begin(9600); 
  
  // 2. Initialize NodeMCU's HARDWARE Serial to RECEIVE data from the Uno
  Serial.begin(9600); 

  uno.println("Connecting WiFi...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Set up timers (5 seconds interval)
  timer.setInterval(5000L, readUNO);
  timer.setInterval(5000L, checkStatusAndDisplay); 
}

void loop() {
  Blynk.run();
  timer.run();
}
