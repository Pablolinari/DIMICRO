#include <PID_v1.h>

#define sbi(port, bit) (port) |= (1 << (bit))   // setbit
#define cbi(port, bit) (port) &= ~(1 << (bit))  // clearbit

// ============================================================================
//  CONSTANTES
// ============================================================================

// Teclas (TODO: comprobar cuál es cuál en la placa)
#define ARRIBA    1
#define ABAJO     2
#define IZQUIERDA 3
#define DERECHA   4
#define OK        5

// Motor
#define RPM_MAX   200       // TODO: medir las rpm máximas reales del motor
const double PPR = 823.1;   // pulsos por vuelta del encoder

// Pantallas
#define PRINCIPAL 0
#define MENU      1
#define OPCION    2

// ============================================================================
//  VARIABLES
// ============================================================================

// Lo que se cambia desde el menú
int consignaRpm = 0;            // velocidad objetivo (rpm)
int aceleracion = 0;            // 1 .. 10 (0 = sin configurar, tras reset)
bool motorEnMarcha = false;
bool usarPotenciometro = false;

// PID (igual que en el taller)
double Setpoint, Input, Output;
double Kp = 0.0;
double Ki = 0.0;
double Kd = 0.0;
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

// Motor
volatile unsigned int pulsovuelta = 0;  // lo incrementa la interrupción
int direccion = 1;                      // 1 = derecha, 0 = izquierda
double rampa = 0;                       // velocidad objetivo del momento (con signo)
double velocidad = 0;                   // velocidad medida (con signo)
int rpmPot = 0;                         // lo que pide el potenciómetro (con signo)
unsigned long antes = 0;

// LCD
byte estadoDisplay = 0x0C;  // 0000 1 D C B --> Display on/off control

// Interfaz
int pantalla = PRINCIPAL;
int seleccion = 0;          // opción marcada en el menú (0 .. 6)
const char* nombres[7] = {
  "Velocidad", "Aceleracion", "Arranque", "Parada",
  "Parametros PID", "Potenciometro", "Reset"
};

// Copias de los valores mientras se editan (se guardan al pulsar OK)
int valor;
int paso;
float k[3];
int kActual;
int pasoKIdx;                   // índice en pasosK
const float pasosK[4] = { 0.01, 0.1, 1, 10 };

// ============================================================================
//  LCD  (igual que en el tercer taller del display)
// ============================================================================

void setIO(bool salida) {
  if (salida) {
    // solo los pines de datos
    sbi(DDRE, DDE6);  //p7
    sbi(DDRD, DDD7);  //p6
    sbi(DDRC, DDC6);  //p5
    sbi(DDRD, DDD4);  //p4
    sbi(DDRD, DDD0);  //p3
    sbi(DDRD, DDD1);  //p2
    sbi(DDRD, DDD3);  //p1
    sbi(DDRD, DDD2);  //p0
  } else {
    cbi(DDRE, DDE6);  //p7
    cbi(DDRD, DDD7);  //p6
    cbi(DDRC, DDC6);  //p5
    cbi(DDRD, DDD4);  //p4
    cbi(DDRD, DDD0);  //p3
    cbi(DDRD, DDD1);  //p2
    cbi(DDRD, DDD3);  //p1
    cbi(DDRD, DDD2);  //p0
  }
}

// Carga el código de bits en D7-D0
void cargarDatos(byte valor) {
  if (bitRead(valor, 7) == 0) cbi(PORTD, PORTD2); else sbi(PORTD, PORTD2);
  if (bitRead(valor, 6) == 0) cbi(PORTD, PORTD3); else sbi(PORTD, PORTD3);
  if (bitRead(valor, 5) == 0) cbi(PORTD, PORTD1); else sbi(PORTD, PORTD1);
  if (bitRead(valor, 4) == 0) cbi(PORTD, PORTD0); else sbi(PORTD, PORTD0);
  if (bitRead(valor, 3) == 0) cbi(PORTD, PORTD4); else sbi(PORTD, PORTD4);
  if (bitRead(valor, 2) == 0) cbi(PORTC, PORTC6); else sbi(PORTC, PORTC6);
  if (bitRead(valor, 1) == 0) cbi(PORTD, PORTD7); else sbi(PORTD, PORTD7);
  if (bitRead(valor, 0) == 0) cbi(PORTE, PORTE6); else sbi(PORTE, PORTE6);
}

