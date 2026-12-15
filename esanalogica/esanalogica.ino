// Ejemplo 1 de las diapositivas de E/S Analogica: lectura del ADC sin analogRead()
// Potenciometro en A0 (extremos a 5V y GND). El valor sale por el monitor serie.

#include <avr/io.h>

#define sbi(port, bit) ((port) |= (1 << (bit)))      // set bit
#define cbi(port, bit) ((port) &= ~(1 << (bit)))     // clear bit
#define getbit(port, bit) (((port) >> (bit)) & 1)    // lee bit

bool working = false;

void setup() {
  Serial.begin(115200);

  sbi(ADCSRA, ADEN);  // Turn ADC on
  sbi(ADCSRA, ADPS2); // Prescaler of /128
  sbi(ADCSRA, ADPS1);
  sbi(ADCSRA, ADPS0);

  // Select my ADC_PIN (A0 = ADC7, see Table 24-4)
  // Corregido: con "ADMUX = ADMUX | canal" solo se ponen bits a 1 y nunca se
  // borran los del canal anterior. Hay que limpiar MUX4..0 y MUX5 antes.
  const uint8_t ADC_PIN = 0b000111;
  ADMUX  = (ADMUX  & ~0b011111) | (ADC_PIN & 0b011111);   // MUX4..MUX0
  ADCSRB = (ADCSRB & ~(1 << MUX5)) | ((ADC_PIN & 0b100000) ? (1 << MUX5) : 0);  // MUX5
  cbi(ADMUX, ADLAR);  // Resultado ajustado a la derecha (0..1023)
  cbi(ADMUX, REFS1);  // Select VRef as Vcc
  sbi(ADMUX, REFS0);

  delay(5000);  // So that Serial Monitor window has time to initialize
}

void loop() {
  if (!working) {
    sbi(ADCSRA, ADSC);  //< Start conversion
    working = true;
  }

  // The ADC clears the bit when conversion is done
  if (getbit(ADCSRA, ADSC) == 0) {
    working = false;
    uint16_t value = ADC;  // Read result
    Serial.print("ADC: ");
    Serial.println(value);
    delay(2000);
  }
}
