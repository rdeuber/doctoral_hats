#include <Arduino.h>
#include <SPI.h>
#include <Servo.h>
#include <U8g2lib.h>

// --- Hardware Pinout ---
// OLED (SPI)
#define OLED_CLK 13
#define OLED_MOSI 11
#define OLED_CS 10
#define OLED_DC 8
#define OLED_RST 7

// Rotary Encoder
#define ENC_CLK 2
#define ENC_DT 3
#define ENC_SW 4

// Potentiometers (Stage 5)
#define POT1_PIN A0
#define POT2_PIN A1
#define POT3_PIN A2
#define POT4_PIN A3

// Servo
#define SERVO_PIN 9

// --- Objects ---
// Using U8g2 for flexible graphics/text. Adjust constructor if specific display
// differs. Assuming SSD1322 NHD 256x64 based on description, similar to KOS but
// using U8g2.
U8G2_SSD1322_NHD_256X64_F_4W_HW_SPI u8g2(U8G2_R0, OLED_CS, OLED_DC, OLED_RST);

Servo myservo;

// --- State Machine ---
enum GameState {
  STATE_COFFEE,
  STATE_PHILOSOPHER,
  STATE_WORK,
  STATE_LTE,
  STATE_HOME,
  STATE_DONE
};

GameState currentState = STATE_COFFEE;

// --- Global Variables ---
int encoderValue = 0;
int lastEncoded = 0;
bool buttonPressed = false;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;

// --- Function Prototypes ---
void updateEncoder();
void handleCoffee();
void handlePhilosopher();
void handleWork();
void handleLTE();
void handleHome();
void drawCentered(const char *str, int y);

void setup() {
  Serial.begin(9600);

  // Init OLED
  u8g2.begin();
  u8g2.setFont(u8g2_font_ncenB14_tr); // Choose a readable font

  // Init Encoder
  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT, INPUT_PULLUP);
  pinMode(ENC_SW, INPUT_PULLUP);

  // Init Pots
  pinMode(POT1_PIN, INPUT);
  pinMode(POT2_PIN, INPUT);
  pinMode(POT3_PIN, INPUT);
  pinMode(POT4_PIN, INPUT);

  // Init Servo
  myservo.attach(SERVO_PIN);
  myservo.write(0); // Initial closed position

  // Interrupts for Encoder (optional, polling in loop is often enough for
  // simple menus, but interrupts are smoother)
  // attachInterrupt(digitalPinToInterrupt(ENC_CLK), updateEncoder, CHANGE);
  // attachInterrupt(digitalPinToInterrupt(ENC_DT), updateEncoder, CHANGE);
}

void loop() {
  // Read Encoder Button
  int reading = digitalRead(ENC_SW);
  if (reading == LOW) {
    if ((millis() - lastDebounceTime) > debounceDelay) {
      buttonPressed = true;
      lastDebounceTime = millis();
    }
  } else {
    buttonPressed = false;
  }

  // Update Encoder Value (Polling for simplicity in this structure, can move to
  // interrupt)
  updateEncoder();

  u8g2.clearBuffer();

  switch (currentState) {
  case STATE_COFFEE:
    handleCoffee();
    break;
  case STATE_PHILOSOPHER:
    handlePhilosopher();
    break;
  case STATE_WORK:
    handleWork();
    break;
  case STATE_LTE:
    handleLTE();
    break;
  case STATE_HOME:
    handleHome();
    break;
  case STATE_DONE:
    drawCentered("Have a nice drive!", 32);
    break;
  }

  u8g2.sendBuffer();
}

void updateEncoder() {
  int MSB = digitalRead(ENC_CLK); // MSB = most significant bit
  int LSB = digitalRead(ENC_DT);  // LSB = least significant bit

  int encoded = (MSB << 1) | LSB; // converting the 2 pin value to single number
  int sum =
      (lastEncoded << 2) | encoded; // adding it to the previous encoded value

  if (sum == 0b1101 || sum == 0b0100 || sum == 0b0010 || sum == 0b1011)
    encoderValue++;
  if (sum == 0b1110 || sum == 0b0111 || sum == 0b0001 || sum == 0b1000)
    encoderValue--;

  lastEncoded = encoded; // store this value for next time
}

// --- Game Data ---
struct Coffee {
  const char *name;
  int price; // in cents
};

const int NUM_COFFEES = 5;
Coffee coffees[NUM_COFFEES] = {
    {"Kopi Luwak", 5000},
    {"Blue Mountain", 1200},
    {"Geisha", 800},
    {"Ethiopian Yirgacheffe", 400},
    {"Robusta (Cheap)", 50} // The correct choice
};

int currentCoffeeIndex = 0;
bool coffeeSelected = false;

