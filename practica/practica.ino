#include "config.h"
#include "motor.h"
#include "lcd.h"
#include "teclado.h"

// Variables compartidas (declaradas con extern en config.h)

int   consignaRpm = RPM_SETPOINT_INICIAL;
int   aceleracion = 1;
float kp = PID_KP;
float ki = PID_KI;
float kd = PID_KD;
bool  motorEnMarcha = false;
bool  usarPotenciometro = false;

void setup(){
  Serial.begin(SERIAL_BAUDRATE);
  lcdSetup();
  tecladoSetup();
  motorSetup();
}
void loop(){
  motorActualizar();

}
