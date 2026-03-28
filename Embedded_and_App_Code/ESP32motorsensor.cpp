#include <dht.h>                                  // Include for temp/humidity sensor


#define DIR  33                                   // Pin defintions
#define STEP 25
#define LED  32
#define BTN  21
#define MOV  19
#define HT   18


bool isOpen;


void alternatePin(int pin, int times, int speed){   // Function to alternate the motor set number of steps
  int i = 0;
  for (; i < times && !digitalRead(MOV); i++){
    digitalWrite(pin, HIGH);
    delayMicroseconds(speed);
    digitalWrite(pin, LOW);
    delayMicroseconds(speed);
  }
}


void setup() {
  Serial.begin(115200);
  Serial.println("Chicken Door FEDD");


  pinMode(DIR, OUTPUT);                           // Set outputs (direction of motor, motor enable, LED indicator)  
  pinMode(STEP, OUTPUT);
  pinMode(LED, OUTPUT);


  pinMode(BTN, INPUT);                            // Set inputs (switch/button, movement sensor, humidity and temp sensor)
  pinMode(MOV, INPUT);
//pinMode(HT, INPUT);                             // Will implement at some point https://wokwi.com/projects/344892337559700051


  isOpen = false;
}


void loop() {
  if (digitalRead(BTN) && !digitalRead(MOV)) {                 // Check if switch is active
    digitalWrite(LED, HIGH);
   
    if (!isOpen) {
      digitalWrite(DIR, LOW);                     // Set opening direction
      Serial.println("Opening...");
    } else {
      digitalWrite(DIR, HIGH);                    // Set closing direction
      Serial.println("Closing...");
    }


    alternatePin(STEP, 200, 2000);


    isOpen = !isOpen;                             // Toggle state (FSMs woohoo)
    digitalWrite(LED, LOW);
    delay(500);                                   // Debounce delay
  }
 
  delay(10);
}
