#ifndef MOTOR_H
#define MOTOR_H
#include "config.h"

// Desde practica.ino:
//   setup() -> motorSetup();
//   loop()  -> motorActualizar();   (NUNCA bloquea)
//
// motor.cpp lee las variables compartidas de config.h (consignaRpm, aceleracion,
// kp/ki/kd, motorEnMarcha, usarPotenciometro) y hace todo lo demás.

void motorSetup();
void motorActualizar();

// Lecturas para mostrar en el LCD
double motorRpmReal();      // velocidad medida (con signo: + derecha, - izquierda)
double motorRpmObjetivo();  // consigna actual de la rampa (con signo)
int    motorPwm();          // salida del PID (0..255)
int    motorPotenciometro();// rpm que pide el potenciómetro (con signo)
int    motorDireccion();    // 1 = derecha, 0 = izquierda

#endif // MOTOR_H
