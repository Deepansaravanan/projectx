#include <SPI.h>
#include <MFRC522.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <time.h>

#define SS_PIN D4
#define RST_PIN D3

MFRC522 rfid(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;

const char* ssid = "Dark";
const char* password = "plmqaz@123";
const char* serverUrl = "https://esp-a6df.onrender.com/activity";  // your API

void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();

  // Default key
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  // Time sync (for date & time)
  configTime(19800, 0, "pool.ntp.org"); // IST
}

void loop() {

  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  // UID
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();

  // Read URL from block 4
  byte block = 4;
  byte buffer[18];
  byte size = sizeof(buffer);

  MFRC522::StatusCode status;
  status = rfid.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A,
    block,
    &key,
    &(rfid.uid)
  );

  if (status != MFRC522::STATUS_OK) {
    Serial.println("Auth failed");
    return;
  }

  status = rfid.MIFARE_Read(block, buffer, &size);
  if (status != MFRC522::STATUS_OK) {
    Serial.println("Read failed");
    return;
  }

  // Convert block data to string (URL)
  String url = "";
  for (byte i = 0; i < 16; i++) {
    if (buffer[i] > 32 && buffer[i] < 127)
      url += char(buffer[i]);
  }

  Serial.println("UID  : " + uid);
  Serial.println("URL  : " + url);

  // Date & Time
  time_t now = time(nullptr);
  struct tm* t = localtime(&now);

  char dateStr[11];
  char timeStr[9];
  strftime(dateStr, sizeof(dateStr), "%Y-%m-%d", t);
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", t);

  // Send to server
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.begin(client, serverUrl);
    http.addHeader("Content-Type", "application/json");

    String payload =
      "{"
      "\"uid\":\"" + uid + "\","
      "\"url\":\"" + url + "\","
      "\"date\":\"" + String(dateStr) + "\","
      "\"time\":\"" + String(timeStr) + "\","
      "\"note\":\"NFC URL scanned\""
      "}";

    Serial.println(payload);
    int code = http.POST(payload);
    Serial.println("HTTP Code: " + String(code));
    Serial.println(http.getString());
    http.end();
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(3000);
}
