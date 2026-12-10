#include <PID_v1.h>
#include "config.h"   // constantes
#include "lcd.h"      // librería del LCD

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
double Kp = 0.75;
double Ki = 0.3;
double Kd = 0.0;
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

// Motor
volatile unsigned int pulsovuelta = 0;  // lo incrementa la interrupción
int direccion = 1;                      // 1 = derecha, 0 = izquierda
double rampa = 0;                       // velocidad objetivo del momento (con signo)
double velocidad = 0;                   // velocidad medida (con signo)
int rpmPot = 0;                         // lo que pide el potenciómetro (con signo)
unsigned long antes = 0;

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
//  TECLADO  (como en el taller, pero sin bloquear el programa)
// ============================================================================

// Igual que LeerTeclado_filtroespera() + TecladoLibre() del taller, pero
// en vez de quedarse en un while hasta que haya tecla, hace UNA lectura
// cada vez que se llama (en cada vuelta del loop) y los contadores se
// guardan entre llamadas. Así el motor sigue funcionando mientras tanto.
//  - una tecla tiene que leerse "filtro" (100) veces seguidas para aceptarla
//  - después hay que leer "filtroLibre" (20) veces seguidas sin tecla
//    (TecladoLibre) antes de aceptar otra
// Devuelve la tecla (1..5) una sola vez por pulsación, o 0 si no hay.
int filtro = 100;
int filtroLibre = 20;
int f1 = 100, f2 = 100, f3 = 100, f4 = 100, f5 = 100;
int cuentaLibre = 20;   // > 0: esperando a que se suelte el teclado

// RepetirTecla() del taller, sin bloquear.
// En el taller era un for de "espera" lecturas con delay(1) entre ellas
// (= espera ms) que devolvía la tecla si había seguido pulsada todo el
// rato; la primera vez espera 800 y luego 200. Aquí se hace igual pero
// midiendo el tiempo con millis(), con una lectura en cada llamada.
int teclaRepe = 0;              // tecla que se está repitiendo (0 = ninguna)
int repe = 800;                 // 800 ms la primera vez, luego 200 ms
unsigned long inicioRepe = 0;   // desde cuándo se cuenta la espera

int RepetirTecla(int valor) {
  int boton = 0;
  if (teclaRepe == 1 && valor >= 0 && valor <= 73) {
    boton = 1;
  } else if (teclaRepe == 2 && valor >= 73 && valor <= 226) {
    boton = 2;
  } else if (teclaRepe == 3 && valor >= 226 && valor <= 401) {
    boton = 3;
  } else if (teclaRepe == 4 && valor >= 401 && valor <= 546) {
    boton = 4;
  } else if (teclaRepe == 5 && valor >= 546 && valor <= 890) {
    boton = 5;
  }
  if (boton != teclaRepe) {
    teclaRepe = 0;  // ya no es la misma tecla: se deja de repetir (el break del taller)
    return 0;
  }
  if (millis() - inicioRepe >= repe) {
    inicioRepe = millis();
    repe = 200;
    return teclaRepe;  // ha seguido pulsada todo el rato: se repite
  }
  return 0;
}

int LeerTeclado() {
  int valor = analogRead(PIN_TECLADO);
  int boton = 0;

  // TecladoLibre(): hacen falta 20 lecturas seguidas sin tecla
  if (cuentaLibre > 0) {
    if (valor >= 1000) {
      cuentaLibre--;
    } else {
      cuentaLibre = filtroLibre;
      if (teclaRepe != 0) {
        return RepetirTecla(valor);  // sigue pulsada: ¿toca repetir?
      }
    }
    return 0;
  }

  // LeerTeclado_filtroespera()
  if (valor >= 1000) {
    f1 = filtro;
    f2 = filtro;
    f3 = filtro;
    f4 = filtro;
    f5 = filtro;
  } else if (valor >= 0 && valor <= 73) {
    f1--;
    f2 = filtro;
    f3 = filtro;
    f4 = filtro;
    f5 = filtro;
  } else if ((valor >= 73 && valor <= 226)) {
    f2--;
    f1 = filtro;
    f3 = filtro;
    f4 = filtro;
    f5 = filtro;
  } else if ((valor >= 226 && valor <= 401)) {
    f3--;
    f2 = filtro;
    f1 = filtro;
    f4 = filtro;
    f5 = filtro;
  } else if ((valor >= 401 && valor <= 546)) {
    f4--;
    f2 = filtro;
    f3 = filtro;
    f1 = filtro;
    f5 = filtro;
  } else if ((valor >= 546 && valor <= 890)) {
    f5--;
    f2 = filtro;
    f3 = filtro;
    f4 = filtro;
    f1 = filtro;
  }
  if (f1 == 0) {
    boton = 1;
  }
  if (f2 == 0) {
    boton = 2;
  }
  if (f3 == 0) {
    boton = 3;
  }
  if (f4 == 0) {
    boton = 4;
  }
  if (f5 == 0) {
    boton = 5;
  }

  // Tecla aceptada: se reinician los filtros y se espera a que se suelte
  if (boton != 0) {
    f1 = filtro;
    f2 = filtro;
    f3 = filtro;
    f4 = filtro;
    f5 = filtro;
    cuentaLibre = filtroLibre;

    // Solo se repiten ARRIBA y ABAJO (repetir OK o IZQUIERDA haría
    // entrar y salir de los menús sin control)
    if (boton == ARRIBA || boton == ABAJO) {
      teclaRepe = boton;
    } else {
      teclaRepe = 0;
    }
    repe = 800;
    inicioRepe = millis();
  }
  return boton;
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
  if (direccion == 1) {
    velocidad = Input;
  } else {
    velocidad = -Input;
  }
}

