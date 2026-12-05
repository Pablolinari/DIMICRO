#include "ui.h"
#include "lcd.h"

// Textos del menú, en el mismo orden que el enum OpcionMenu.
static const char* const textosMenu[OP_NUM_OPCIONES] = {
  "Velocidad",
  "Aceleracion",
  "Arranque",
  "Parada",
  "Parametros PID",
  "Potenciometro",
  "Reset"
};

// Escribe el texto en la fila indicada y rellena con espacios hasta el final,
// así se borra lo que hubiera antes sin usar clear().
void uiImprimirLinea(byte fila, const char* texto) {
  setCursor(0, fila);
  printDisp(texto);
  for (byte col = strlen(texto); col < LCD_COLUMNAS; col++) {
    write(' ');
  }
}
// Convierte un float a texto con 'decimales' decimales (dtostrf de avr-libc)
void uiFormatearFloat(float valor, byte decimales, char* buffer, byte ancho) {
  dtostrf(valor, ancho, decimales, buffer);
}
// Imprime el menú en el LCD marcando con '>' la opción seleccionada.
// Como hay más opciones (7) que filas (4), se muestra una "ventana"
// de LCD_FILAS opciones que se desplaza para que la seleccionada
// siempre esté visible.
//   seleccion --> índice de la opción marcada (0 .. OP_NUM_OPCIONES-1)
void printMenu(byte seleccion) {
  if (seleccion >= OP_NUM_OPCIONES) seleccion = OP_NUM_OPCIONES - 1;

  // Primera opción visible: mientras la selección quepa en la
  // primera página no se desplaza; después la selección va en la última fila.
  byte primera = 0;
  if (seleccion >= LCD_FILAS) primera = seleccion - (LCD_FILAS - 1);

  for (byte fila = 0; fila < LCD_FILAS; fila++) {
    byte op = primera + fila;

    // Columna 0: '>' en la opción seleccionada
    char marca;
    if (op == seleccion) {
      marca = '>';
    } else {
      marca = ' ';
    }
    const char* texto;
    if (op < OP_NUM_OPCIONES) {
      texto = textosMenu[op];
    } else {
      texto = "";
    }

    // Columna 19: flechas si hay más opciones por arriba/abajo
    char flecha = ' ';
    if (fila == 0 && primera > 0) {
      flecha = '^';
    } else if (fila == LCD_FILAS - 1 && primera + LCD_FILAS < OP_NUM_OPCIONES) {
      flecha = 'v';
    }

    // marca + texto rellenado con espacios hasta la columna 18 + flecha
    char linea[LCD_COLUMNAS + 1];
    snprintf(linea, sizeof(linea), "%c%-*s%c", marca, LCD_COLUMNAS - 2, texto, flecha);
    uiImprimirLinea(fila, linea);
  }
}

// =============================================================================
//  Estado de la interfaz
// =============================================================================
static Pantalla pantallaActual = P_MENU;
static byte seleccionMenu = 0;
static OpcionMenu opcionActual;     // opción del menú que se está mostrando

// Copias de los valores mientras se editan (no se guardan hasta pulsar OK)
static int valorEditado;            // velocidad, aceleración o modo (0/1)
static int pasoEntero;              // paso de la velocidad: 1, 10, 100
static float kEditadas[3];          // Kp, Ki, Kd
static byte kActual;                // 0 = Kp, 1 = Ki, 2 = Kd
static float pasoK;                 // paso de Kp/Ki/Kd: 0.01, 0.1, 1, 10

// =============================================================================
//  Una función por pantalla (una por opción del menú)
// =============================================================================

void pantallaVelocidad() {
  char linea[LCD_COLUMNAS + 1];
  uiImprimirLinea(0, "Velocidad");
  snprintf(linea, sizeof(linea), "  > %5d rpm", valorEditado);
  uiImprimirLinea(1, linea);
  snprintf(linea, sizeof(linea), "Paso: %d", pasoEntero);
  uiImprimirLinea(2, linea);
  uiImprimirLinea(3, "OK:guardar IZQ:salir");
}
void pantallaAceleracion() {
  char linea[LCD_COLUMNAS + 1];
  uiImprimirLinea(0, "Aceleracion");
  snprintf(linea, sizeof(linea), "  > %2d", valorEditado);
  uiImprimirLinea(1, linea);
  uiImprimirLinea(2, "(de 1 a 10)");
  uiImprimirLinea(3, "OK:guardar IZQ:salir");
}

