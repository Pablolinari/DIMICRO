// funcionesanalog.h
// Sustitutos de analogWrite() y analogRead() hechos a mano con registros.
// Placa: ATmega32U4 (Arduino Leonardo).
//
//  escribirAnalog(pin, valor)  -> como analogWrite(). PWM del Timer1 (tallerpwm).
//  leerAnalog(pin)             -> como analogRead().  ADC del Ejemplo 1 de E/S Analogica.

#ifndef FUNCIONESANALOG_H
#define FUNCIONESANALOG_H

#include <avr/io.h>
#include <avr/interrupt.h>

#ifndef sbi
#define sbi(port, bit) ((port) |= (1 << (bit)))   // set bit
#endif
#ifndef cbi
#define cbi(port, bit) ((port) &= ~(1 << (bit)))  // clear bit
#endif
#ifndef getbit
#define getbit(port, bit) (((port) >> (bit)) & 1) // lee bit
#endif

// =====================================================================
//  SALIDA "ANALOGICA" (PWM con el Timer1) - copiado de tallerpwm
// =====================================================================
// pwm1_init() y set_pwm_duty() son las de tallerpwm.ino, sin cambios:
// Fast PWM modo 15 (TOP = OCR1A), salidas no invertidas en
//
//   pin 10 -> OC1B (PB6)  -> canal 0
//   pin 11 -> OC1C (PB7)  -> canal 1
//
// El pin 9 (OC1A) NO puede dar PWM aqui: OCR1A se usa como TOP.
// Frecuencia = 16 MHz / (prescaler * (1 + TOP))

void pwm1_init(uint16_t top, uint16_t prescaler) {
  cli();
  //oc1c y oc1b como salida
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


  // Configurar prescaler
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

  //asignar al registro B o C

  if (ch == 0) {  //canal B
    OCR1B = valor;
  } else if (ch == 1) {  //canal C
    OCR1C = valor;
  }
}

// Como analogWrite(pin, valor) con valor 0..255: solo pines 10 y 11.
// Llama a pwm1_init() antes (en setup) para elegir la frecuencia.
void escribirAnalog(uint8_t pin, uint8_t valor) {
  if (pin == 10) {
    set_pwm_duty(0, valor / 255.0);
  } else if (pin == 11) {
    set_pwm_duty(1, valor / 255.0);
  }
}

// =====================================================================
//  ENTRADA ANALOGICA (ADC) - Ejemplo 1 de las diapositivas de E/S Analogica
// =====================================================================
// adc_init() son las lineas del setup() del ejemplo y leerAnalog() las del
// loop(), pero esperando a que acabe la conversion para devolver el valor.
// Llamar a adc_init() una vez en setup().
//
// Unico cambio respecto a la diapositiva: al elegir el canal se borran antes
// los bits MUX del canal anterior. Con solo "|" los bits nunca vuelven a 0 y,
// despues de leer A0 (111), una lectura de A1 (110) seguiria leyendo A0.

void adc_init() {
  sbi(ADCSRA, ADEN); // Turn ADC on
  sbi(ADCSRA, ADPS2); // Prescaler of /128
  sbi(ADCSRA, ADPS1);
  sbi(ADCSRA, ADPS0);

  cbi(ADMUX, REFS1); // Select VRef as Vcc
  sbi(ADMUX, REFS0);
}

// Como analogRead(pin): pin A0..A5 (o 0..5). Devuelve 0..1023.
uint16_t leerAnalog(uint8_t pin) {
  // Canal del ADC de cada pin, see Table 24-4:
  //                                  A0 A1 A2 A3 A4 A5
  static const uint8_t canalADC[6] = {7, 6, 5, 4, 1, 0};
  if (pin >= A0) {
    pin -= A0;  // A0..A5 -> 0..5
  }
  if (pin > 5) {
    return 0;   // pin sin ADC
  }

  const uint8_t ADC_PIN = canalADC[pin];
  ADMUX = (ADMUX & ~0b011111) | (ADC_PIN & 0b011111);    // Set MUX4..MUX0 pins
  ADCSRB = (ADCSRB & ~0b100000) | (ADC_PIN & 0b100000);  // Set MUX5 pin

  sbi(ADCSRA, ADSC); //< Start conversion

  // The ADC clears the bit when conversion is done
  while (getbit(ADCSRA, ADSC) != 0) {}

  uint16_t value = ADC; // Read result
  return value;
}

#endif
