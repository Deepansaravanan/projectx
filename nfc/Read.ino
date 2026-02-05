#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN  D4   // SDA
#define RST_PIN D3   // RST

MFRC522 rfid(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;

byte blockAddr = 4;       // Sector 1, Block 0
byte buffer[18];          // 16 bytes data + 2 bytes CRC
byte bufferSize = sizeof(buffer);

bool cardRead = false;
unsigned long lastMsg = 0;

void setup() {
  delay(2000);              // Allow ESP8266 boot
  Serial.begin(9600);
  Serial.println("\nESP8266 Ready");
  Serial.println("Tap RFID card to read URL");

  SPI.begin();
  rfid.PCD_Init();

  // Default key FF FF FF FF FF FF
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;
  }
}

void loop() {

  // Periodic status message
  if (millis() - lastMsg > 2000) {
    Serial.println("Waiting for RFID card...");
    lastMsg = millis();
  }

  // Look for new card
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  if (cardRead) return;

  Serial.println("Card detected");

  // Authenticate
  MFRC522::StatusCode status;
  status = rfid.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A,
    blockAddr,
    &key,
    &(rfid.uid)
  );

  if (status != MFRC522::STATUS_OK) {
    Serial.print("❌ Auth failed: ");
    Serial.println(rfid.GetStatusCodeName(status));
    cleanup();
    return;
  }

  // Read block
  status = rfid.MIFARE_Read(blockAddr, buffer, &bufferSize);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("❌ Read failed: ");
    Serial.println(rfid.GetStatusCodeName(status));
    cleanup();
    return;
  }

  // Convert to string
  Serial.print("📄 URL read: ");
  for (byte i = 0; i < 16; i++) {
    if (buffer[i] == 0x00) break;
    Serial.print((char)buffer[i]);
  }
  Serial.println();

  cardRead = true;
  cleanup();
}

void cleanup() {
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