// Escribe un caracter por pantalla
void write(byte valor) {
  isBusy();
  sbi(PORTB, PORTB6);  // RS = 1
  cbi(PORTB, PORTB5);  // R/W = 0
  cargarDatos(valor);
  sbi(PORTB, PORTB4);  // E = 1
  delayMicroseconds(1);
  cbi(PORTB, PORTB4);  // E = 0
  delayMicroseconds(37);
}

// Imprime por pantalla un String
void printDisp(const char* frase) {
  int i = 0;
  while (frase[i] != '\0') {
    write(frase[i]);
    i++;
  }
}

void comando(byte valor, int timeout) {
  cbi(PORTB, PORTB6);  // RS = 0
  cbi(PORTB, PORTB5);  // R/W = 0
  cargarDatos(valor);
  sbi(PORTB, PORTB4);  // E = 1
  delayMicroseconds(1);
  cbi(PORTB, PORTB4);  // E = 0
  delayMicroseconds(timeout);
}

void comando(byte valor) {
  isBusy();
  cbi(PORTB, PORTB6);  // RS = 0
  cbi(PORTB, PORTB5);  // R/W = 0
  cargarDatos(valor);
  sbi(PORTB, PORTB4);  // E = 1
  delayMicroseconds(1);
  cbi(PORTB, PORTB4);  // E = 0
}

void clear() {
  comando(0x01);
}

void setCursor(byte columna, byte fila) {
  // direcciones de inicio de cada fila
  const byte filas[4] = { 0x00, 0x40, 0x14, 0x54 };
  if (fila >= 4) return;
  comando(0x80 | (filas[fila] + columna));
}

void noCursor() {
  cbi(estadoDisplay, 1);
  comando(estadoDisplay);
}

void noBlink() {
  cbi(estadoDisplay, 0);
  comando(estadoDisplay);
}

void display() {
  sbi(estadoDisplay, 2);
  comando(estadoDisplay);
}

void noDisplay() {
  cbi(estadoDisplay, 2);
  comando(estadoDisplay);
}

void setmode() {
  delay(16);
  // modo de 8 bits
  comando(0x30, 4103);
  comando(0x30, 100);
  comando(0x30, 100);
  comando(0x38, 40);
  comando(0x38, 40);
  noDisplay();
  clear();
  comando(0x6);
}

void reset() {
  sbi(DDRB, DDB6);  // RS
  sbi(DDRB, DDB5);  // RW
  sbi(DDRB, DDB4);  // E
  setIO(true);
  setmode();
  display();
  noCursor();
  noBlink();
}

void isBusy() {
  setIO(false);
  cbi(PORTB, PORTB6);  // RS
  sbi(PORTB, PORTB5);  // RW
  sbi(PORTB, PORTB4);  // E
  delayMicroseconds(1);
  // espera a que el LCD acabe, pero como mucho 5 ms para no colgar el programa
  unsigned long t0 = micros();
  while ((PIND & (1 << PIND2)) != 0 && micros() - t0 < 5000) {}
  cbi(PORTB, PORTB6);  // RS
  cbi(PORTB, PORTB4);  // E
  cbi(PORTB, PORTB5);  // RW
  setIO(true);
}

// Escribe el texto en la fila y rellena con espacios hasta el final
// (así se borra lo que hubiera antes sin usar clear y sin parpadeo)
void linea(byte fila, const char* texto) {
  setCursor(0, fila);
  printDisp(texto);
  for (int i = strlen(texto); i < 20; i++) {
    write(' ');
  }
}

// ============================================================================
//  TECLADO  (como en el taller, pero sin bloquear el programa)
// ============================================================================

// Convierte la lectura analógica en el número de tecla (0 = ninguna)
int LeerTeclado() {
  int valor = analogRead(A0);
  if (valor <= 73) return 1;
  else if (valor <= 226) return 2;
  else if (valor <= 401) return 3;
  else if (valor <= 546) return 4;
  else if (valor <= 890) return 5;
  return 0;
}

int teclaAnterior = 0;
int cuenta = 0;
bool esperandoLibre = false;

// Devuelve la tecla una sola vez por pulsación, o 0 si no hay.
// Hace una lectura en cada vuelta del loop:
//  - la tecla tiene que leerse 100 veces seguidas igual para aceptarla
//  - después hay que leer 20 veces seguidas "libre" antes de aceptar otra
int leerTecla() {
  int tecla = LeerTeclado();

  if (esperandoLibre) {
    if (tecla == 0) {
      cuenta--;
      if (cuenta == 0) {
        esperandoLibre = false;
        teclaAnterior = 0;
      }
    } else {
      cuenta = 20;
    }
    return 0;
  }

  if (tecla == 0 || tecla != teclaAnterior) {
    teclaAnterior = tecla;
    cuenta = 100;
    return 0;
  }

  cuenta--;
  if (cuenta == 0) {
    esperandoLibre = true;
    cuenta = 20;
    return tecla;
  }
  return 0;
}