void handleCoffee() {
  // Map encoder value to coffee index
  // Encoder can go negative or very high, so we use modulo logic or clamping
  // For better UX, let's clamp it.

  // Simple way to handle encoder steps:
  // We need to consume the encoder changes.
  // Let's assume encoderValue is global and updated by updateEncoder()

  static int lastCoffeeEncoderValue = 0;

  if (encoderValue > lastCoffeeEncoderValue) {
    currentCoffeeIndex++;
    if (currentCoffeeIndex >= NUM_COFFEES)
      currentCoffeeIndex = 0; // Wrap around
    lastCoffeeEncoderValue = encoderValue;
  } else if (encoderValue < lastCoffeeEncoderValue) {
    currentCoffeeIndex--;
    if (currentCoffeeIndex < 0)
      currentCoffeeIndex = NUM_COFFEES - 1; // Wrap around
    lastCoffeeEncoderValue = encoderValue;
  }

  u8g2.setFont(u8g2_font_ncenB14_tr);
  drawCentered("Select Coffee:", 16);

  u8g2.setFont(u8g2_font_courB18_tf);
  drawCentered(coffees[currentCoffeeIndex].name, 40);

  char priceStr[16];
  sprintf(priceStr, "$%d.%02d", coffees[currentCoffeeIndex].price / 100,
          coffees[currentCoffeeIndex].price % 100);
  u8g2.setFont(u8g2_font_ncenB14_tr);
  drawCentered(priceStr, 60);

  if (buttonPressed) {
    // Check if correct coffee (Cheapest)
    // Logic: "Markus has to select the cheapest coffee beans"
    // We can enforce it or just let him pick any.
    // "He has to select the cheapest" implies a constraint.
    // Let's just let him pick for now, or maybe prompt "Too expensive!" if
    // wrong? User said "He has to select...", let's enforce it.

    if (coffees[currentCoffeeIndex].price == 50) {
      u8g2.clearBuffer();
      drawCentered("Good Choice!", 32);
      u8g2.sendBuffer();
      delay(2000);
      currentState = STATE_PHILOSOPHER;
      buttonPressed = false; // Reset button
      encoderValue = 0;      // Reset encoder for next stage
    } else {
      u8g2.clearBuffer();
      drawCentered("Too Expensive!", 32);
      drawCentered("Try again.", 50);
      u8g2.sendBuffer();
      delay(1500);
      buttonPressed = false;
    }
  }
}

const int NUM_PHILOSOPHERS = 5;
const char *philosophers[NUM_PHILOSOPHERS] = {"Chalmers", "Dennett", "Nagel",
                                              "Searle", "Descartes"};

int currentPhilIndex = 0;

void handlePhilosopher() {
  static int lastPhilEncoderValue = 0;

  // Reset encoder value when entering state (handled by logic below or global
  // reset) Ideally we reset encoderValue to 0 when switching states. For now,
  // we just track delta.

  if (encoderValue > lastPhilEncoderValue) {
    currentPhilIndex++;
    if (currentPhilIndex >= NUM_PHILOSOPHERS)
      currentPhilIndex = 0;
    lastPhilEncoderValue = encoderValue;
  } else if (encoderValue < lastPhilEncoderValue) {
    currentPhilIndex--;
    if (currentPhilIndex < 0)
      currentPhilIndex = NUM_PHILOSOPHERS - 1;
    lastPhilEncoderValue = encoderValue;
  }

  u8g2.setFont(u8g2_font_ncenB14_tr);
  drawCentered("Fav Philosopher:", 16);

  u8g2.setFont(u8g2_font_courB18_tf);
  drawCentered(philosophers[currentPhilIndex], 40);

  if (buttonPressed) {
    // Any choice is fine? Or is there a "favorite"?
    // "he has to select one... and confirm"
    // Let's assume any choice is valid to proceed.

    u8g2.clearBuffer();
    drawCentered("Deep Choice!", 32);
    u8g2.sendBuffer();
    delay(2000);

    currentState = STATE_WORK;
    buttonPressed = false;
    encoderValue = 0; // Reset for next stage
    // Reset static variable for next stage logic if needed,
    // but here we use encoderValue=0 so next stage starts fresh.
    // Note: static vars in other functions hold their value,
    // so we should be careful.
    // Better pattern: use a global 'stageInitialized' flag or similar,
    // but for this simple linear flow, resetting encoderValue is key.
    // We also need to make sure the *next* stage's static tracker matches the
    // new 0. Actually, since we use `last... = encoderValue`, if we reset
    // encoderValue to 0, we should also reset the static tracker in the next
    // function? Or just let the next function sync up on first run. A cleaner
    // way is to not use static last values but just use encoderValue directly
    // if we reset it to 0 at start of each stage.
    // Let's stick to the delta pattern but maybe reset encoderValue is enough
    // if we handle the first loop.
  }
}

int workProgress = 0;
const int MAX_WORK = 100;

