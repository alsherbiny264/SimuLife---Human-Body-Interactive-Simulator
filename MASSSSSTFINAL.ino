/*
 * ESP32 Controller with OLED Display and Button Interface
 * 
 * This code implements:
 * - OLED display for status and data visualization
 * - 12 button inputs with debouncing
 * - ESP-NOW wireless communication
 * - Real-time compression data reception and display
 * - Compression rate calculation and monitoring
 */

#include <Adafruit_GFX.h>      // Graphics library for display
#include <Adafruit_SH110X.h>   // OLED display driver
#include "WiFi.h"              // WiFi functionality
#include <esp_now.h>           // ESP-NOW protocol
#include "BITMAP.h"            // Custom bitmap images

// OLED display configuration
#define SCREEN_WIDTH 128       // Display width in pixels
#define SCREEN_HEIGHT 64       // Display height in pixels
#define OLED_RESET -1         // Reset pin (-1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C   // I2C address for display
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Data structure for receiving compression measurements
struct CompressionData {
  float distance;              // Distance measurement
  unsigned int compressionCount;// Number of compressions
  float compressionRate;       // Rate of compressions
};

// Variable to store received compression data
CompressionData receivedData;

// Button pin assignments
#define BUTTON_PIN_1 35        // Start/Stop button
#define BUTTON_PIN_2 14        // Pause button
#define BUTTON_PIN_3 17        // Volume up
#define BUTTON_PIN_4 32        // Volume down
#define BUTTON_PIN_5 27        // Measurement control
#define BUTTON_PIN_6 18        // Sound selection 1
#define BUTTON_PIN_7 33        // Sound selection 2
#define BUTTON_PIN_8 4         // Sound selection 3
#define BUTTON_PIN_9 19        // Sound selection 4
#define BUTTON_PIN_10 39       // Sound selection 5
#define BUTTON_PIN_11 16       // Sound selection 6
#define BUTTON_PIN_12 23       // Sound selection 7

// Button press counters
unsigned long msg_count_1 = 0;
unsigned long msg_count_2 = 0;
unsigned long msg_count_3 = 0;
unsigned long msg_count_4 = 0;
unsigned long msg_count_5 = 0;
unsigned long msg_count_6 = 0;
unsigned long msg_count_7 = 0;
unsigned long msg_count_8 = 0;
unsigned long msg_count_9 = 0;
unsigned long msg_count_10 = 0;
unsigned long msg_count_11 = 0;
unsigned long msg_count_12 = 0;

// Previous button states for debouncing
static bool lastButtonState_1 = HIGH;
static bool lastButtonState_2 = HIGH;
static bool lastButtonState_3 = HIGH;
static bool lastButtonState_4 = HIGH;
static bool lastButtonState_5 = HIGH;
static bool lastButtonState_6 = HIGH;
static bool lastButtonState_7 = HIGH;
static bool lastButtonState_8 = HIGH;
static bool lastButtonState_9 = HIGH;
static bool lastButtonState_10 = HIGH;
static bool lastButtonState_11 = HIGH;
static bool lastButtonState_12 = HIGH;

// Compression monitoring variables
unsigned long compressionCount = 0;     // Total compressions counted
float lastDistance = -1;                // Previous distance measurement
unsigned long lastCompressionTime = 0;  // Timestamp of last compression
unsigned long compressionInterval = 0;   // Time between compressions
unsigned long lastRateCheckTime = 0;    // Last rate calculation time
unsigned long lastResetTime = 0;        // Last counter reset time
bool countDisplayed = false;            // Display update flag

// ESP-NOW data reception callback
void OnDataRecv(const esp_now_recv_info_t *recvInfo, const uint8_t *incomingData, int len) {
  if (len == sizeof(CompressionData)) {
    // Copy the received data into the CompressionData structure
    memcpy(&receivedData, incomingData, sizeof(CompressionData));

    // Display the received data on the OLED screen
     Serial.println("Receiving data...");
    Serial.print("Distance: ");
    Serial.println(receivedData.distance);

    // Check if the distance has changed significantly
 if (receivedData.distance >= 4 && receivedData.distance <= 7) {
        if (lastDistance != -1 && abs(receivedData.distance - lastDistance) > 0.5) { // التغير بمقدار 0.5 سم
        compressionCount++;
        compressionInterval = millis() - lastCompressionTime;
        lastCompressionTime = millis();
      receivedData.compressionRate = calculateCompressionRate(compressionInterval);
      receivedData.compressionCount = compressionCount;
        Serial.print("New Compression Count: ");
        Serial.println(compressionCount);
        Serial.print("New Compression Rate: ");
        Serial.println(receivedData.compressionRate, 4);
    }
 }
    display.clearDisplay();
    display.setCursor(0, 0);
    display.printf("Distance: %.2f", receivedData.distance);
    
    Serial.printf("Count: %d", receivedData.compressionCount);
    display.setCursor(0, 40);
    display.printf("Rate: %.2f", receivedData.compressionRate);
    lastDistance = receivedData.distance;
  } else {
    Serial.println("Received data size is incorrect!");
  }
}