// ============================================================================
//  MOTOR  (como en el taller del PID)
// ============================================================================

void contarPulso() {
  pulsovuelta++;
}

// Pulsos en 100 ms -> rpm
void medirVelocidad() {
  noInterrupts();
  unsigned int pulsos = pulsovuelta;
  pulsovuelta = 0;
  interrupts();

  Input = (600.0 * pulsos) / PPR;
  if (direccion == 1) velocidad = Input;
  else velocidad = -Input;
}

// Centro = parado, un extremo = RPM_MAX a derechas, el otro a izquierdas
void leerPotenciometro() {
  int valor = analogRead(A1) - 512;  // -512 .. 511
  if (valor > -20 && valor < 20) rpmPot = 0;  // zona muerta en el centro
  else if (valor > 0) rpmPot = map(valor, 20, 511, 0, RPM_MAX);
  else rpmPot = -map(-valor, 20, 512, 0, RPM_MAX);
}

// Acerca "rampa" al objetivo poco a poco según la aceleración (1..10)
// aceleracion = 10 -> de 0 a RPM_MAX en 1 s
// aceleracion = 1  -> de 0 a RPM_MAX en 10 s
void actualizarRampa() {
  double objetivo = 0;  // parado -> decelera hasta 0
  if (motorEnMarcha) {
    if (usarPotenciometro) objetivo = rpmPot;
    else objetivo = consignaRpm;
  }

  // con aceleracion = 0 (tras un reset) se comporta como 1 para poder parar
  int ac = aceleracion;
  if (ac < 1) ac = 1;
  double incremento = RPM_MAX * ac / 100.0;  // cada 100 ms

  if (rampa < objetivo) {
    rampa += incremento;
    if (rampa > objetivo) rampa = objetivo;
  } else if (rampa > objetivo) {
    rampa -= incremento;
    if (rampa < objetivo) rampa = objetivo;
  }
}

void controlarmotor() {
  if (rampa == 0) {
    // parado: PID en manual para que no se acumule la integral
    myPID.SetMode(MANUAL);
    Output = 0;
  } else {
    // el signo de la rampa decide el sentido de giro
    if (rampa > 0) direccion = 1;
    else direccion = 0;
    digitalWrite(3, direccion);
    digitalWrite(5, !direccion);

    myPID.SetMode(AUTOMATIC);
    Setpoint = fabs(rampa);
    myPID.Compute();
  }
  analogWrite(6, Output);
}

// Se llama en cada vuelta del loop, pero solo hace algo cada 100 ms
void motorActualizar() {
  if (millis() - antes < 100) return;
  antes = millis();

  medirVelocidad();
  leerPotenciometro();
  actualizarRampa();
  controlarmotor();
}

// ============================================================================
//  PANTALLAS
// ============================================================================

void dibujarPrincipal() {
  char s[21];
  char p[8], i[8], d[8];

  // fila 0: objetivo (consigna o posición del potenciómetro) y aceleración
  if (usarPotenciometro) sprintf(s, "Pot: %5d rpm Ac:%2d", rpmPot, aceleracion);
  else sprintf(s, "Obj: %5d rpm Ac:%2d", consignaRpm, aceleracion);
  linea(0, s);
  // fila 1: velocidad real medida
  sprintf(s, "Real:%5d rpm", (int)velocidad);
  linea(1, s);
  dtostrf(Kp, 4, 2, p);
  dtostrf(Ki, 4, 2, i);
  dtostrf(Kd, 4, 2, d);
  sprintf(s, "P%s I%s D%s", p, i, d);
  linea(2, s);
  if (motorEnMarcha) lineaEstado("Marcha");
  else lineaEstado("Parado");
}

// Fila 3 de la pantalla principal: marcha/parado + teclado/potenciómetro
void lineaEstado(const char* estado) {
  char s[21];
  if (usarPotenciometro) sprintf(s, "%s  Potenc.", estado);
  else sprintf(s, "%s  Teclado", estado);
  linea(3, s);
}

