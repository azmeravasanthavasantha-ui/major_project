#include <LiquidCrystal.h>
#include <dht11.h>
#include <SoftwareSerial.h>
#include <Stepper.h>

#define dht_apin 12      // DHT11 data pin
#define soundPin A0      // Sound sensor pin
#define wetPin A1        // Wet sensor pin
#define buz A2           // Buzzer pin
#define stepsPerRevolution 2038  // Number of steps per revolution
#define fan A3 

// Stepper motor pins (IN1, IN2, IN3, IN4)
Stepper myStepper(stepsPerRevolution, 8, 10, 9, 11);

// LCD configuration (RS, EN, D4, D5, D6, D7)
LiquidCrystal lcd(2, 3, 4, 5, 6, 7);
dht11 dhtObject;
SoftwareSerial gsm(0, 1);  // GSM module TX, RX

void setup() {
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print("WELCOME");
  delay(1000);
  lcd.clear();
  lcd.print("SMART CRADLE FOR");
  lcd.setCursor(0, 1);
  lcd.print("CHILD SAFETY");
  delay(1000);

  pinMode(buz, OUTPUT);
  pinMode(fan, OUTPUT);
  pinMode(soundPin, INPUT);
  pinMode(wetPin, INPUT);

  // Initialize GSM module
  gsm.begin(9600);
  delay(1000);

  // Initialize stepper motor speed
  myStepper.setSpeed(10);  // Set speed in RPM
}

// Function to send SMS using GSM module
void sendSMS(String message) {
  gsm.println("AT+CMGF=1");  // Set SMS text mode
  delay(1000);
  gsm.println("AT+CMGS=\"+919705475188\"");  // Replace with your mobile number
  delay(1000);
  gsm.println(message);  // SMS content
  delay(1000);
  gsm.println((char)26);  // End of SMS (CTRL+Z)
  delay(3000);
}

// Function to move the stepper motor for rocking the cradle with gradual decrease
void moveStepper() {
  unsigned long startTime = millis();
  int stepAngle = stepsPerRevolution / 4;  // Initial large step

  while (millis() - startTime < 10000) {  // Run for 10 seconds
    // Rotate clockwise and counter-clockwise with decreasing angle
    myStepper.step(stepAngle);
    delay(100);
    myStepper.step(-stepAngle);
    delay(100);

    // Decrease the step angle gradually to slow down the rocking
    if (stepAngle > 20) {
      stepAngle -= 20;  // Decrease the angle by 20 steps per cycle
    }
  }
}

void loop() {
  // Read data from DHT11 sensor
  dhtObject.read(dht_apin);
  float temp = dhtObject.temperature;
  float humidity = dhtObject.humidity;

  // Read values from sound and wet sensors
  int soundValue = digitalRead(soundPin);
  int wetValue = digitalRead(wetPin);
  digitalWrite(fan, LOW);
  // Display temperature and humidity on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(temp);
  lcd.print("C H:");
  lcd.print(humidity);
  lcd.print("%");
  lcd.setCursor(0, 1);
  lcd.print("SND:");
  lcd.print(soundValue ? "YES" : "NO ");
  lcd.print(" WET:");
  lcd.print(wetValue == LOW ? "YES" : "NO ");

  // Crying detected (sound sensor logic)
  if (soundValue == HIGH) {
    digitalWrite(buz, HIGH);
    moveStepper();  // Rock the cradle
    delay(1000);
    digitalWrite(buz, LOW);
    sendSMS("Child crying detected!");
    lcd.setCursor(0, 1);
    lcd.print("SMS: Cry Alert  ");
  }

  // Wet diaper detected (wet sensor logic - LOW means wet)
  if (wetValue == LOW) {
    digitalWrite(buz, HIGH);
    delay(1000);
    digitalWrite(buz, LOW);
    sendSMS("Diaper wet detected!");
    lcd.setCursor(0, 1);
    lcd.print("SMS: Wet Alert  ");
  }

  // High temperature alert
  if (temp > 32) {
    digitalWrite(buz, HIGH);
    digitalWrite(fan, HIGH);
    delay(1000);
    digitalWrite(buz, LOW);
    sendSMS("High Temperature: " + String(temp) + "C");
    lcd.setCursor(0, 1);
    lcd.print("SMS: Temp Alert ");
  }

  delay(2000);  // Delay before next reading
}
