
void setup() {
  Serial.begin(9600);
}

void loop() {
  Serial.println(F("Arduino here, command me!"));

  if (Serial.available()) { // if there is data coming
    String command = Serial.readStringUntil('\n'); // read string until meet newline character

    Serial.println(command);

    // if (command == "LED OFF") {
      // Serial.println("LED is turned OFF"); // reports action to smartphone app
      // TODO: control your LED here
    // } else if (command == "LED ON") {
      // Serial.println("LED is turned ON"); // reports action to smartphone app
      // TODO: control your LED here
    }
    delay(500);
}

 

