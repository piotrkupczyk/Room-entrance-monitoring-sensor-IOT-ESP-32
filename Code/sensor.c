#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <VL53L1X.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define BUZZER_PIN 19
#define BUTTON_PIN 18
#define GREEN_LED_PIN 5
#define YELLOW_LED_PIN 4
#define RED_LED_PIN 2

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
VL53L1X sensor;

bool lastButtonState = false;
bool buttonReading = false;
bool stableButtonState = false;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

int currentState = 0; // 0 = Zapraszam, 1 = Nie przeszkadzać, 2 = Obiekt daleko
unsigned long lastBlinkTime = 0;
bool ledState = false;
unsigned long lastBeepTime = 0;
bool buzzerState = false;
unsigned long state2EntryTime = 0;

void sensorInit() {
  sensor.init();
  sensor.setTimeout(500);
  sensor.setDistanceMode(VL53L1X::Long);
  sensor.setMeasurementTimingBudget(50000);
  sensor.startContinuous(100);
}

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_PIN, INPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(YELLOW_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(21, 22); // SDA, SCL

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Zapraszam");
  display.display();

  sensorInit();
}

void loop() {
  // Obsługa przycisku
  buttonReading = digitalRead(BUTTON_PIN);
  if (buttonReading != lastButtonState) {
    lastDebounceTime = millis();
  }
  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (buttonReading != stableButtonState) {
      stableButtonState = buttonReading;
      if (stableButtonState == HIGH) {
        if (currentState == 0) {
          currentState = 1;
          display.clearDisplay();
          display.setCursor(0, 0);
          display.println("Nie");
          display.println("wchodzic!");
          display.display();
        } else if (currentState == 1 || currentState == 2) {
          currentState = 0;
          display.clearDisplay();
          display.setCursor(0, 0);
          display.println("Zapraszam");
          display.display();
        }

        digitalWrite(GREEN_LED_PIN, LOW);
        digitalWrite(YELLOW_LED_PIN, LOW);
        digitalWrite(RED_LED_PIN, LOW);
        digitalWrite(BUZZER_PIN, LOW);
      }
    }
  }
  lastButtonState = buttonReading;

  // Odczyt czujnika – tylko dla stanów 1 i 2
  if ((currentState == 1 || currentState == 2) && sensor.dataReady()) {
    sensor.read();
    uint16_t distance = sensor.ranging_data.range_mm;
    uint8_t status = sensor.ranging_data.range_status;

    // Przejście ze stanu 1 do 2 – obiekt daleko
    if (currentState == 1 && status == 0 && distance > 80) {
      currentState = 2;
      state2EntryTime = millis();
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("PROSZE");
      display.println("WYJSC");
      display.display();
    }

    // Powrót ze stanu 2 do 1 – obiekt zbliżył się
    if (currentState == 2 && millis() - state2EntryTime > 1000) {
      if (status == 0 && distance <= 80) {
        currentState = 1;
        display.clearDisplay();
        display.setCursor(0, 0);
        display.println("Nie");
        display.println("wchodzic!");
        display.display();
      }
    }
  }

  // Miganie LED i buzzer wg stanu
  unsigned long now = millis();

  switch (currentState) {
    case 0: // Zapraszam – zielona LED miga
      if (now - lastBlinkTime >= 300) {
        ledState = !ledState;
        digitalWrite(GREEN_LED_PIN, ledState);
        lastBlinkTime = now;
      }
      digitalWrite(YELLOW_LED_PIN, LOW);
      digitalWrite(RED_LED_PIN, LOW);
      digitalWrite(BUZZER_PIN, LOW);
      break;

    case 1: // Nie przeszkadzać – żółta LED miga
      if (now - lastBlinkTime >= 300) {
        ledState = !ledState;
        digitalWrite(YELLOW_LED_PIN, ledState);
        lastBlinkTime = now;
      }
      digitalWrite(GREEN_LED_PIN, LOW);
      digitalWrite(RED_LED_PIN, LOW);
      digitalWrite(BUZZER_PIN, LOW);
      break;

    case 2: // Obiekt daleko – miga czerwona LED i buzzer
      if (now - lastBlinkTime >= 300) {
        ledState = !ledState;
        digitalWrite(RED_LED_PIN, ledState);
        lastBlinkTime = now;
      }
      if (now - lastBeepTime >= 500) {
        buzzerState = !buzzerState;
        digitalWrite(BUZZER_PIN, buzzerState);
        lastBeepTime = now;
      }
      digitalWrite(GREEN_LED_PIN, LOW);
      digitalWrite(YELLOW_LED_PIN, LOW);
      break;
  }
}
