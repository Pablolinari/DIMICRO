// Ejemplo 2 de las diapositivas de E/S Analogica: lectura del ADC por interrupciones.
// El Timer1 genera una interrupcion cada ~0.5 s que recoge la conversion anterior
// y lanza la siguiente. Potenciometro en A0 (extremos a 5V y GND).
//
// Errores de la diapositiva corregidos:
//  1. loop() llamaba a read_converted(): la funcion es read_is_converted().
//  2. Comillas tipograficas en "ADC: " cambiadas por comillas normales.
//  3. Quitado sbi(ADCSRA, ADIE): activaba la interrupcion del ADC sin ISR(ADC_vect)
//     y el micro se reiniciaba al acabar cada conversion. El resultado ya se lee
//     en la ISR del Timer1, asi que no hace falta.

#include <avr/io.h>
#include <avr/interrupt.h>

#define sbi(port, bit) ((port) |= (1 << (bit)))      // set bit
#define cbi(port, bit) ((port) &= ~(1 << (bit)))     // clear bit
#define getbit(port, bit) (((port) >> (bit)) & 1)    // lee bit

volatile bool is_converted = false;
volatile int16_t conversion = 0;

bool read_is_converted() {
  cli();
  bool value = is_converted;
  sei();
  return value;
}

int16_t read_conversion() {
  cli();
  int16_t value = conversion;
  is_converted = false;
  sei();
  return value;
}

void setup() {
  Serial.begin(115200);

  sbi(ADCSRA, ADEN);  // Turn ADC on
  sbi(ADCSRA, ADPS2); // Prescaler of /128
  sbi(ADCSRA, ADPS1);
  sbi(ADCSRA, ADPS0);

  // Select my ADC_PIN:
  const uint8_t ADC_PIN = 0b000111;  // A0 = ADC7, see Table 24-4
  ADMUX = ADMUX | (ADC_PIN & 0b011111);
  ADCSRB = ADCSRB | (ADC_PIN & 0b100000);

  // Select VRef as Vcc
  cbi(ADMUX, REFS1);
  sbi(ADMUX, REFS0);

  // Configure Timer 1 for periodic IRQ (period ~ 0.5 secs)
  cli();
  sbi(TCCR1B, CS12);   // Pone el prescaler a 1024
  cbi(TCCR1B, CS11);
  sbi(TCCR1B, CS10);
  cbi(TCCR1B, WGM13);  // Activa el modo CTC
  sbi(TCCR1B, WGM12);
  cbi(TCCR1A, WGM11);
  cbi(TCCR1A, WGM10);
  OCR1A = 7811;        // Establece el valor del TOP: 16 MHz / 1024 / 7812 = 2 Hz

  sbi(TIMSK1, OCIE1A); // Habilita IRQs solo para el canal A
  cbi(TIMSK1, OCIE1B);
  sei();
}

void loop() {
  if (read_is_converted()) {
    Serial.print("ADC: ");
    Serial.println(read_conversion());
  }
}

ISR(TIMER1_COMPA_vect) {  // Invoked periodically each ~0.5 secs
  static bool first_time = true;
  if (first_time) {
    first_time = false;   // Todavia no hay ninguna conversion que leer
  } else {
    is_converted = true;
    conversion = ADC;     // Resultado de la conversion lanzada hace 0.5 s
  }
  sbi(ADCSRA, ADSC);      // Start a new conversion
}