// Function to calculate compression rate
float calculateCompressionRate(unsigned long interval) {
  if (interval > 0) {
    return 1000.0 / interval;  // Convert ms interval to Hz
  } else {
    return 0.0;
  }
}

void setup() {
 // Initialize serial communication
  Serial.begin(115200);

  // Initialize OLED display
  if (!display.begin(SCREEN_ADDRESS, SCREEN_ADDRESS)) {
    Serial.println("OLED initialization failed");
    while (true);  // Stop if display fails
  }
  // Configure display settings
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println("Initializing...");
  display.display();
  delay(1000);
  display.clearDisplay();
  display.display();

  // Configure button pins as inputs with pull-up resistors
  pinMode(BUTTON_PIN_1, INPUT_PULLUP);
  pinMode(BUTTON_PIN_2, INPUT_PULLUP);
  pinMode(BUTTON_PIN_3, INPUT_PULLUP);
  pinMode(BUTTON_PIN_4, INPUT_PULLUP);
  pinMode(BUTTON_PIN_5, INPUT_PULLUP);
  pinMode(BUTTON_PIN_6, INPUT_PULLUP);
  pinMode(BUTTON_PIN_7, INPUT_PULLUP);
  pinMode(BUTTON_PIN_8, INPUT_PULLUP);
  pinMode(BUTTON_PIN_9, INPUT_PULLUP);
  pinMode(BUTTON_PIN_10, INPUT_PULLUP);
  pinMode(BUTTON_PIN_11, INPUT_PULLUP);
  pinMode(BUTTON_PIN_12, INPUT_PULLUP);

  // Configure WiFi for ESP-NOW
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(6);

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW initialization failed");
    return;
  }

  // Configure ESP-NOW peer device
  esp_now_peer_info_t peerInfo;
  uint8_t masterAddress[] = {0xD4, 0x8C, 0x49, 0xE4, 0xBD, 0x10};  // Target device MAC
  memcpy(peerInfo.peer_addr, masterAddress, sizeof(masterAddress));
  peerInfo.channel = WiFi.channel();
  peerInfo.encrypt = false;

  // Add peer device
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    ESP.restart();
    return;
  }

  // Register callback for data reception
  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("Setup complete. Ready to receive data.");
}


