#include "DHT.h"
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

BluetoothSerial SerialBT;

#define DHTTYPE DHT11
#define IN1 18
#define IN2 19
#define BTN 21
#define IR 17
#define DHTPIN 5

DHT dht(DHTPIN, DHTTYPE);

// Shared variables must be "volatile" if accessed by different cores
volatile bool isOpen = false;
volatile bool isClosed = true;
volatile char lastCmd = '\0';

// Task Handles
TaskHandle_t DoorTask;

void openDoor() {
  Serial.println("Opening...");
  for (int times = 0; times < 120; times++) {
    bool obstaclePresent = (times > 30) ? !digitalRead(IR) : false; // 120 * 0.25 = 30

    if (!obstaclePresent) {
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
      vTaskDelay(100 / portTICK_PERIOD_MS); // FreeRTOS friendly delay
    } else {
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, LOW);
      vTaskDelay(2000 / portTICK_PERIOD_MS);
      times--; // Retrying the step
    }
  }
  stopMotor();
  isOpen = true;
  isClosed = false;
}

void closeDoor() {
  Serial.println("Closing...");
  for (int times = 0; times < 120; times++) {
    bool obstaclePresent = (times < 90) ? !digitalRead(IR) : false; // 120 * 0.75 = 90

    if (!obstaclePresent) {
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, HIGH);
      vTaskDelay(100 / portTICK_PERIOD_MS);
    } else {
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, LOW);
      vTaskDelay(2000 / portTICK_PERIOD_MS);
      times--;
    }
  }
  stopMotor();
  isOpen = false;
  isClosed = true;
}

void stopMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
}

// Core 1: Logic Task (Door, Buttons, Sensors)
void Core1Logic(void * pvParameters) {
  int sensorTimer = 0;
  
  for (;;) { // Infinite loop for the task
    bool buttonInput = (digitalRead(BTN) == HIGH); // Assumes Pull-Down

    if ((buttonInput || lastCmd == 'o') && isClosed) {
      lastCmd = '\0'; // Clear command so it doesn't repeat
      openDoor();
    } 
    else if ((buttonInput || lastCmd == 'c') && isOpen) {
      lastCmd = '\0';
      closeDoor();
    }

    if (sensorTimer >= 100) {
      float h = dht.readHumidity();
      float t = dht.readTemperature();
      if (!isnan(h) && !isnan(t)) {
        SerialBT.printf("Humidity: %.1f%% Temp: %.1fC\n", h, t);
      }
      sensorTimer = 0;
    }

    sensorTimer++;
    vTaskDelay(100 / portTICK_PERIOD_MS); // Yields to system
  }
}

void setup() {
  Serial.begin(115200);
  SerialBT.begin("ChickenDoor_NCSU"); 

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(BTN, INPUT_PULLUP); // Changed to Pullup for stability
  pinMode(IR, INPUT);
  
  dht.begin();
  stopMotor();

  // Create the Logic Task on Core 1
  xTaskCreatePinnedToCore(
    Core1Logic,   /* Function to implement the task */
    "DoorLogic",  /* Name of the task */
    10000,        /* Stack size in words */
    NULL,         /* Task input parameter */
    1,            /* Priority of the task */
    &DoorTask,    /* Task handle */
    1);           /* Core ID: 1 */
}

void loop() {
  // Core 0 (Default): Dedicated to Bluetooth Reading
  if (SerialBT.available()) {
    lastCmd = (char)SerialBT.read();
    Serial.print("BT Received: ");
    Serial.println(lastCmd);
  }
  delay(20); // Small delay to keep Core 0 stable
}