// Menú con '>' en la opción seleccionada.
// Hay 7 opciones y 4 filas: se enseñan 4 y se desplazan con la selección.
void dibujarMenu() {
  char s[21];
  int primera = 0;
  if (seleccion > 3) primera = seleccion - 3;

  for (int fila = 0; fila < 4; fila++) {
    int op = primera + fila;
    if (op == seleccion) sprintf(s, ">%s", nombres[op]);
    else sprintf(s, " %s", nombres[op]);
    linea(fila, s);
  }
}

void volverMenu() {
  pantalla = MENU;
  dibujarMenu();
}

// ---------------------------------------------------------------------------
//  Una función por opción del menú.
//  tecla == 0 significa "acabas de entrar": se copian los valores.
//  Luego se miran las teclas y se repinta la pantalla.
// ---------------------------------------------------------------------------

void opcionVelocidad(int tecla) {
  char s[21];
  if (tecla == 0) {
    valor = consignaRpm;
    paso = 1;
  }
  if (tecla == ARRIBA) valor += paso;
  if (tecla == ABAJO) valor -= paso;
  if (tecla == DERECHA) {
    paso = paso * 10;  // 1 -> 10 -> 100 -> 1
    if (paso > 100) paso = 1;
  }
  if (tecla == OK) {
    consignaRpm = valor;
    volverMenu();
    return;
  }
  if (tecla == IZQUIERDA) {
    volverMenu();
    return;
  }
  valor = constrain(valor, 0, RPM_MAX);

  linea(0, "Velocidad");
  sprintf(s, "  > %5d rpm", valor);
  linea(1, s);
  sprintf(s, "Paso: %d", paso);
  linea(2, s);
  linea(3, "OK:guardar IZQ:salir");
}

void opcionAceleracion(int tecla) {
  char s[21];
  if (tecla == 0) valor = aceleracion;
  if (tecla == ARRIBA) valor++;
  if (tecla == ABAJO) valor--;
  if (tecla == OK) {
    aceleracion = valor;
    volverMenu();
    return;
  }
  if (tecla == IZQUIERDA) {
    volverMenu();
    return;
  }
  valor = constrain(valor, 1, 10);

  linea(0, "Aceleracion");
  sprintf(s, "  > %2d", valor);
  linea(1, s);
  linea(2, "(de 1 a 10)");
  linea(3, "OK:guardar IZQ:salir");
}

void opcionArranque(int tecla) {
  char s[21];
  if (tecla == 0) motorEnMarcha = true;
  if (tecla == OK || tecla == IZQUIERDA) {
    volverMenu();
    return;
  }
  linea(0, "Motor en marcha");
  if (usarPotenciometro) sprintf(s, "Objetivo: potenc.");
  else sprintf(s, "Objetivo: %5d rpm", consignaRpm);
  linea(1, s);
  sprintf(s, "Aceleracion: %d", aceleracion);
  linea(2, s);
  linea(3, "OK:volver");
}

void opcionParada(int tecla) {
  char s[21];
  if (tecla == 0) motorEnMarcha = false;
  if (tecla == OK || tecla == IZQUIERDA) {
    volverMenu();
    return;
  }
  linea(0, "Deteniendo motor");
  linea(1, "");
  sprintf(s, "Aceleracion: %d", aceleracion);
  linea(2, s);
  linea(3, "OK:volver");
}

// OK pasa de Kp a Ki a Kd; en Kd guarda las tres
void opcionParametros(int tecla) {
  const char* nombresK[3] = { "Kp", "Ki", "Kd" };
  char s[21];
  char numero[10];

  if (tecla == 0) {
    k[0] = Kp;
    k[1] = Ki;
    k[2] = Kd;
    kActual = 0;
    pasoKIdx = 0;
  }
  if (tecla == ARRIBA) k[kActual] += pasosK[pasoKIdx];
  if (tecla == ABAJO) k[kActual] -= pasosK[pasoKIdx];
  if (tecla == DERECHA) {
    pasoKIdx = (pasoKIdx + 1) % 4;  // 0.01 -> 0.1 -> 1 -> 10 -> 0.01
  }
  if (tecla == OK) {
    if (kActual < 2) {
      kActual++;
    } else {
      Kp = k[0];
      Ki = k[1];
      Kd = k[2];
      myPID.SetTunings(Kp, Ki, Kd);
      volverMenu();
      return;
    }
  }
  if (tecla == IZQUIERDA) {
    volverMenu();
    return;
  }
  k[kActual] = constrain(k[kActual], 0, 99.99);

  for (int i = 0; i < 3; i++) {
    dtostrf(k[i], 6, 2, numero);
    if (i == kActual) sprintf(s, ">%s: %s", nombresK[i], numero);
    else sprintf(s, " %s: %s", nombresK[i], numero);
    linea(i, s);
  }
  dtostrf(pasosK[pasoKIdx], 1, 2, numero);
  sprintf(s, "Paso: %s", numero);
  linea(3, s);
}

