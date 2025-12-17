#define M1 5
#define M2 6
#define M3 7
#define M4 8

void setup() {
  pinMode(M1, OUTPUT);
  pinMode(M2, OUTPUT);
  pinMode(M3, OUTPUT);
  pinMode(M4, OUTPUT);
  
  Serial.begin(9600);
  Serial.println("Robot Ready! Send F/B/L/R/S");
  stopMotors();  // Start stopped
}

void forward() {
  digitalWrite(M1, HIGH); digitalWrite(M2, LOW);
  digitalWrite(M3, HIGH); digitalWrite(M4, LOW);
}

void backward() {
  digitalWrite(M1, LOW);  digitalWrite(M2, HIGH);
  digitalWrite(M3, LOW);  digitalWrite(M4, HIGH);
}

void turnLeft() {
  digitalWrite(M1, LOW);  digitalWrite(M2, HIGH);  // Left backward
  digitalWrite(M3, HIGH); digitalWrite(M4, LOW);  // Right forward
}

void turnRight() {
  digitalWrite(M1, HIGH); digitalWrite(M2, LOW);   // Left forward
  digitalWrite(M3, LOW);  digitalWrite(M4, HIGH);  // Right backward
}

void stopMotors() {
  digitalWrite(M1, LOW); digitalWrite(M2, LOW);
  digitalWrite(M3, LOW); digitalWrite(M4, LOW);
}

char currentCommand = 'S';  // Default: Stop

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();
    
    // Optional: trim whitespace/newline
    if (command == '\n' || command == '\r') return;
    
    command = toupper(command);  // Accept f/F, b/B, etc.

    if (command == 'F' || command == 'B' || command == 'L' || command == 'R' || command == 'S') {
      currentCommand = command;
      
      switch (currentCommand) {
        case 'F': forward();   Serial.println("Forward");  break;
        case 'B': backward();  Serial.println("Backward"); break;
        case 'L': turnLeft();  Serial.println("Left");     break;
        case 'R': turnRight(); Serial.println("Right");    break;
        case 'S': stopMotors(); Serial.println("Stop");    break;
      }
    } else {
      Serial.println("Invalid command. Use F/B/L/R/S");
    }
  }

  // No delay here → super responsive!
  // The motors keep running in the last commanded direction until new command
}