void pantallaArranque() {
  char linea[LCD_COLUMNAS + 1];
  uiImprimirLinea(0, "Motor en marcha");
  snprintf(linea, sizeof(linea), "Objetivo: %5d rpm", consignaRpm);
  uiImprimirLinea(1, linea);
  snprintf(linea, sizeof(linea), "Aceleracion: %d", aceleracion);
  uiImprimirLinea(2, linea);
  uiImprimirLinea(3, "OK:volver");
}

void pantallaParada() {
  char linea[LCD_COLUMNAS + 1];
  uiImprimirLinea(0, "Deteniendo motor");
  uiImprimirLinea(1, "");
  snprintf(linea, sizeof(linea), "Aceleracion: %d", aceleracion);
  uiImprimirLinea(2, linea);
  uiImprimirLinea(3, "OK:volver");
}

void pantallaParametros() {
  const char* nombres[3] = { "Kp", "Ki", "Kd" };
  char numero[12];
  char linea[LCD_COLUMNAS + 1];

  for (byte i = 0; i < 3; i++) {
    uiFormatearFloat(kEditadas[i], 2, numero, 8);
    char marca;
    if (i == kActual) {
      marca = '>';
    } else {
      marca = ' ';
    }
    snprintf(linea, sizeof(linea), "%c%s:%s", marca, nombres[i], numero);
    uiImprimirLinea(i, linea);
  }
  uiFormatearFloat(pasoK, 2, numero, 1);
  snprintf(linea, sizeof(linea), "Paso: %s", numero);
  uiImprimirLinea(3, linea);
}

//preguntar que hay que hacer aqui 
void pantallaPotenciometro() {
  uiImprimirLinea(0, "Control velocidad");
  if (valorEditado == 0) {
    uiImprimirLinea(1, ">Teclado");
  } else {
    uiImprimirLinea(1, " Teclado");
  }
  if (valorEditado == 1) {
    uiImprimirLinea(2, ">Potenciometro");
  } else {
    uiImprimirLinea(2, " Potenciometro");
  }
  uiImprimirLinea(3, "OK:guardar IZQ:salir");
}

//  Reset
//  Poner todo a cero?
//
//  OK:si   IZQ:no
void pantallaReset() {
  uiImprimirLinea(0, "Reset");
  uiImprimirLinea(1, "Poner todo a cero?");
  uiImprimirLinea(2, "");
  uiImprimirLinea(3, "OK:si   IZQ:no");
}

// Dibuja la pantalla de la opción actual
void uiDibujarOpcion() {
  switch (opcionActual) {
    case OP_VELOCIDAD:     pantallaVelocidad();     break;
    case OP_ACELERACION:   pantallaAceleracion();   break;
    case OP_ARRANQUE:      pantallaArranque();      break;
    case OP_PARADA:        pantallaParada();        break;
    case OP_PARAMETROS:    pantallaParametros();    break;
    case OP_POTENCIOMETRO: pantallaPotenciometro(); break;
    case OP_RESET:         pantallaReset();         break;
    default: break;
  }
}

// =============================================================================
//  Entrar en una opción (OK en el menú)
// =============================================================================
void uiEjecutarOpcion(OpcionMenu op) {
  opcionActual = op;
  switch (op) {
    case OP_VELOCIDAD:
      valorEditado = consignaRpm;
      pasoEntero = 1;
      break;
    case OP_ACELERACION:
      valorEditado = aceleracion;
      break;
    case OP_ARRANQUE:
      motorEnMarcha = true;           // arranca al entrar
      break;
    case OP_PARADA:
      motorEnMarcha = false;          // para al entrar
      break;
    case OP_PARAMETROS:
      kEditadas[0] = kp;
      kEditadas[1] = ki;
      kEditadas[2] = kd;
      kActual = 0;
      pasoK = 0.01;
      break;
    case OP_POTENCIOMETRO:
      if (usarPotenciometro) {
        valorEditado = 1;
      } else {
        valorEditado = 0;
      }
      break;
    case OP_RESET:
      break;
    default:
      break;
  }
  uiIrA(P_OPCION);
}

// =============================================================================
//  Teclas dentro de una opción
// =============================================================================
static int limitar(int valor, int minimo, int maximo) {
  if (valor < minimo) return minimo;
  if (valor > maximo) return maximo;
  return valor;
}

