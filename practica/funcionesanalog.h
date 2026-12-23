
#ifndef FUNCIONESANALOG_H
#define FUNCIONESANALOG_H

#include <avr/io.h>
#include <avr/interrupt.h>
#include "config.h"  

//pwm practica pwm
void pwm1_init(uint16_t top, uint16_t prescaler) {
  cli();

  //   DDB6  = pin 10
  //   DDB7 =pin 11
  sbi(DDRB, DDB6);
  sbi(DDRB, DDB7);

  TCCR1A = 0;
  TCCR1B = 0;
  TCCR1C = 0;

  OCR1B = 0;
  OCR1C = 0;

  
  // configurar modoe fastpwm con tope ocr1A
  sbi(TCCR1B, WGM13);
  sbi(TCCR1B, WGM12);
  sbi(TCCR1A, WGM11);
  sbi(TCCR1A, WGM10);

	// configurar el prescaler
  switch (prescaler) {
    case 1:
      sbi(TCCR1B, CS10);
      break;
    case 8:
      sbi(TCCR1B, CS11);
      break;
    case 64:
      sbi(TCCR1B, CS11);
      sbi(TCCR1B, CS10);
      break;
    case 256:
      sbi(TCCR1B, CS12);
      break;
    case 1024:
      sbi(TCCR1B, CS12);
      sbi(TCCR1B, CS10);
      break;
  }

	//habilitar b y c 

  cbi(TCCR1A, COM1B0);
  sbi(TCCR1A, COM1B1);
  cbi(TCCR1A, COM1C0);
  sbi(TCCR1A, COM1C1);


  OCR1A = top;
  sei();

}
void set_pwm_duty(int ch, float duttycicle) {
  //verificar float dentro de rango y si no pasarlo a 0 o a 1
  if (duttycicle > 1) {
    duttycicle = 1.0;
  } else if (duttycicle < 0) {
    duttycicle = 0.0;
  }
  // convertir a valor uint16_t calcular el 50% del toper de ocra pej
  uint16_t valor = OCR1A * duttycicle;
// asignar registro b o c

  if (ch == 0) {  //canal B
    OCR1B = valor;
  } else if (ch == 1) {  //canal C
    OCR1C = valor;
  }
}
// lo mismo que analogread , pero solo en los puertos 10 y 11
void escribirAnalog(uint8_t pin, uint8_t valor) {
  if (pin == 10) {
    set_pwm_duty(0, valor / 255.0);
  } else if (pin == 11) {
    set_pwm_duty(1, valor / 255.0);
  }
}

//lo mismo que las diapositivas
void adc_init() {
  sbi(ADCSRA, ADEN); // Turn ADC on
  sbi(ADCSRA, ADPS2); // Prescaler  /128
  sbi(ADCSRA, ADPS1);
  sbi(ADCSRA, ADPS0);

  cbi(ADMUX, REFS1); // Select VRef as Vcc
  sbi(ADMUX, REFS0);
}
// lo mismo que las diapositivas  leer analogico
uint16_t leerAnalog(uint8_t pin) {
  if (pin != PIN_TECLADO && pin != PIN_POT) {
    return 0;
  }

  const uint8_t ADC_PIN = (pin == PIN_TECLADO) ? TECLADO_BIT : POT_BIT; // ADC7 = A0, ADC6 = A1
  ADMUX = (ADMUX & ~0b011111) | (ADC_PIN & 0b011111); // Set MUX4..MUX0 pins
  ADCSRB = (ADCSRB & ~0b100000) | (ADC_PIN & 0b100000); // Set MUX5 pin

  sbi(ADCSRA, ADSC); //< Start conversion

  // The ADC clears the bit when conversion is done
  while (getbit(ADCSRA, ADSC) != 0) {}

  uint16_t value = ADC; // Read result
  return value;
}

#endif
