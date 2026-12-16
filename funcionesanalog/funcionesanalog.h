// funcionesanalog.h
// Sustitutos de analogWrite() y analogRead() hechos a mano con registros.
// Placa: ATmega32U4 (Arduino Leonardo).
//
//  escribirAnalog(pin, valor)  -> como analogWrite(). PWM del Timer1 (tallerpwm).
//  leerAnalog(pin)             -> como analogRead().  ADC del Ejemplo 1 de E/S Analogica.
//
// RESUMEN DE REGISTROS QUE SE TOCAN
// ---------------------------------
//  PWM (Timer1):
//   SREG   bit I                -> cli()/sei(): desactiva/activa interrupciones
//   DDRB   DDB6, DDB7           -> PB6 (pin 10) y PB7 (pin 11) como salida
//   TCCR1A COM1B1:0, COM1C1:0   -> que hacen las patillas OC1B/OC1C (no invertido)
//          WGM11:10             -> modo del timer (bits bajos)
//   TCCR1B WGM13:12             -> modo del timer (bits altos)
//          CS12:10              -> prescaler (y arranca el timer)
//   TCCR1C                      -> se pone a 0 (solo tiene los FOC1x)
//   OCR1A                       -> TOP: fija la frecuencia
//   OCR1B, OCR1C                -> duty de los canales B (pin 10) y C (pin 11)
//
//  ADC:
//   ADCSRA ADEN                 -> enciende el ADC
//          ADPS2:0              -> prescaler del reloj del ADC
//          ADSC                 -> arranca una conversion / indica que acabo
//   ADMUX  REFS1:0              -> tension de referencia
//          MUX4:0               -> canal (bits bajos)
//   ADCSRB MUX5                 -> canal (bit alto)
//   ADC (ADCL + ADCH)           -> resultado de 10 bits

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
  // SREG.I = 0: sin interrupciones mientras se configura. Los registros de
  // 16 bits (OCR1x) se escriben en dos accesos de 8 bits usando un registro
  // TEMP compartido; una interrupcion en medio podria corromperlos.
  cli();

  // DDRB: registro de direccion del puerto B (1 = salida, 0 = entrada).
  // El timer solo saca la onda por OC1B/OC1C si la patilla es salida.
  //   DDB6 -> PB6 = OC1B = pin 10
  //   DDB7 -> PB7 = OC1C = pin 11
  sbi(DDRB, DDB6);
  sbi(DDRB, DDB7);

  // Se borran los tres registros de control del Timer1. Hace falta porque
  // el init() de Arduino ya deja el Timer1 configurado (PWM de 8 bits,
  // prescaler 64) y los sbi() de abajo solo ponen bits a 1, no los quitan.
  //   TCCR1A = COM1A1 COM1A0 COM1B1 COM1B0 COM1C1 COM1C0 WGM11 WGM10
  //   TCCR1B = ICNC1  ICES1  -      WGM13  WGM12  CS12   CS11  CS10
  //   TCCR1C = FOC1A  FOC1B  FOC1C  -      -      -      -     -
  // Con CS12:10 = 000 el timer queda parado hasta elegir prescaler.
  TCCR1A = 0;
  TCCR1B = 0;
  TCCR1C = 0;

  // OCR1B / OCR1C: registros de comparacion de los canales B y C.
  // Empiezan a 0 -> duty 0 % (salidas apagadas).
  OCR1B = 0;
  OCR1C = 0;

  // Modo de funcionamiento: bits WGM13..WGM10 = 1111 -> modo 15,
  // Fast PWM con TOP = OCR1A. El contador sube de 0 a OCR1A y vuelve a 0.
  // Los bits estan repartidos: WGM13:12 en TCCR1B y WGM11:10 en TCCR1A.
  sbi(TCCR1B, WGM13);
  sbi(TCCR1B, WGM12);
  sbi(TCCR1A, WGM11);
  sbi(TCCR1A, WGM10);


  // Prescaler: bits CS12:10 de TCCR1B (Clock Select). Divide los 16 MHz.
  //   CS12 CS11 CS10
  //    0    0    1   -> /1
  //    0    1    0   -> /8
  //    0    1    1   -> /64
  //    1    0    0   -> /256
  //    1    0    1   -> /1024
  // En cuanto CS12:10 deja de ser 000 el timer empieza a contar.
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

  // Compare Output Mode de los canales B y C (en TCCR1A).
  // COM1x1:0 = 10 -> PWM no invertido: la patilla se pone a 1 al llegar
  // a 0 (BOTTOM) y se pone a 0 cuando TCNT1 == OCR1x.
  //   COM1B1:0 -> patilla OC1B (pin 10)
  //   COM1C1:0 -> patilla OC1C (pin 11)
  // (COM1A1:0 se deja en 00: OC1A no se usa porque OCR1A es el TOP.)
  cbi(TCCR1A, COM1B0);
  sbi(TCCR1A, COM1B1);
  cbi(TCCR1A, COM1C0);
  sbi(TCCR1A, COM1C1);

  // OCR1A = TOP: valor maximo del contador en modo 15. Fija la frecuencia
  // y la resolucion del PWM: f = 16 MHz / (prescaler * (1 + TOP)).
  OCR1A = top;

  // SREG.I = 1: se vuelven a permitir las interrupciones.
  sei();
}
void set_pwm_duty(int ch, float duttycicle) {
  //verificar float dentro de rango y si no pasarlo a 0 o a 1
  if (duttycicle > 1) {
    duttycicle = 1.0;
  } else if (duttycicle < 0) {
    duttycicle = 0.0;
  }
  // Se lee OCR1A (el TOP) para pasar el duty 0..1 a un valor 0..TOP.
  // pej: con TOP = 255 y duty 0.5 -> 127
  uint16_t valor = OCR1A * duttycicle;

  // Se escribe el registro de comparacion del canal. En Fast PWM el
  // nuevo valor no se aplica al momento: el hardware lo guarda (doble
  // buffer) y lo carga cuando el contador vuelve a 0, asi no hay glitches.
  //   OCR1B -> duty del pin 10 (OC1B)
  //   OCR1C -> duty del pin 11 (OC1C)
  if (ch == 0) {  //canal B
    OCR1B = valor;
  } else if (ch == 1) {  //canal C
    OCR1C = valor;
  }
}