// Centro = parado, un extremo = RPM_MAX a derechas, el otro a izquierdas
void leerPotenciometro() {
  int valor = analogRead(PIN_POT) - 512;  // -512 .. 511
  if (valor > -20 && valor < 20) {
    rpmPot = 0;  // zona muerta en el centro
  } else if (valor > 0) {
    rpmPot = map(valor, 20, 511, 0, RPM_MAX);
  } else {
    rpmPot = -map(-valor, 20, 512, 0, RPM_MAX);
  }
}

// Acerca "rampa" al objetivo poco a poco según la aceleración (1..10)
// aceleracion = 10 -> de 0 a RPM_MAX en 1 s
// aceleracion = 1  -> de 0 a RPM_MAX en 10 s
void actualizarRampa() {
  double objetivo = 0;  // parado -> decelera hasta 0
  if (motorEnMarcha) {
    if (usarPotenciometro) {
      objetivo = rpmPot;
    } else {
      objetivo = consignaRpm;
    }
  }

  // con aceleracion = 0 (tras un reset) se comporta como 1 para poder parar
  int ac = aceleracion;
  if (ac < 1) {
    ac = 1;
  }
  double incremento = RPM_MAX * ac / 100.0;  // cada 100 ms

  if (rampa < objetivo) {
    rampa += incremento;
    if (rampa > objetivo) {
      rampa = objetivo;
    }
  } else if (rampa > objetivo) {
    rampa -= incremento;
    if (rampa < objetivo) {
      rampa = objetivo;
    }
  }
}

void controlarmotor() {
  if (rampa == 0) {
    // parado: PID en manual para que no se acumule la integral
    myPID.SetMode(MANUAL);
    Output = 0;
  } else {
    // el signo de la rampa decide el sentido de giro
    if (rampa > 0) {
      direccion = 1;
    } else {
      direccion = 0;
    }
    digitalWrite(PIN_IN1, direccion);
    digitalWrite(PIN_IN2, !direccion);

    myPID.SetMode(AUTOMATIC);
    Setpoint = fabs(rampa);
    myPID.Compute();
  }
  analogWrite(PIN_ENABLE, Output);
}

// Se llama en cada vuelta del loop, pero solo hace algo cada 100 ms
void motorActualizar() {
  if (millis() - antes < 100) {
    return;
  }
  antes = millis();

  medirVelocidad();
  leerPotenciometro();
  actualizarRampa();
  controlarmotor();
}

// ===========================================================================
//  PANTALLAS
// ============================================================================

void dibujarPrincipal() {
  char s[21];
  char p[8], i[8], d[8];

  // fila 0: objetivo (consigna o posición del potenciómetro) y aceleración
  if (usarPotenciometro) {
    sprintf(s, "Pot: %5d rpm Ac:%2d", rpmPot, aceleracion);
  } else {
    sprintf(s, "Obj: %5d rpm Ac:%2d", consignaRpm, aceleracion);
  }
  linea(0, s);
  // fila 1: velocidad real medida
  sprintf(s, "Real:%5d rpm", (int)velocidad);
  linea(1, s);
  dtostrf(Kp, 4, 2, p);
  dtostrf(Ki, 4, 2, i);
  dtostrf(Kd, 4, 2, d);
  sprintf(s, "P%s I%s D%s", p, i, d);
  linea(2, s);
  if (motorEnMarcha) {
    lineaEstado("Marcha");
  } else {
    lineaEstado("Parado");
  }
}

