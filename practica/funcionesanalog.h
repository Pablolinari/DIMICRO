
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


void adc_init() {
  // encender el adc
  sbi(ADCSRA, ADEN);

  // configurar el prescaler a 128 16/128
  sbi(ADCSRA, ADPS2);
  sbi(ADCSRA, ADPS1);
  sbi(ADCSRA, ADPS0);

  // referencia AVCC (5V), resultado ajustado a la derecha
  cbi(ADMUX, REFS1);
  sbi(ADMUX, REFS0);
}

// lo mismo que analogread, pero solo en los pines A0..A5 
uint16_t leerAnalog(uint8_t pin) {
  //                                  A0 A1 A2 A3 A4 A5
  static const uint8_t canalADC[6] = {7, 6, 5, 4, 1, 0};
  // pasar A0..A5 a 0..5
  if (pin >= A0) {
    pin -= A0;
  }
  // si el pin no tiene adc devolver 0
  if (pin > 5) {
    return 0;
  }

  const uint8_t ADC_PIN = canalADC[pin];
  // seleccionar el canal en MUX4..MUX0 (ADMUX) y MUX5 (ADCSRB)
  ADMUX = (ADMUX & ~0b011111) | (ADC_PIN & 0b011111);
  ADCSRB = (ADCSRB & ~0b100000) | (ADC_PIN & 0b100000);

  // empezar la conversion
  sbi(ADCSRA, ADSC);

  // esperar a que acabe (ADSC se pone a 0)
  while (getbit(ADCSRA, ADSC) != 0) {}

  // leer el resultado
  uint16_t value = ADC;
  return value;
}

#endif
