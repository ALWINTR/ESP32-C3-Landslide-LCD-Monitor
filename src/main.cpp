#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ================= HARDWARE PINOUT ====================
const int PIN_SDA          = 8; // LCD SDA (GPIO 8, fallback 4)
const int PIN_SCL          = 9; // LCD SCL (GPIO 9, fallback 5)
const int PIN_MOISTURE_ADC = 0; // GPIO 0: Soil Moisture Analog Sensor
const int PIN_BUZZER       = 3; // GPIO 3: Buzzer Alarm Output

// ================= DETECTION LOGIC ====================
// Threshold = 3700:
// When Dry (> 3700): NOT DETECTED (Silent)
// When Wet (<= 3700): ** DETECTED! ** (Buzzer Alarm)
const int THRESHOLD_ADC = 3700;
const int HYSTERESIS    = 30; // Clears alert when reading rises above 3730 (prevents noise jitter)

// Buzzer type: false for active buzzer (DC HIGH/LOW), true for passive buzzer (tone)
const bool IS_PASSIVE_BUZZER = false;

// ================= GLOBAL STATE ====================
LiquidCrystal_I2C *lcd = nullptr;
uint8_t lcdAddr = 0;
int activeSda = PIN_SDA;
int activeScl = PIN_SCL;

bool landslideDetected = false;
unsigned long lastSensorRead = 0;
unsigned long lastSerialPrint = 0;
unsigned long lastBuzzerToggle = 0;
bool buzzerState = false;

// ================= HELPER FUNCTIONS ===================
uint8_t scanI2C(int sda, int scl) {
  Wire.end();
  Wire.begin(sda, scl);
  delay(50);
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) return addr;
  }
  return 0;
}

int readSoilSensor() {
  long sum = 0;
  const int SAMPLES = 16;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogRead(PIN_MOISTURE_ADC);
    delay(2);
  }
  return (int)(sum / SAMPLES);
}

// LCD display strictly shows ONLY landslide status
void updateLcdDisplay() {
  if (lcd == nullptr) return;

  lcd->setCursor(0, 0);
  lcd->print("LANDSLIDE STATUS");

  lcd->setCursor(0, 1);
  if (landslideDetected) {
    lcd->print("**  DETECTED! **");
  } else {
    lcd->print("  NOT DETECTED  ");
  }
}

void triggerBeep(bool on) {
  if (IS_PASSIVE_BUZZER) {
    if (on) tone(PIN_BUZZER, 2400);
    else noTone(PIN_BUZZER);
  } else {
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
  }
}

// ================= SETUP ==============================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n==============================================");
  Serial.println("  ESP32-C3 Landslide Detector (Threshold 3700)");
  Serial.println("==============================================");

  // Configure hardware pins
  pinMode(PIN_BUZZER, OUTPUT);
  triggerBeep(false);
  analogReadResolution(12); // 12-bit ADC (0 - 4095)

  // Hardware chirp on boot
  triggerBeep(true);
  delay(80);
  triggerBeep(false);

  // Scan and initialize LCD
  lcdAddr = scanI2C(activeSda, activeScl);
  if (lcdAddr == 0) {
    activeSda = 4;
    activeScl = 5;
    lcdAddr = scanI2C(activeSda, activeScl);
  }

  if (lcdAddr != 0) {
    Serial.printf("LCD initialized at 0x%02X on SDA=%d, SCL=%d\n", lcdAddr, activeSda, activeScl);
    lcd = new LiquidCrystal_I2C(lcdAddr, 16, 2);
    lcd->init();
    lcd->backlight();
  } else {
    Serial.println("Warning: LCD not detected.");
  }

  // Display initial status
  updateLcdDisplay();
}

// ================= MAIN LOOP ==========================
void loop() {
  unsigned long now = millis();

  // Read soil sensor every 200ms
  if (now - lastSensorRead >= 200) {
    lastSensorRead = now;

    int rawAdc = readSoilSensor();
    bool prevDetected = landslideDetected;

    // Detection logic:
    // When rawAdc <= 3700: WET -> LANDSLIDE DETECTED
    // When rawAdc > 3730: DRY -> NOT DETECTED
    if (rawAdc <= THRESHOLD_ADC) {
      landslideDetected = true;
    } else if (rawAdc > (THRESHOLD_ADC + HYSTERESIS)) {
      landslideDetected = false;
    }

    // Update physical LCD strictly when status changes
    if (prevDetected != landslideDetected) {
      updateLcdDisplay();
      Serial.printf("\n>>> STATUS CHANGE: %s (Raw ADC: %d, Threshold: %d)\n",
                    landslideDetected ? "** DETECTED! **" : "NOT DETECTED",
                    rawAdc, THRESHOLD_ADC);
    }

    // Telemetry log every 1000ms
    if (now - lastSerialPrint >= 1000) {
      lastSerialPrint = now;
      Serial.printf("[Telemetry] Raw ADC: %4d | Threshold: %d | Status: %s\n",
                    rawAdc, THRESHOLD_ADC,
                    landslideDetected ? "** DETECTED! **" : "NOT DETECTED");
    }
  }

  // Emergency Siren Tone Pattern when landslide is detected
  if (landslideDetected) {
    if (now - lastBuzzerToggle >= 120) {
      lastBuzzerToggle = now;
      buzzerState = !buzzerState;
      triggerBeep(buzzerState);
    }
  } else {
    triggerBeep(false);
  }
}
