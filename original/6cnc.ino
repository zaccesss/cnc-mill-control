#include <LiquidCrystal.h> // Include library for handling the LCD

// Define pin connections for easy reference and maintenance
const int pinRedLED = 2;       // Red LED pin
const int pinYellowLED = 3;    // Yellow LED pin
const int pinGreenLED = 4;     // Green LED pin
const int pinBuzzer = 5;       // Buzzer pin
const int pinEmergencyStop = 6;// Emergency stop button pin
const int pinStartButton = 9;  // Start button for the cutting cycle
const int pinToggleSwitch = 7; // Door sensor switch pin
const int pinMotor = 10;        // DC motor control pin

// Initialize the LCD on pins A0 to A5
LiquidCrystal lcd(A0, A1, A2, A3, A4, A5);

// Boolean flags to manage system state
bool doorInitiallyOpened = false; // Ensures the door is opened first at the start
bool cuttingCycleActive = false;   // Tracks the state of the cutting cycle
unsigned long cycleEndTime = 0;    // Manages delay after cutting before the door can open

void setup() {
  // Configure pin modes for each component
  pinMode(pinRedLED, OUTPUT);
  pinMode(pinYellowLED, OUTPUT);
  pinMode(pinGreenLED, OUTPUT);
  pinMode(pinBuzzer, OUTPUT);
  pinMode(pinEmergencyStop, INPUT_PULLUP);
  pinMode(pinStartButton, INPUT_PULLUP);
  pinMode(pinToggleSwitch, INPUT_PULLUP);
  pinMode(pinMotor, OUTPUT);

  // Initialize the LCD display
  lcd.begin(16, 2);
  lcd.clear();
  digitalWrite(pinGreenLED, LOW); // Start with the green LED off
  digitalWrite(pinRedLED, LOW); // Start with the red LED off
  digitalWrite(pinYellowLED, LOW); // Start with the yellow LED off

}

void loop() {
  // Emergency stop logic
  if (digitalRead(pinEmergencyStop) ==HIGH) {
    performEmergencyStop();
  }

  // Door state handling
  if (digitalRead(pinToggleSwitch) == HIGH) {
    if (!cuttingCycleActive) {
      doorInitiallyOpened = true; // Record that the door has been opened at least once
      lcd.clear();
       lcd.print("Close Door to Start");
      digitalWrite(pinGreenLED, LOW);
      digitalWrite(pinRedLED, HIGH); // Alert user with red LED
    } else {
      performEmergencyStop(); // Trigger emergency stop if the door opens during a cutting cycle
    }
  } else if (doorInitiallyOpened) { // Proceed only if the door was initially opened
    lcd.clear();
    lcd.print("Ready");
    digitalWrite(pinGreenLED, HIGH);
    digitalWrite(pinRedLED, LOW);

    // Start the cutting cycle if the start button is pressed
    if (digitalRead(pinStartButton) == HIGH && !cuttingCycleActive) {
      startCuttingCycle();
 
    }

    // Delay management before allowing the door to open after cutting
    if (cuttingCycleActive && millis() > cycleEndTime) {
      cuttingCycleActive = false;
      lcd.clear();
      lcd.print("Cycle Complete");
      digitalWrite(pinYellowLED, LOW);
      delay(5000); // 5-second delay before allowing the door to open again
    }
  }
}

// Function to start the cutting cycle
void startCuttingCycle() {
   
  cuttingCycleActive = true;

  digitalWrite(pinYellowLED, HIGH); // Indicate the cycle is active
        if (digitalRead(pinEmergencyStop) ==HIGH) {
    performEmergencyStop();
        }else{
  digitalWrite(pinMotor, HIGH); // Activate the motor
  lcd.clear();
          lcd.print("Cutting...");
        }
  for(int i=0;i<40;i++){
          if (digitalRead(pinEmergencyStop) ==HIGH) {
    performEmergencyStop();
        }else{
          delay(250); // Simulate a 1-second cutting cycle
          }
  }
  digitalWrite(pinMotor, LOW); // Stop the motor
  cycleEndTime = millis() + 5000; // Set the delay time before door can be opened
}

// Function to perform an emergency stop
void performEmergencyStop() {
  digitalWrite(pinMotor, LOW); // Stop the motor immediately
  digitalWrite(pinRedLED, HIGH); // Turn on red LED for alert
  digitalWrite(pinYellowLED, LOW);
  digitalWrite(pinGreenLED, LOW);
  digitalWrite(pinBuzzer, HIGH); // Sound the buzzer
  lcd.clear();
  lcd.print("Emergency Stop!");
  delay(2000); // Keep the buzzer on for 5 seconds
  digitalWrite(pinBuzzer, LOW);lcd.clear();
  cuttingCycleActive = false; // Reset the cycle activity flag
 /* while (digitalRead(pinEmergencyStop) ==HIGH) {
    delay(100); // Wait here until the emergency stop button is released
  }*/
}
