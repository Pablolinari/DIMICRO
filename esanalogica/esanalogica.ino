// E/S analogica en el ATmega32U4 (Leonardo / Micro) sin usar analogRead() ni analogWrite()
//
// Montaje: potenciometro en A0 (extremos a 5V y GND) y LED con resistencia en el pin 9.
// El potenciometro controla el brillo del LED.

#include <avr/io.h>

#define sbi(port, bit) ((port) |= (1 << (bit)))      // set bit
#define cbi(port, bit) ((port) &= ~(1 << (bit)))     // clear bit
#define getbit(port, bit) (((port) >> (bit)) & 1)    // lee bit

const uint8_t PIN_POT = A0;
const uint8_t PIN_LED = 9;

/******************************************************************************
 * ENTRADA ANALOGICA (ADC)
 ******************************************************************************/

// Canal del ADC al que esta conectado cada pin A0..A11 de la placa
const uint8_t CANAL_ADC[] = { 7, 6, 5, 4, 1, 0, 8, 10, 11, 12, 13, 9 };
const uint8_t NUM_CANALES = sizeof(CANAL_ADC);

void adc_init() {
  ADCSRA = 0;  // sin interrupciones ni autodisparo

  // Prescaler 128: 16 MHz / 128 = 125 kHz (para 10 bits debe estar entre 50 y 200 kHz)
  sbi(ADCSRA, ADPS2);
  sbi(ADCSRA, ADPS1);
  sbi(ADCSRA, ADPS0);

  // Vref = Vcc (5 V) y resultado ajustado a la derecha (ADLAR = 0)
  ADMUX = 0;
  cbi(ADMUX, REFS1);
  sbi(ADMUX, REFS0);

  sbi(ADCSRA, ADEN);  // enciende el ADC
}

// Selecciona el canal del pin (A0..A11, o 0..11) e inicia una conversion.
// Devuelve false si el pin no es analogico.
bool adc_inicia(uint8_t pin) {
  if (pin >= A0) pin -= A0;
  if (pin >= NUM_CANALES) return false;

  // ADC0..ADC7 -> MUX5..0 = 000xxx     ADC8..ADC13 -> MUX5..0 = 100xxx
  uint8_t canal = CANAL_ADC[pin];
  uint8_t mux = (canal < 8) ? canal : (0b100000 | (canal - 8));

  // Hay que borrar el canal anterior antes de poner el nuevo
  ADMUX = (ADMUX & ~0b011111) | (mux & 0b011111);     // MUX4..MUX0
  ADCSRB = (ADCSRB & ~0b100000) | (mux & 0b100000);   // MUX5

  sbi(ADCSRA, ADSC);  // empieza la conversion
  return true;
}

// El hardware pone ADSC a 0 cuando termina la conversion
bool adc_listo() {
  return getbit(ADCSRA, ADSC) == 0;
}

// Sustituye a analogRead(): devuelve 0..1023. Espera a que acabe la conversion (~104 us).
// Para no bloquear, usar adc_inicia(), comprobar adc_listo() y leer el registro ADC.
int mi_analogRead(uint8_t pin) {
  if (!adc_inicia(pin)) return 0;
  while (!adc_listo()) {}
  return ADC;
}

/******************************************************************************
 * SALIDA ANALOGICA (PWM)
 * El ATmega32U4 no tiene DAC: la tension media se regula con el ciclo de trabajo.
 *
 *   pin 9  = PB5 = OC1A      pin 10 = PB6 = OC1B      pin 11 = PB7 = OC1C
 ******************************************************************************/

void pwm_init() {
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;

  // Modo 5: fast PWM de 8 bits (TOP = 255)
  sbi(TCCR1A, WGM10);
  sbi(TCCR1B, WGM12);

  // Prescaler 64: 16 MHz / (64 * 256) = 976 Hz
  sbi(TCCR1B, CS11);
  sbi(TCCR1B, CS10);
}

// Sustituye a analogWrite() en los pines 9, 10 y 11. Valor de 0 (0 V) a 255 (5 V).
// En cualquier otro pin no hace nada.
void mi_analogWrite(uint8_t pin, int valor) {
  valor = constrain(valor, 0, 255);

  uint8_t bit_puerto, bit_com;
  switch (pin) {
    case 9:  OCR1A = valor; bit_puerto = PB5; bit_com = COM1A1; break;
    case 10: OCR1B = valor; bit_puerto = PB6; bit_com = COM1B1; break;
    case 11: OCR1C = valor; bit_puerto = PB7; bit_com = COM1C1; break;
    default: return;
  }

  if (valor == 0) {
    // Con OCR = 0 el fast PWM aun genera un pulso de 1 ciclo: se desconecta
    // el temporizador del pin y se deja a nivel bajo
    cbi(TCCR1A, bit_com);
    cbi(PORTB, bit_puerto);
  } else {
    sbi(TCCR1A, bit_com);  // modo no inversor
  }
  sbi(DDRB, bit_puerto);  // pin como salida
}

/******************************************************************************
 * PROGRAMA PRINCIPAL
 ******************************************************************************/

void setup() {
  Serial.begin(115200);
  adc_init();
  pwm_init();
}

void loop() {
  int lectura = mi_analogRead(PIN_POT);  // 0..1023 (10 bits)
  int brillo = lectura / 4;              // 0..255  (8 bits)
  mi_analogWrite(PIN_LED, brillo);

  Serial.print("ADC: ");
  Serial.print(lectura);
  Serial.print("  PWM: ");
  Serial.println(brillo);
  delay(100);
}
