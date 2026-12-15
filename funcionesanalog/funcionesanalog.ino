// Prueba de escribirAnalog() y leerAnalog() (ver funcionesanalog.h).
// Placa: ATmega32U4 (Arduino Leonardo).
//
// Montaje:
//  - Potenciometro en A0 (extremos a 5V y GND).
//  - LED + resistencia en el pin 10 y otro en el pin 11 (a GND).
//
// El LED del pin 10 sigue al potenciometro y el del 11 hace lo contrario.
// Por el monitor serie (115200) sale lo que lee leerAnalog() y, al lado,
// lo que lee analogRead() de Arduino para comparar.

#include "funcionesanalog.h"

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  Serial.println("Prueba funcionesanalog");
  pwm1_init(255, 64);  // Fast PWM, TOP = OCR1A = 255 -> ~977 Hz
  adc_init();          // ADC: /128, VRef = Vcc
}

void loop() {
  uint16_t lectura = leerAnalog(A0);  // 0..1023
  uint8_t valor = lectura / 4;        // 0..255

  escribirAnalog(10, valor);
  escribirAnalog(11, 255 - valor);

  Serial.print("leerAnalog: ");
  Serial.print(lectura);
  Serial.print("\tanalogRead: ");
  Serial.print(analogRead(A0));
  Serial.print("\tPWM pin10: ");
  Serial.print(valor);
  Serial.print("\tOCR1B: ");
  Serial.print(OCR1B);
  Serial.print("/");
  Serial.println(OCR1A);

  delay(200);
}
