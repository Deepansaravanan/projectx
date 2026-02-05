#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN  D4   // SDA
#define RST_PIN D3   // RST

MFRC522 rfid(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;

byte blockAddr = 4;       // Sector 1, Block 0 (safe)
byte dataBlock[16];

String url = "example.com";   // ⚠ Max 16 chars

bool cardWritten = false;
unsigned long lastMsg = 0;

void setup() {
  delay(2000);                  // Allow ESP8266 boot messages
  Serial.begin(9600);
  Serial.println("\nESP8266 Ready");
  Serial.println("Tap RFID card to write URL");

  SPI.begin();
  rfid.PCD_Init();

  // Default MIFARE key = FF FF FF FF FF FF
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;
  }
}

void loop() {

  // Repeat status message every 2 seconds
  if (millis() - lastMsg > 2000) {
    Serial.println("Waiting for RFID card...");
    lastMsg = millis();
  }

  // Look for new card
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  if (cardWritten) return;

  Serial.println("Card detected");

  // Prepare data block
  memset(dataBlock, 0x00, 16);
  url.getBytes(dataBlock, 16);

  // Authenticate
  MFRC522::StatusCode status;
  status = rfid.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A,
    blockAddr,
    &key,
    &(rfid.uid)
  );

  if (status != MFRC522::STATUS_OK) {
    Serial.print("Auth failed: ");
    Serial.println(rfid.GetStatusCodeName(status));
    cleanup();
    return;
  }

  // Write block
  status = rfid.MIFARE_Write(blockAddr, dataBlock, 16);

  if (status == MFRC522::STATUS_OK) {
    Serial.println("✅ URL written successfully!");
    cardWritten = true;
  } else {
    Serial.print("❌ Write failed: ");
    Serial.println(rfid.GetStatusCodeName(status));
  }

  cleanup();
}

void cleanup() {
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