void uiTeclasOpcion(int tecla) {
  switch (opcionActual) {

    case OP_VELOCIDAD:
      if (tecla == TECLA_ARRIBA) {
        valorEditado = limitar(valorEditado + pasoEntero, RPM_MIN, RPM_MAX);
      } else if (tecla == TECLA_ABAJO) {
        valorEditado = limitar(valorEditado - pasoEntero, RPM_MIN, RPM_MAX);
      } else if (tecla == TECLA_DERECHA) {
        pasoEntero *= 10;                                  // 1 -> 10 -> 100 -> 1
        if (pasoEntero > 100 || pasoEntero > RPM_MAX - RPM_MIN) pasoEntero = 1;
      } else if (tecla == TECLA_OK) {
        consignaRpm = valorEditado;
        uiIrA(P_MENU);
        return;
      } else if (tecla == TECLA_IZQUIERDA) {
        uiIrA(P_MENU);
        return;
      }
      break;

    case OP_ACELERACION:
      if (tecla == TECLA_ARRIBA) {
        valorEditado = limitar(valorEditado + 1, 1, 10);
      } else if (tecla == TECLA_ABAJO) {
        valorEditado = limitar(valorEditado - 1, 1, 10);
      } else if (tecla == TECLA_OK) {
        aceleracion = valorEditado;
        uiIrA(P_MENU);
        return;
      } else if (tecla == TECLA_IZQUIERDA) {
        uiIrA(P_MENU);
        return;
      }
      break;

    case OP_ARRANQUE:
    case OP_PARADA:
      if (tecla == TECLA_OK || tecla == TECLA_IZQUIERDA) {
        uiIrA(P_MENU);
        return;
      }
      break;

    case OP_PARAMETROS:
      if (tecla == TECLA_ARRIBA) {
        kEditadas[kActual] += pasoK;
        if (kEditadas[kActual] > 100) kEditadas[kActual] = 100;
      } else if (tecla == TECLA_ABAJO) {
        kEditadas[kActual] -= pasoK;
        if (kEditadas[kActual] < 0) kEditadas[kActual] = 0;
      } else if (tecla == TECLA_DERECHA) {
        pasoK *= 10;                                       // 0.01 -> 0.1 -> 1 -> 10
        if (pasoK > 10) pasoK = 0.01;
      } else if (tecla == TECLA_OK) {
        if (kActual < 2) {
          kActual++;                                       // Kp -> Ki -> Kd
        } else {
          kp = kEditadas[0];                               // guarda las tres
          ki = kEditadas[1];
          kd = kEditadas[2];
          uiIrA(P_MENU);
          return;
        }
      } else if (tecla == TECLA_IZQUIERDA) {
        uiIrA(P_MENU);
        return;
      }
      break;

    case OP_POTENCIOMETRO:
      if (tecla == TECLA_ARRIBA || tecla == TECLA_ABAJO) {
        valorEditado = 1 - valorEditado;                   // alterna 0 <-> 1
      } else if (tecla == TECLA_OK) {
        usarPotenciometro = (valorEditado == 1);
        uiIrA(P_MENU);
        return;
      } else if (tecla == TECLA_IZQUIERDA) {
        uiIrA(P_MENU);
        return;
      }
      break;

    case OP_RESET:
      if (tecla == TECLA_OK) {
        consignaRpm = 0;
        aceleracion = 1;              // el rango es 1..10, no puede ser 0
        kp = 0;
        ki = 0;
        kd = 0;
        motorEnMarcha = false;
        usarPotenciometro = false;
        uiIrA(P_MENU);
        return;
      } else if (tecla == TECLA_IZQUIERDA) {
        uiIrA(P_MENU);
        return;
      }
      break;

    default:
      break;
  }
  uiDibujarOpcion();    // repinta con el valor nuevo
}

// =============================================================================
//  Navegación
// =============================================================================
void uiDibujarMenu() {
  printMenu(seleccionMenu);
}

// Cambia de pantalla y la dibuja
void uiIrA(Pantalla nueva) {
  pantallaActual = nueva;
  switch (nueva) {
    case P_MENU:      uiDibujarMenu();   break;
    case P_OPCION:    uiDibujarOpcion(); break;
    case P_PRINCIPAL: /* TODO: uiDibujarPrincipal() */ break;
  }
}
