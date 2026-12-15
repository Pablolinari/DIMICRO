// pruebarpm: averiguar el PPR del encoder del motor
//
// Con la reductora 34:1 el eje no se puede girar a mano, asi que lo gira el
// propio motor despacio y se para solo al contar los pulsos de una vuelta
// segun la hoja de datos (374 subidas del canal A).
//
// Como se usa:
//   1. Pon una marca en el eje de salida (un trozo de cinta) y fijate donde esta.
//   2. Abre el monitor serie a 57600 y envia 'v' (una vuelta) o 'd' (diez vueltas).
//   3. Cuando se pare, mira cuanto ha girado la marca:
//        - 1 vuelta (10 con 'd')   -> 374 subidas de A por vuelta: la hoja de
//                                      datos tiene razon y practica.ino (CHANGE)
//                                      cuenta 748 por vuelta -> dividir entre 2*PPR
//        - media vuelta (5 con 'd') -> 748 subidas por vuelta (raro)
//        - 2 vueltas (20 con 'd')   -> 187 subidas por vuelta (raro)
//      Se pasa un poco por la inercia: los contadores que se imprimen son los
//      reales, incluido lo que se ha pasado.
//
// Contadores:
//   subidas A  -> flancos de subida del canal A (= PPR de la hoja de datos)
//   cambios A  -> subida + bajada de A, lo que cuenta practica.ino (= 2 x PPR)
//   cambios B  -> lo mismo del canal B
//   cuadratura -> A y B, los dos flancos, con signo (= 4 x PPR)
//
// Comandos por serie:
//   v  -> girar 1 vuelta (374 subidas de A) y parar
//   d  -> girar 10 vueltas y parar
//   m  -> motor en marcha sin limite (para ver pulsos/segundo)
//   s  -> parar
//   +  -> subir PWM 10      -  -> bajar PWM 10
//   r  -> poner contadores a 0

// Pines (los mismos que practica/config.h)
#define PIN_IN1      A2
#define PIN_IN2      A3
#define PIN_ENABLE   9
#define PIN_ENC_A    2   // INT1
#define PIN_ENC_B    3   // INT0

#define PPR_HOJA     374   // 11 pulsos x 34 de reductora

int pwm = 80;   // despacio para que se pase poco al parar; si no arranca, sube con '+'

volatile unsigned long subidasA = 0;
volatile unsigned long cambiosA = 0;
volatile unsigned long cambiosB = 0;
volatile long posicion = 0;   // cuadratura x4, con signo
volatile byte estadoAnterior = 0;
volatile unsigned long objetivo = 0;   // 0 = sin limite
volatile bool acabado = false;
unsigned long cambiosAntes = 0;   // para calcular cambios por segundo

// Tabla de cuadratura: indice = (estado anterior << 2) | estado nuevo
const int8_t tablaQ[16] = {
   0, -1, +1,  0,
  +1,  0,  0, -1,
  -1,  0,  0, +1,
   0, +1, -1,  0
};

void frenar() {
  analogWrite(PIN_ENABLE, 255);   // IN1 = IN2 con enable activo -> freno
  digitalWrite(PIN_IN1, LOW);
  digitalWrite(PIN_IN2, LOW);
}

void girar(int valorPwm) {
  digitalWrite(PIN_IN1, HIGH);
  digitalWrite(PIN_IN2, LOW);
  analogWrite(PIN_ENABLE, valorPwm);
}

void actualizarCuadratura() {
  byte a = digitalRead(PIN_ENC_A);
  byte b = digitalRead(PIN_ENC_B);
  byte nuevo = (a << 1) | b;
  posicion += tablaQ[(estadoAnterior << 2) | nuevo];
  estadoAnterior = nuevo;
}

void isrA() {
  cambiosA++;
  if (digitalRead(PIN_ENC_A) == HIGH) {
    subidasA++;
    // paro desde la interrupcion para pasarme lo menos posible
    if (objetivo != 0 && subidasA >= objetivo) {
      frenar();
      objetivo = 0;
      acabado = true;
    }
  }
  actualizarCuadratura();
}

void isrB() {
  cambiosB++;
  actualizarCuadratura();
}

void resetContadores() {
  noInterrupts();
  subidasA = 0;
  cambiosA = 0;
  cambiosB = 0;
  posicion = 0;
  interrupts();
  cambiosAntes = 0;
}

void imprimirContadores() {
  noInterrupts();
  unsigned long sA = subidasA;
  unsigned long cA = cambiosA;
  unsigned long cB = cambiosB;
  long pos = posicion;
  interrupts();

  Serial.print(F("subidas A: "));
  Serial.print(sA);
  Serial.print(F("  cambios A: "));
  Serial.print(cA);
  Serial.print(F("  cambios B: "));
  Serial.print(cB);
  Serial.print(F("  cuadratura: "));
  Serial.print(pos);
}

void empezarVueltas(unsigned long vueltas) {
  resetContadores();
  acabado = false;
  objetivo = vueltas * PPR_HOJA;
  Serial.print(F("--- girando "));
  Serial.print(vueltas);
  Serial.print(F(" vuelta(s) = "));
  Serial.print(objetivo);
  Serial.print(F(" subidas de A, PWM "));
  Serial.print(pwm);
  Serial.println(F(" ---"));
  girar(pwm);
}

void setup() {
  Serial.begin(57600);
  while (!Serial) {}   // Leonardo: esperar a que se abra el monitor serie

  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_ENABLE, OUTPUT);
  frenar();

  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  estadoAnterior = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);

  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), isrA, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), isrB, CHANGE);

  Serial.println(F("pruebarpm: marca el eje y envia 'v' (1 vuelta) o 'd' (10 vueltas)"));
  Serial.println(F("comandos: v d m s + - r"));
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'v') {
      empezarVueltas(1);
    } else if (c == 'd') {
      empezarVueltas(10);
    } else if (c == 'm') {
      objetivo = 0;
      girar(pwm);
      Serial.println(F("--- motor en marcha ---"));
    } else if (c == 's') {
      objetivo = 0;
      frenar();
      Serial.println(F("--- motor parado ---"));
    } else if (c == '+' || c == '-') {
      pwm += (c == '+') ? 10 : -10;
      pwm = constrain(pwm, 0, 255);
      Serial.print(F("PWM = "));
      Serial.println(pwm);
    } else if (c == 'r') {
      resetContadores();
      Serial.println(F("--- contadores a 0 ---"));
    }
  }

  // al acabar las vueltas espero a que se pare del todo y saco el resultado
  if (acabado) {
    delay(500);
    acabado = false;
    Serial.print(F("PARADO -> "));
    imprimirContadores();
    Serial.println();
    Serial.println(F("Mira la marca: si ha dado las vueltas pedidas, PPR = 374 subidas de A por vuelta"));
  }

  // cada 500 ms imprimo los contadores y los cambios de A por segundo
  static unsigned long antes = 0;
  unsigned long ahora = millis();
  if (ahora - antes >= 500) {
    noInterrupts();
    unsigned long cA = cambiosA;
    interrupts();
    float cambiosPorSeg = (cA - cambiosAntes) * 1000.0 / (ahora - antes);
    cambiosAntes = cA;
    antes = ahora;

    imprimirContadores();
    Serial.print(F("  cambios A/s: "));
    Serial.println(cambiosPorSeg);
  }
}
