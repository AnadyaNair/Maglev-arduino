// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>

// LiquidCrystal_I2C lcd(0x27, 16, 2);  // try 0x3F if 0x27 doesn’t work

// void setup() {
//   lcd.init();
//   lcd.backlight();
//   lcd.setCursor(0, 0);
//   lcd.print("Hello, World!");
// }

// void loop() {
//   lcd.setCursor(0, 1);
//   lcd.print(millis() / 1000);
//   delay(1000);
// }

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
const int buzzerPin = 8;

Servo sweepServo;  // servo controlling sweep
Servo knobServo;   // servo controlling knob

int countdown = 10; // departure now 10s
unsigned long lastUpdate = 0;
unsigned long startDelay = 5000;  // 5 seconds before starting countdown
bool started = false;
bool departed = false;
bool arrived = false;

// IR and LEDs
const int irPin = 2;     // IR sensor output -> D2
const int greenLed = 11; // green LED (no train)
const int redLed   = 12; // red LED (train nearby)

// Custom characters
byte trainIcon[8] = {
  B00100,
  B01110,
  B10101,
  B11111,
  B11111,
  B01110,
  B01010,
  B11011
};

byte hourglassIcon[8] = {
  B11111,
  B10001,
  B01010,
  B00100,
  B01010,
  B10001,
  B11111,
  B00000
};

// Tunes
void playHappyDepartureTune() {
  int melody[] = {523, 659, 784, 659, 988, 1047};
  int duration[] = {200, 200, 200, 200, 250, 400};
  for (int i = 0; i < 6; i++) {
    tone(buzzerPin, melody[i]);
    delay(duration[i]);
    noTone(buzzerPin);
    delay(50);
  }
}

void playWelcomeTune() {
  int melody[] = {523, 659, 784, 659, 988};
  int duration[] = {150, 150, 150, 150, 300};
  for (int i = 0; i < 5; i++) {
    tone(buzzerPin, melody[i]);
    delay(duration[i]);
    noTone(buzzerPin);
    delay(50);
  }
}

void playMaglevWhoosh() {
  for (int freq = 300; freq <= 2000; freq += 20) {
    tone(buzzerPin, freq);
    delay(10);
  }
  noTone(buzzerPin);
  delay(100);
  for (int i = 0; i < 3; i++) {
    tone(buzzerPin, 1800 + i * 100);
    delay(150);
    noTone(buzzerPin);
    delay(100);
  }
  for (int freq = 2000; freq >= 800; freq -= 30) {
    tone(buzzerPin, freq);
    delay(8);
  }
  noTone(buzzerPin);
}

void playArrivalTune() {
  int melody[] = {784, 988, 880, 1047, 988, 784};
  int duration[] = {200, 200, 200, 300, 300, 400};
  for (int i = 0; i < 6; i++) {
    tone(buzzerPin, melody[i]);
    delay(duration[i]);
    noTone(buzzerPin);
    delay(60);
  }
}

// IR + LED control
void updateLedFromIr() {
  int irVal = digitalRead(irPin);
  bool detected = (irVal == LOW);  // LOW = object present (most IR sensors)

  if (detected) {
    digitalWrite(redLed, HIGH);
    digitalWrite(greenLed, LOW);
  } else {
    digitalWrite(redLed, LOW);
    digitalWrite(greenLed, HIGH);
  }
}

// --- NEW FUNCTION: Preparing test-run ---
void systemTestRun() {
  // Blink LEDs rapidly and play a welcome tune
  for (int i = 0; i < 10; i++) {
    digitalWrite(redLed, HIGH);
    digitalWrite(greenLed, LOW);
    delay(100);
    digitalWrite(redLed, LOW);
    digitalWrite(greenLed, HIGH);
    delay(100);
  }

  playWelcomeTune();

  // Sweep servos to test
  sweepServo.write(0);
  delay(300);
  sweepServo.write(180);
  delay(300);
  sweepServo.write(90);  // return to center

  knobServo.write(180);
  delay(300);
  knobServo.write(0);
  delay(300);
}

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.clear();

  pinMode(buzzerPin, OUTPUT);

  sweepServo.attach(9);
  knobServo.attach(10);

  sweepServo.write(90);  // center
  knobServo.write(0);    // start

  pinMode(irPin, INPUT);
  pinMode(greenLed, OUTPUT);
  pinMode(redLed, OUTPUT);
  digitalWrite(greenLed, LOW);
  digitalWrite(redLed, LOW);

  lcd.createChar(0, trainIcon);
  lcd.createChar(1, hourglassIcon);

  lcd.setCursor(0, 0);
  lcd.write(byte(0));
  lcd.print(" MagLev CRC601");
  lcd.setCursor(0, 1);
  lcd.print(" Preparing...");

  // Run initial test sequence
  systemTestRun();
}

void loop() {
  unsigned long now = millis();
  updateLedFromIr();  // Always active

  // 5s initial delay
  if (!started && now >= startDelay) {
    started = true;
    countdown = 10;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.write(byte(0));
    lcd.print(" MagLev CRC601");
    lcd.setCursor(0, 1);
    lcd.write(byte(1));
    lcd.print(" Departure: ");
    lcd.print(countdown);
    lcd.print("s");
  }

  // Departure countdown
  if (started && !departed && now - lastUpdate >= 1000) {
    lastUpdate = now;
    countdown--;

    if (countdown >= 0) {
      int toneFreq = 300 + (10 - countdown) * 50;
      tone(buzzerPin, toneFreq, 100);

      lcd.setCursor(0, 1);
      lcd.write(byte(1));
      lcd.print(" Departure: ");
      if (countdown < 10) lcd.print(" ");
      lcd.print(countdown);
      lcd.print("s ");
    }

    if (countdown == 0) {
      sweepServo.write(180);
      delay(1000);
      knobServo.write(180);
    }

    if (countdown < 0) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.write(byte(0));
      lcd.print(" MagLev CRC601");
      lcd.setCursor(0, 1);
      lcd.print(" Departed!");

      playHappyDepartureTune();
      delay(500);
      playMaglevWhoosh();

      departed = true;
      countdown = 15;
      delay(3000);

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.write(byte(0));
      lcd.print(" MagLev CRC601");
      lcd.setCursor(0, 1);
      lcd.write(byte(1));
      lcd.print(" Arriving: ");
      lcd.print(countdown);
      lcd.print("s ");

      sweepServo.write(90);
      lastUpdate = millis();
    }
  }

  // Arrival countdown
  if (departed && !arrived && now - lastUpdate >= 1000) {
    lastUpdate = now;
    countdown--;

    if (countdown >= 0) {
      int toneFreq = 1000 - (15 - countdown) * 40;
      tone(buzzerPin, toneFreq, 100);

      lcd.setCursor(0, 1);
      lcd.write(byte(1));
      lcd.print(" Arriving: ");
      if (countdown < 10) lcd.print(" ");
      lcd.print(countdown);
      lcd.print("s ");
    } else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.write(byte(0));
      lcd.print(" MagLev CRC601");
      lcd.setCursor(0, 1);
      lcd.print(" Arrived Safely!");
      playArrivalTune();
      arrived = true;

      knobServo.write(0);
    }
  }
}
