#define RS485_RX_PIN 15
#define RS485_TX_PIN 16
#define RS485_ENABLE_PIN 6
#define RS485_PORT Serial1

static const uint32_t XY_BAUD = 9600;
static const uint8_t OLD_ID = 1;
static const uint8_t NEW_ID = 2;

static uint16_t modbusCrc16(const uint8_t *data, size_t len)
{
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      if (crc & 1) crc = (crc >> 1) ^ 0xA001;
      else crc >>= 1;
    }
  }
  return crc;
}

static void rs485Receive()
{
  digitalWrite(RS485_ENABLE_PIN, LOW);
}

static void rs485Transmit()
{
  digitalWrite(RS485_ENABLE_PIN, HIGH);
}

static void sendModbus(uint8_t *data, size_t lenWithoutCrc)
{
  uint16_t crc = modbusCrc16(data, lenWithoutCrc);
  data[lenWithoutCrc] = crc & 0xFF;
  data[lenWithoutCrc + 1] = crc >> 8;

  while (RS485_PORT.available()) RS485_PORT.read();
  rs485Transmit();
  delayMicroseconds(120);
  RS485_PORT.write(data, lenWithoutCrc + 2);
  RS485_PORT.flush();
  delayMicroseconds(500);
  rs485Receive();
}

static int readBytes(uint8_t *buf, size_t maxLen, uint32_t timeoutMs)
{
  size_t pos = 0;
  uint32_t start = millis();
  while (millis() - start < timeoutMs) {
    while (RS485_PORT.available()) {
      if (pos < maxLen) buf[pos++] = RS485_PORT.read();
      else RS485_PORT.read();
    }
    delay(1);
  }
  return (int)pos;
}

static bool readXY(uint8_t id, float &tempC, float &humPct)
{
  uint8_t req[8] = {id, 0x04, 0x00, 0x01, 0x00, 0x02, 0, 0};
  sendModbus(req, 6);

  uint8_t resp[9] = {0};
  int n = readBytes(resp, sizeof(resp), 300);
  if (n != 9) return false;
  if (resp[0] != id || resp[1] != 0x04 || resp[2] != 0x04) return false;

  uint16_t got = resp[7] | (resp[8] << 8);
  uint16_t calc = modbusCrc16(resp, 7);
  if (got != calc) return false;

  int16_t rawTemp = (int16_t)((resp[3] << 8) | resp[4]);
  uint16_t rawHum = (uint16_t)((resp[5] << 8) | resp[6]);
  tempC = rawTemp / 10.0f;
  humPct = rawHum / 10.0f;
  return true;
}

static bool setAddress(uint8_t oldId, uint8_t newId)
{
  // XY-MD01: slave address register 0x0101, function 0x06.
  uint8_t req[8] = {oldId, 0x06, 0x01, 0x01, 0x00, newId, 0, 0};
  sendModbus(req, 6);

  uint8_t resp[8] = {0};
  int n = readBytes(resp, sizeof(resp), 500);
  Serial.print("Set ID response bytes: ");
  Serial.println(n);

  if (n > 0) {
    Serial.print("Response: ");
    for (int i = 0; i < n; i++) {
      if (resp[i] < 16) Serial.print('0');
      Serial.print(resp[i], HEX);
      Serial.print(' ');
    }
    Serial.println();
  }

  if (n != 8) return false;
  uint16_t got = resp[6] | (resp[7] << 8);
  uint16_t calc = modbusCrc16(resp, 6);
  if (got != calc) return false;
  return resp[0] == oldId && resp[1] == 0x06 && resp[2] == 0x01 && resp[3] == 0x01 && resp[5] == newId;
}

void setup()
{
  Serial.begin(115200);
  delay(500);
  pinMode(RS485_ENABLE_PIN, OUTPUT);
  rs485Receive();
  RS485_PORT.begin(XY_BAUD, SERIAL_8N1, RS485_RX_PIN, RS485_TX_PIN);

  Serial.println();
  Serial.println("XY-MD01 SET ID TO 2");
  Serial.println("IMPORTANT: only one XY-MD01 should be connected to RS485 now.");

  float t = 0, h = 0;
  if (readXY(NEW_ID, t, h)) {
    Serial.print("Already ID 2. temp=");
    Serial.print(t, 1);
    Serial.print(" C hum=");
    Serial.print(h, 1);
    Serial.println(" %RH");
    return;
  }

  if (!readXY(OLD_ID, t, h)) {
    Serial.println("Cannot read sensor at ID 1. Stop.");
    return;
  }

  Serial.print("Found ID 1. temp=");
  Serial.print(t, 1);
  Serial.print(" C hum=");
  Serial.print(h, 1);
  Serial.println(" %RH");
  Serial.println("Writing new ID = 2...");

  if (!setAddress(OLD_ID, NEW_ID)) {
    Serial.println("Write ID command did not confirm. Check response above.");
  }

  delay(1000);
  if (readXY(NEW_ID, t, h)) {
    Serial.print("SUCCESS. New ID 2 works. temp=");
    Serial.print(t, 1);
    Serial.print(" C hum=");
    Serial.print(h, 1);
    Serial.println(" %RH");
  } else {
    Serial.println("ID 2 not responding yet. Power-cycle the XY-MD01 and run this sketch again.");
  }
}

void loop()
{
  float t = 0, h = 0;
  if (readXY(NEW_ID, t, h)) {
    Serial.print("ID 2 OK  temp=");
    Serial.print(t, 1);
    Serial.print(" C  hum=");
    Serial.print(h, 1);
    Serial.println(" %RH");
  } else {
    Serial.println("ID 2 no response");
  }
  delay(2000);
}