void loop() {
  // Check for one minute interval
  if (millis() - lastRateCheckTime >= 60000) {
    if (!countDisplayed) {
      compressionCount = 0;  // Reset compression count every minute
      lastRateCheckTime = millis();
      delay(5000);  // Display result for 5 seconds
      countDisplayed = true;
    }
  }

  // Reset display flag after one minute
  if (millis() - lastRateCheckTime < 60000) {
    countDisplayed = false;
  }

  // Button handling
  // Button 1
  bool currentButtonState_1 = digitalRead(BUTTON_PIN_1);
  if (currentButtonState_1 == LOW && lastButtonState_1 == HIGH) {
    msg_count_1++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println(" Turned on");
    display.display();
    Serial.println(" Turned on");
    delay(2000);
    display.clearDisplay();
    display.drawBitmap(0, 0, epd_bitmap_WhatsApp_Image_2024_12_27_at_2000001, 128, 64, 1); // Draw bitmap
    display.setCursor(0, 50);
        display.display();

    char data[64];
    snprintf(data, sizeof(data), "Button 1 Pressed #%lu", msg_count_1);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast message
  }
  lastButtonState_1 = currentButtonState_1;

  // Button 2
  bool currentButtonState_2 = digitalRead(BUTTON_PIN_2);
  if (currentButtonState_2 == LOW && lastButtonState_2 == HIGH) {
    msg_count_2++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Button 2 Pressed");
    display.display();
    Serial.println("Button 2 Pressed");

    char data[64];
    snprintf(data, sizeof(data), "Button 2 Pressed #%lu", msg_count_2);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast message
  }
  lastButtonState_2 = currentButtonState_2;

  // Button 3
  bool currentButtonState_3 = digitalRead(BUTTON_PIN_3);
  if (currentButtonState_3 == LOW && lastButtonState_3 == HIGH) {
    msg_count_3++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Button 3 Pressed");
    display.display();
    Serial.println("Button 3 Pressed");

    char data[64];
    snprintf(data, sizeof(data), "Button 3 Pressed #%lu", msg_count_3);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast message
  }
  lastButtonState_3 = currentButtonState_3;

  // Button 4
  bool currentButtonState_4 = digitalRead(BUTTON_PIN_4);
  if (currentButtonState_4 == LOW && lastButtonState_4 == HIGH) {
    msg_count_4++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Button 4 Pressed");
    display.display();
    Serial.println("Button 4 Pressed");

    char data[64];
    snprintf(data, sizeof(data), "Button 4 Pressed #%lu", msg_count_4);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast message
  }
  lastButtonState_4 = currentButtonState_4;

  // Button 5
  bool currentButtonState_5 = digitalRead(BUTTON_PIN_5);
  if (currentButtonState_5 == LOW && lastButtonState_5 == HIGH) {
    msg_count_5++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println(" CPR MODE ");
    display.display();
    Serial.println("Button 5 Pressed");

    char data[64];
    snprintf(data, sizeof(data), "Button 5 Pressed #%lu", msg_count_5);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast message
  }
  lastButtonState_5 = currentButtonState_5;
  // Button 6
  bool currentButtonState_6 = digitalRead(BUTTON_PIN_6);
  if (currentButtonState_6 == LOW && lastButtonState_6 == HIGH) {
    msg_count_6++;
       display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Aortic stenosis");
    display.display();
    Serial.println("Aortic stenosis");
    delay(2000);
    display.clearDisplay();
    display.drawBitmap(0, 0, epd_bitmap_WhatsApp_Image_2024_12_27_at_20006, 128, 64, 1); // Draw bitmap
    display.setCursor(0, 50);
        display.display();

    char data[64];
    snprintf(data, sizeof(data), " Aortic stenosis #%lu", msg_count_6);
    Serial.printf("Broadcasting message: %s\n", data);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast the message
  }
  lastButtonState_6 = currentButtonState_6;

  // Button 7
  bool currentButtonState_7 = digitalRead(BUTTON_PIN_7);
  if (currentButtonState_7 == LOW && lastButtonState_7 == HIGH) {
    msg_count_7++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Mitral regurgitation");
    display.display();
    Serial.println("Mitral regurgitation");
    delay(2000);
    display.clearDisplay();
  

    display.drawBitmap(5, 5, epd_bitmap_WhatsApp_Image_2024_12_27_at_200007, 128, 64, 1); // Draw bitmap
    display.setCursor(50, 100);
        display.display();

    char data[64];
    snprintf(data, sizeof(data), " Mitral regurgitation #%lu", msg_count_7);
    Serial.printf("Broadcasting message: %s\n", data);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast the message
  }
  lastButtonState_7 = currentButtonState_7;

  // Button 8
  bool currentButtonState_8 = digitalRead(BUTTON_PIN_8);
  if (currentButtonState_8 == LOW && lastButtonState_8 == HIGH) {
    msg_count_8++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Aortic regurgitation");
    display.display();
    Serial.println("Aortic regurgitation");
    delay(2000);
    display.clearDisplay();
    display.drawBitmap(5, 15, epd_bitmap_WhatsApp_Image_2024_12_27_at_200008, 128, 64, 1); // Draw bitmap
    display.setCursor(0, 50);
        display.display();

    char data[64];
    snprintf(data, sizeof(data), " Aortic regurgitation #%lu", msg_count_8);
    Serial.printf("Broadcasting message: %s\n", data);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast the message
  }
  lastButtonState_8 = currentButtonState_8;

  // Button 9
  bool currentButtonState_9 = digitalRead(BUTTON_PIN_9);
  if (currentButtonState_9 == LOW && lastButtonState_9 == HIGH) {
    msg_count_9++;
    display.clearDisplay();
    display.println("Mitral stenosis");
    display.display();
    Serial.println("Mitral stenosis");
    delay(2000);
    display.clearDisplay();
    display.drawBitmap(5, 15, epd_bitmap_WhatsApp_Image_2024_12_27_at_2000009, 128, 64, 1); // Draw bitmap
    display.setCursor(0, 50);
    display.display();


    char data[64];
    snprintf(data, sizeof(data), " Button 9 pressed #%lu", msg_count_9);
    Serial.printf("Broadcasting message: %s\n", data);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast the message
  }
  lastButtonState_9 = currentButtonState_9;

  // Button 10
  bool currentButtonState_10 = digitalRead(BUTTON_PIN_10);
  if (currentButtonState_10 == LOW && lastButtonState_10 == HIGH) {
    msg_count_10++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Wheezes");
    display.display();
    Serial.println("Wheezes");

    char data[64];
    snprintf(data, sizeof(data), " Wheezes #%lu", msg_count_10);
    Serial.printf("Broadcasting message: %s\n", data);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast the message
  }
  lastButtonState_10 = currentButtonState_10;

  // Button 11
  bool currentButtonState_11 = digitalRead(BUTTON_PIN_11);
  if (currentButtonState_11 == LOW && lastButtonState_11 == HIGH) {
    msg_count_11++;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Crackles");
    display.display();
    Serial.println("Crackles");

    char data[64];
    snprintf(data, sizeof(data), " Crackles #%lu", msg_count_11);
    Serial.printf("Broadcasting message: %s\n", data);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast the message
  }
  lastButtonState_11 = currentButtonState_11;

  // Button 12
  bool currentButtonState_12 = digitalRead(BUTTON_PIN_12);
  if (currentButtonState_12 == LOW && lastButtonState_12 == HIGH) {
    msg_count_12++;
     display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Stridor");
    display.display();
    Serial.println("Stridor");

    char data[64];
    snprintf(data, sizeof(data), " Stridor #%lu", msg_count_12);
    Serial.printf("Broadcasting message: %s\n", data);
    esp_now_send(NULL, (uint8_t *)data, sizeof(data));  // Broadcast the message
  }
  lastButtonState_12 = currentButtonState_12;

  delay(50);  // Debounce delay
}
