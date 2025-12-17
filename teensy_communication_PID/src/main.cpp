#include <Arduino.h>

float speedScale = 1.0;

const int dirPins[4] = {4, 2, 8, 6};
const int pulPins[4] = {5, 3, 9, 7};

bool dirInverted[4] = {true, false, true, false};

const int encA[4] = {16, 20, 14, 16};   // 18 
const int encB[4] = {17, 21, 15, 17};   // 19

volatile long encoderCount[4] = {0, 0, 0, 0};

// --- motor state ---
float motorFreq[4]   = {0, 0, 0, 0};    // stvarna frekvencija (rampirana)
float targetFreq[4]  = {0, 0, 0, 0};    // željena frekvencija iz komande (apsolutna vrijednost)
int   targetDir[4]   = {1, 1, 1, 1};    // +1 ili -1 (smjer iz komande)
int   currentDir[4]  = {1, 1, 1, 1};    // smjer koji je trenutno postavljen na DIR pinu

bool pulseState[4] = {false, false, false, false};
unsigned long lastPulseMicros[4] = {0, 0, 0, 0};
unsigned long halfPeriod[4] = {0, 0, 0, 0};

// --- ramp tuning (podesi po želji) ---
const float accelHzPerSec = 1200.0f;    // koliko brzo smije rasti frekvencija (Hz/s)
const float decelHzPerSec = 2000.0f;    // koliko brzo smije padati frekvencija (Hz/s)
const float dirChangeStopHz = 5.0f;     // smjer mijenjamo tek kad smo praktično stali

unsigned long lastRampMicros = 0;

int kp = 20, kd = 12, ki = 0, ko = 50;  

String rxBuffer = "";


void updateEncoder(int idx) {
  bool A = digitalRead(encA[idx]);
  bool B = digitalRead(encB[idx]);
  if (A == B) encoderCount[idx]++;
  else        encoderCount[idx]--;
}

void encoderISR0() { updateEncoder(0); }
void encoderISR1() { updateEncoder(1); }
void encoderISR2() { updateEncoder(2); }
void encoderISR3() { updateEncoder(3); }


void applyDirPin(int i, int dirSign)
{
  
  bool dirLevel = (dirSign >= 0);
  
  digitalWrite(dirPins[i], dirInverted[i] ? !dirLevel : dirLevel);
}

void updateRamp()
{
  unsigned long now = micros();
  float dt = (lastRampMicros == 0) ? 0.0f : (now - lastRampMicros) / 1e6f;
  lastRampMicros = now;

  if (dt <= 0.0f) return;

  for (int i = 0; i < 4; i++) {


    if (targetDir[i] != currentDir[i]) {

     
      float df = decelHzPerSec * dt;
      if (motorFreq[i] > df) motorFreq[i] -= df;
      else motorFreq[i] = 0;

   
      if (motorFreq[i] <= dirChangeStopHz) {
        currentDir[i] = targetDir[i];
        applyDirPin(i, currentDir[i]);
        motorFreq[i] = 0;
      }
    }
    else {
   
      float desired = constrain(targetFreq[i], 0.0f, 4000.0f);

      if (desired > motorFreq[i]) {
        float df = accelHzPerSec * dt;
        motorFreq[i] = (motorFreq[i] + df < desired) ? (motorFreq[i] + df) : desired;
      } else if (desired < motorFreq[i]) {
        float df = decelHzPerSec * dt;
        motorFreq[i] = (motorFreq[i] - df > desired) ? (motorFreq[i] - df) : desired;
      }
    }

    if (motorFreq[i] > 0.5f) {
      halfPeriod[i] = (unsigned long)(1000000.0f / (motorFreq[i] * 2.0f));
    } else {
      motorFreq[i] = 0;
      halfPeriod[i] = 0;
      pulseState[i] = false;
      digitalWrite(pulPins[i], LOW);
    }
  }
}


void runMotors() {
  unsigned long now = micros();
  for (int i = 0; i < 4; i++) {
    if (halfPeriod[i] > 0 && (now - lastPulseMicros[i]) >= halfPeriod[i]) {
      pulseState[i] = !pulseState[i];
      digitalWrite(pulPins[i], pulseState[i]);
      lastPulseMicros[i] = now;
    }
  }
}


void parseCommand(String &cmd)
{
  cmd.trim();

  if (cmd == "e") {
    Serial.print(encoderCount[0]); Serial.print(" ");
    Serial.print(encoderCount[1]); Serial.print(" ");
    Serial.print(encoderCount[2]); Serial.print(" ");
    Serial.println(encoderCount[3]);
    return;
  }

  
  if (cmd.startsWith("u ")) {
    sscanf(cmd.c_str(), "u %d:%d:%d:%d", &kp, &kd, &ki, &ko);
    return;
  }

  // CMD: MOTORI m fl fr rl rr
  if (cmd.startsWith("m ")) {

    int fl, fr, rl, rr;
    int matched = sscanf(cmd.c_str(), "m %d %d %d %d", &fl, &fr, &rl, &rr);

    if (matched == 4) {

      int cmdArr[4] = {fl, fr, rl, rr};

      for (int i = 0; i < 4; i++) {
        int v = cmdArr[i];

        
        targetDir[i] = (v < 0) ? -1 : +1;

       
        float f = (float)abs(v);
        f = constrain(f * speedScale, 0.0f, 4000.0f);
        targetFreq[i] = f;
      }
    }
    return;
  }
}

void readSerial()
{
  while (Serial.available()) {

    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      if (rxBuffer.length() > 0) {
        parseCommand(rxBuffer);
        rxBuffer = "";
      }
    }
    else {
      rxBuffer += c;
      if (rxBuffer.length() > 100) rxBuffer = "";
    }
  }
}


void setup()
{
  Serial.begin(500000);

  for (int i = 0; i < 4; i++) {
    pinMode(dirPins[i], OUTPUT);
    pinMode(pulPins[i], OUTPUT);
    digitalWrite(pulPins[i], LOW);

    
    currentDir[i] = +1;
    applyDirPin(i, currentDir[i]);
  }

  for (int i = 0; i < 4; i++) {
    pinMode(encA[i], INPUT_PULLUP);
    pinMode(encB[i], INPUT_PULLUP);
  }

  attachInterrupt(digitalPinToInterrupt(encA[0]), encoderISR0, CHANGE);
  attachInterrupt(digitalPinToInterrupt(encA[1]), encoderISR1, CHANGE);
  attachInterrupt(digitalPinToInterrupt(encA[2]), encoderISR2, CHANGE);
  attachInterrupt(digitalPinToInterrupt(encA[3]), encoderISR3, CHANGE);
}

void loop()
{
  
  encoderCount[0] = -encoderCount[3]; 
  encoderCount[1] = -encoderCount[2]; 

  readSerial();
  updateRamp();   
  runMotors();
}