void handleWork() {
  static int lastWorkEncoderValue = 0;

  // Increase progress with encoder
  if (encoderValue > lastWorkEncoderValue) {
    workProgress += 5;
    if (workProgress > MAX_WORK)
      workProgress = MAX_WORK;
    lastWorkEncoderValue = encoderValue;
  } else if (encoderValue < lastWorkEncoderValue) {
    // Optional: Decrease progress if he turns back? "Troll" him?
    // Let's make it standard for now.
    workProgress -= 5;
    if (workProgress < 0)
      workProgress = 0;
    lastWorkEncoderValue = encoderValue;
  }

  u8g2.setFont(u8g2_font_ncenB14_tr);
  drawCentered("Fixing Bug...", 16);

  // Draw Progress Bar
  u8g2.drawFrame(28, 30, 200, 20); // x, y, w, h
  int barWidth = map(workProgress, 0, MAX_WORK, 0, 196);
  u8g2.drawBox(30, 32, barWidth, 16);

  if (workProgress >= MAX_WORK) {
    drawCentered("Bug Fixed!", 60);

    if (buttonPressed) {
      u8g2.clearBuffer();
      drawCentered("Good Job!", 32);
      u8g2.sendBuffer();
      delay(2000);

      currentState = STATE_LTE;
      buttonPressed = false;
      encoderValue = 0;
    }
  } else {
    // Hint to keep working
    // drawCentered("Keep turning...", 60);
  }
}

int lteSignal = 0;
int lteTarget = 50; // The sweet spot (0-100 range)
int currentLTEPos = 0;

void handleLTE() {
  static int lastLTEEncoderValue = 0;

  // Move position with encoder
  if (encoderValue > lastLTEEncoderValue) {
    currentLTEPos += 2;
    if (currentLTEPos > 100)
      currentLTEPos = 100;
    lastLTEEncoderValue = encoderValue;
  } else if (encoderValue < lastLTEEncoderValue) {
    currentLTEPos -= 2;
    if (currentLTEPos < 0)
      currentLTEPos = 0;
    lastLTEEncoderValue = encoderValue;
  }

  // Calculate signal strength based on distance to target
  int distance = abs(currentLTEPos - lteTarget);
  if (distance > 50)
    lteSignal = 0;
  else
    lteSignal = map(distance, 50, 0, 0, 100); // Closer is better

  u8g2.setFont(u8g2_font_ncenB14_tr);
  drawCentered("Find Signal:", 16);

  // Draw Signal Bars
  // 5 bars
  int numBars = map(lteSignal, 0, 100, 0, 5);
  for (int i = 0; i < 5; i++) {
    int h = (i + 1) * 8;
    if (i < numBars) {
      u8g2.drawBox(80 + (i * 20), 60 - h, 15, h);
    } else {
      u8g2.drawFrame(80 + (i * 20), 60 - h, 15, h);
    }
  }

  if (lteSignal > 90) {             // Good signal found
    drawCentered("Connected!", 20); // Overwrite title or add below?
    // Let's put it below bars if space, or replace title.
    // Replacing title might flicker.

    if (buttonPressed) {
      u8g2.clearBuffer();
      drawCentered("Online!", 32);
      u8g2.sendBuffer();
      delay(2000);

      currentState = STATE_HOME;
      buttonPressed = false;
      encoderValue = 0;
    }
  }
}

void handleHome() {
  // Read Pots
  int val1 = analogRead(POT1_PIN);
  int val2 = analogRead(POT2_PIN);
  int val3 = analogRead(POT3_PIN);
  int val4 = analogRead(POT4_PIN);

  // Troll Logic
  // Pot 1: Hours (Reversed)
  int hours = map(val1, 0, 1023, 23, 0);

  // Pot 2: Minutes (Normal)
  int minutes = map(val2, 0, 1023, 0, 59);

  // Pot 3: "Chaos" - Adds random offset to minutes
  if (val3 > 100) {
    minutes += map(val3, 100, 1023, -30, 30);
    // Wrap minutes
    if (minutes < 0)
      minutes += 60;
    if (minutes > 59)
      minutes %= 60;
  }

  // Pot 4: "Time Travel" - If high, time runs backwards or forwards rapidly
  static int timeTravelOffset = 0;
  if (val4 > 800) {
    timeTravelOffset += 1; // Forward
  } else if (val4 > 400 && val4 < 600) {
    timeTravelOffset -= 1; // Backward
  }
  // Apply offset
  minutes += timeTravelOffset;
  while (minutes >= 60) {
    minutes -= 60;
    hours++;
  }
  while (minutes < 0) {
    minutes += 60;
    hours--;
  }
  while (hours >= 24)
    hours -= 24;
  while (hours < 0)
    hours += 24;

  u8g2.setFont(u8g2_font_ncenB14_tr);
  drawCentered("Departure Time:", 16);

  char timeStr[10];
  sprintf(timeStr, "%02d:%02d", hours, minutes);
  u8g2.setFont(u8g2_font_courB24_tf);
  drawCentered(timeStr, 50);

  if (buttonPressed) {
    u8g2.clearBuffer();
    drawCentered("Garage Opening...", 32);
    u8g2.sendBuffer();

    // Open Garage
    myservo.write(90); // Open position
    delay(3000);       // Wait for servo

    currentState = STATE_DONE;
    buttonPressed = false;
  }
}

void drawCentered(const char *str, int y) {
  int w = u8g2.getStrWidth(str);
  u8g2.drawStr((256 - w) / 2, y, str);
}