// Fila 3 de la pantalla principal: marcha/parado + teclado/potenciómetro
void lineaEstado(const char* estado) {
  char s[21];
  if (usarPotenciometro) {
    sprintf(s, "%s  Potenc.", estado);
  } else {
    sprintf(s, "%s  Teclado", estado);
  }
  linea(3, s);
}

// Menú con '>' en la opción seleccionada.
// Hay 7 opciones y 4 filas: se enseñan 4 y se desplazan con la selección.
void dibujarMenu() {
  char s[21];
  int primera = 0;
  if (seleccion > 3) {
    primera = seleccion - 3;
  }

  for (int fila = 0; fila < 4; fila++) {
    int op = primera + fila;
    if (op == seleccion) {
      sprintf(s, ">%s", nombres[op]);
    } else {
      sprintf(s, " %s", nombres[op]);
    }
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
  if (tecla == ARRIBA) {
    valor += paso;
  }
  if (tecla == ABAJO) {
    valor -= paso;
  }
  if (tecla == DERECHA) {
    paso = paso * 10;  // 1 -> 10 -> 100 -> 1
    if (paso > 100) {
      paso = 1;
    }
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
  if (tecla == 0) {
    valor = aceleracion;
  }
  if (tecla == ARRIBA) {
    valor++;
  }
  if (tecla == ABAJO) {
    valor--;
  }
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
  if (tecla == 0) {
    motorEnMarcha = true;
  }
  if (tecla == OK || tecla == IZQUIERDA) {
    volverMenu();
    return;
  }
  linea(0, "Motor en marcha");
  if (usarPotenciometro) {
    sprintf(s, "Objetivo: potenc.");
  } else {
    sprintf(s, "Objetivo: %5d rpm", consignaRpm);
  }
  linea(1, s);
  sprintf(s, "Aceleracion: %d", aceleracion);
  linea(2, s);
  linea(3, "OK:volver");
}

void opcionParada(int tecla) {
  char s[21];
  if (tecla == 0) {
    motorEnMarcha = false;
  }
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
  if (tecla == ARRIBA) {
    k[kActual] += pasosK[pasoKIdx];
  }
  if (tecla == ABAJO) {
    k[kActual] -= pasosK[pasoKIdx];
  }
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
    if (i == kActual) {
      sprintf(s, ">%s: %s", nombresK[i], numero);
    } else {
      sprintf(s, " %s: %s", nombresK[i], numero);
    }
    linea(i, s);
  }
  dtostrf(pasosK[pasoKIdx], 1, 2, numero);
  sprintf(s, "Paso: %s", numero);
  linea(3, s);
}

// valor: 0 = teclado, 1 = potenciómetro
void opcionPotenciometro(int tecla) {
  if (tecla == 0) {
    if (usarPotenciometro) {
      valor = 1;
    } else {
      valor = 0;
    }
  }
  if (tecla == ARRIBA || tecla == ABAJO) {
    valor = 1 - valor;  // 0 <-> 1
  }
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
    if (tecla == OK) {
      volverMenu();
    }
  } else if (pantalla == MENU) {
    if (tecla == ARRIBA && seleccion > 0) {
      seleccion--;
    }
    if (tecla == ABAJO && seleccion < 6) {
      seleccion++;
    }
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
  pinMode(PIN_TECLADO, INPUT);  // teclado
  pinMode(PIN_POT, INPUT);  // potenciómetro

  // Motor
  pinMode(PIN_ENC_B, INPUT_PULLUP);  // encoder b
  pinMode(PIN_ENC_A, INPUT_PULLUP);  // encoder a
  pinMode(PIN_IN1, OUTPUT);     // IN1
  pinMode(PIN_IN2, OUTPUT);     // IN2
  pinMode(PIN_ENABLE, OUTPUT);  // enable
  digitalWrite(PIN_IN1, direccion);
  digitalWrite(PIN_IN2, !direccion);
  analogWrite(PIN_ENABLE, 0);         // arranca parado
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), contarPulso, CHANGE);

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
  int tecla = LeerTeclado();
  if (tecla != 0) {
    uiTecla(tecla);
  }

  motorActualizar();

  // la pantalla principal se repinta sola cada 250 ms (la velocidad cambia)
  static unsigned long ultimoRepintado = 0;
  if (pantalla == PRINCIPAL && millis() - ultimoRepintado >= 250) {
    ultimoRepintado = millis();
    dibujarPrincipal();
  }
}