// valor: 0 = teclado, 1 = potenciómetro
void opcionPotenciometro(int tecla) {
  if (tecla == 0) {
    if (usarPotenciometro) valor = 1;
    else valor = 0;
  }
  if (tecla == ARRIBA || tecla == ABAJO) valor = 1 - valor;  // 0 <-> 1
  if (tecla == OK) {
    usarPotenciometro = (valor == 1);
    volverMenu();
    return;
  }
  if (tecla == IZQUIERDA) {
    volverMenu();
    return;
  }
  linea(0, "Control velocidad");
  if (valor == 0) {
    linea(1, ">Teclado");
    linea(2, " Potenciometro");
  } else {
    linea(1, " Teclado");
    linea(2, ">Potenciometro");
  }
  linea(3, "OK:guardar IZQ:salir");
}

void opcionReset(int tecla) {
  if (tecla == OK) {
    consignaRpm = 0;
    aceleracion = 0;
    motorEnMarcha = false;
    rampa = 0;  // parada inmediata: con Kp=Ki=Kd=0 el PID no frenaría el motor
    usarPotenciometro = false;
    Kp = 0;
    Ki = 0;
    Kd = 0;
    myPID.SetTunings(Kp, Ki, Kd);
    volverMenu();
    return;
  }
  if (tecla == IZQUIERDA) {
    volverMenu();
    return;
  }
  linea(0, "Reset");
  linea(1, "Poner todo a cero?");
  linea(2, "");
  linea(3, "OK:si   IZQ:no");
}

// Llama a la función de la opción que está seleccionada
void opcion(int tecla) {
  switch (seleccion) {
    case 0: opcionVelocidad(tecla); break;
    case 1: opcionAceleracion(tecla); break;
    case 2: opcionArranque(tecla); break;
    case 3: opcionParada(tecla); break;
    case 4: opcionParametros(tecla); break;
    case 5: opcionPotenciometro(tecla); break;
    case 6: opcionReset(tecla); break;
  }
}

// Qué hace cada tecla según la pantalla en la que estamos
void uiTecla(int tecla) {
  if (pantalla == PRINCIPAL) {
    if (tecla == OK) volverMenu();
  } else if (pantalla == MENU) {
    if (tecla == ARRIBA && seleccion > 0) seleccion--;
    if (tecla == ABAJO && seleccion < 6) seleccion++;
    if (tecla == OK) {
      pantalla = OPCION;
      opcion(0);  // 0 = acabas de entrar
      return;
    }
    if (tecla == IZQUIERDA) {
      pantalla = PRINCIPAL;
      dibujarPrincipal();
      return;
    }
    dibujarMenu();
  } else {
    opcion(tecla);
  }
}

// ============================================================================
//  SETUP Y LOOP
// ============================================================================

void setup() {
  Serial.begin(57600);

  // LCD y teclado
  reset();
  pinMode(A0, INPUT);  // teclado
  pinMode(A1, INPUT);  // potenciómetro

  // Motor
  pinMode(1, INPUT_PULLUP);  // encoder b
  pinMode(2, INPUT_PULLUP);  // encoder a
  pinMode(3, OUTPUT);        // IN1
  pinMode(5, OUTPUT);        // IN2
  pinMode(6, OUTPUT);        // enable
  digitalWrite(3, direccion);
  digitalWrite(5, !direccion);
  analogWrite(6, 0);         // arranca parado
  attachInterrupt(digitalPinToInterrupt(2), contarPulso, CHANGE);

  // PID
  Setpoint = 0;
  Input = 0;
  Output = 0;
  myPID.SetOutputLimits(0, 255);
  myPID.SetSampleTime(90);   // algo menos de 100 ms para que Compute() no se salte ninguna vuelta

  clear();
  dibujarPrincipal();
}

void loop() {
  int tecla = leerTecla();
  if (tecla != 0) uiTecla(tecla);

  motorActualizar();

  // la pantalla principal se repinta sola cada 250 ms (la velocidad cambia)
  static unsigned long ultimoRepintado = 0;
  if (pantalla == PRINCIPAL && millis() - ultimoRepintado >= 250) {
    ultimoRepintado = millis();
    dibujarPrincipal();
  }
}