// Como analogWrite(pin, valor) con valor 0..255: solo pines 10 y 11.
// Llama a pwm1_init() antes (en setup) para elegir la frecuencia.
// No toca registros directamente: los escribe set_pwm_duty() (OCR1B/OCR1C).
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
  // ADCSRA (ADC Control and Status Register A):
  //   ADEN ADSC ADATE ADIF ADIE ADPS2 ADPS1 ADPS0
  // ADEN = 1 -> enciende el ADC.
  sbi(ADCSRA, ADEN); // Turn ADC on

  // ADPS2:0 = 111 -> reloj del ADC = 16 MHz / 128 = 125 kHz.
  // Para 10 bits de precision el ADC necesita entre 50 y 200 kHz.
  sbi(ADCSRA, ADPS2); // Prescaler of /128
  sbi(ADCSRA, ADPS1);
  sbi(ADCSRA, ADPS0);

  // ADMUX (ADC Multiplexer Selection Register):
  //   REFS1 REFS0 ADLAR MUX4 MUX3 MUX2 MUX1 MUX0
  // REFS1:0 = 01 -> referencia = AVCC (5 V), condensador en la patilla AREF.
  // ADLAR se deja a 0 -> resultado ajustado a la derecha (0..1023 en ADC).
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
  // Seleccion de canal: 6 bits MUX5..MUX0 repartidos en dos registros.
  //   ADMUX  bits 4..0 = MUX4..MUX0 -> se borran y se ponen los del canal,
  //                                     sin tocar REFS1:0 ni ADLAR.
  //   ADCSRB bit 5     = MUX5       -> idem (para A0..A5 siempre queda a 0).
  ADMUX = (ADMUX & ~0b011111) | (ADC_PIN & 0b011111);    // Set MUX4..MUX0 pins
  ADCSRB = (ADCSRB & ~0b100000) | (ADC_PIN & 0b100000);  // Set MUX5 pin

  // ADCSRA.ADSC = 1 -> empieza una conversion (modo simple, una sola).
  sbi(ADCSRA, ADSC); //< Start conversion

  // The ADC clears the bit when conversion is done
  // (ADSC sigue a 1 mientras convierte; el hardware lo pone a 0 al acabar.)
  while (getbit(ADCSRA, ADSC) != 0) {}

  // ADC: resultado de 10 bits, formado por ADCL (8 bits bajos) y ADCH
  // (2 bits altos). Hay que leer ADCL antes que ADCH; al usar "ADC" el
  // compilador ya lo hace en ese orden.
  uint16_t value = ADC; // Read result
  return value;
}

#endif
