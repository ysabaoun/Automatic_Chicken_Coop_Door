Repository for my freshman design project: an Automatic Chicken Coop Door.

This project entails a full design process with 3D modeling the door in Fusion360, as well as designing the electronics and code for operating an IoT poultry system.

The door will utilize an IR sensor attached to the door to detect obstacle presence, a L298N-controlled motor to open and close the door, and a DHT11 humidity/temperature sensor to monitor the chicken coop environmental state.

A user can interact with the IoT system using a Java application that communicates with the ESP32 (primary microcontroller) to open/close the door and see sensor data, as well as configure automatic opening and closing time.
