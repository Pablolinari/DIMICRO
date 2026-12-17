// Prueba de escribirAnalog() y leerAnalog() (ver funcionesanalog.h).
// Placa: ATmega32U4 (Arduino Leonardo).
//
// Montaje: el MISMO cableado que la practica (practica/config.h, PINES.md):
//  - Teclado (divisor resistivo) en A0  (PF7, ADC7)
//  - Potenciometro en A1                (PF6, ADC6), extremos a 5V y GND
//  - Puente en H: IN1 en A2 (PF5), IN2 en A3 (PF4), ENABLE en 10 (PB6, OC1B)
//  - Pin 11 (OC1C) sin conectar: pwm1_init() lo pone como salida a 0 %
//
// El potenciometro mueve el motor: en el centro parado, hacia un lado gira
// en un sentido y hacia el otro en el contrario (como en la practica).
// Por el monitor serie (115200) sale lo que leen leerAnalog() y analogRead()
// del teclado y del potenciometro, para comparar, y el PWM que se aplica.

#include "funcionesanalog.h"

// Pines (los mismos que en practica/config.h)
#define PIN_TECLADO  A0
#define PIN_POT      A1
#define PIN_IN1      A2
#define PIN_IN2      A3
#define PIN_ENABLE   10      // OC1B -> canal 0 de set_pwm_duty

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  Serial.println("Prueba funcionesanalog (cableado de la practica)");

  cbi(DDRF, DDF7);    // teclado (A0 = PF7) como entrada
  cbi(PORTF, PORTF7); // sin pull-up
  cbi(DDRF, DDF6);    // potenciometro (A1 = PF6) como entrada
  cbi(PORTF, PORTF6); // sin pull-up
  sbi(DDRF, DDF5);    // IN1 (A2 = PF5) como salida
  sbi(DDRF, DDF4);    // IN2 (A3 = PF4) como salida

  pwm1_init(511, 64);  // Fast PWM, TOP = OCR1A = 511 -> ~488 Hz (igual que en la practica)
  adc_init();          // ADC: /128, VRef = Vcc
  escribirAnalog(PIN_ENABLE, 0);  // arranca parado
}

void loop() {
  uint16_t tecladoPropio = leerAnalog(PIN_TECLADO);
  uint16_t potPropio = leerAnalog(PIN_POT);

  // Potenciometro centrado en 512: el signo da el sentido, el modulo la velocidad
  int pot = (int)potPropio - 512;
  int direccion = (pot >= 0) ? 1 : 0;
  int modulo = abs(pot);
  uint8_t pwm;
  if (modulo < 20) {
    pwm = 0;                              // zona muerta en el centro
  } else if (modulo > 490) {
    pwm = 255;                            // margen en los extremos: el pot no siempre llega a 0/1023
  } else {
    pwm = map(modulo, 20, 490, 0, 255);   // 20..490 -> 0..255
  }

  if (direccion == 1) {
    sbi(PORTF, PORTF5);   // IN1 (A2 = PF5) = 1
    cbi(PORTF, PORTF4);   // IN2 (A3 = PF4) = 0
  } else {
    cbi(PORTF, PORTF5);   // IN1 = 0
    sbi(PORTF, PORTF4);   // IN2 = 1
  }
  escribirAnalog(PIN_ENABLE, pwm);

  Serial.print("Teclado leerAnalog: ");
  Serial.print(tecladoPropio);
  Serial.print(" analogRead: ");
  Serial.print(analogRead(PIN_TECLADO));
  Serial.print("\tPot leerAnalog: ");
  Serial.print(potPropio);
  Serial.print(" analogRead: ");
  Serial.print(analogRead(PIN_POT));
  Serial.print("\tSentido: ");
  Serial.print(direccion);
  Serial.print("\tPWM: ");
  Serial.print(pwm);
  Serial.print("\tOCR1B: ");
  Serial.print(OCR1B);
  Serial.print("/");
  Serial.println(OCR1A);

  delay(200);
}
