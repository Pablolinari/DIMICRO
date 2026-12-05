// =============================================================================
//  ui.h  -  Interfaz de usuario (display + teclado)
// -----------------------------------------------------------------------------
//  Desde fuera (practica.ino) solo se llama a:  uiInit()  y  uiActualizar().
//  El resto de funciones son internas de ui.cpp; se declaran aquí para tener
//  la lista completa a la vista.
//
//  Reglas: ui.cpp NO toca pines ni registros ni calcula el PID.
//          Solo usa lcd.h, teclado.h y las variables compartidas de config.h.
// =============================================================================
#ifndef UI_H
#define UI_H

#include "config.h"

// -----------------------------------------------------------------------------
//  Tipos
// -----------------------------------------------------------------------------

// Pantallas posibles (estados de la máquina de estados)
enum Pantalla {
  P_PRINCIPAL,      // objetivo, real, Kp/Ki/Kd, marcha/parado, teclado/pot
  P_MENU,           // lista de comandos
  P_OPCION          // dentro de una opción del menú (una pantalla por opción)
};

// Opciones del menú (comandos del enunciado)
enum OpcionMenu {
  OP_VELOCIDAD,
  OP_ACELERACION,
  OP_ARRANQUE,
  OP_PARADA,
  OP_PARAMETROS,    // Kp -> Ki -> Kd
  OP_POTENCIOMETRO, // alterna teclado / potenciómetro
  OP_RESET,
  OP_NUM_OPCIONES   // número de opciones (no es una opción)
};

// -----------------------------------------------------------------------------
//  Funciones públicas (las que llama practica.ino)
// -----------------------------------------------------------------------------
void uiInit();                  // inicializa el LCD y muestra la pantalla principal
void uiActualizar();            // llamar en cada vuelta del loop(); NUNCA bloquea
void uiForzarRepintado();       // marca que hay que redibujar la pantalla actual

// -----------------------------------------------------------------------------
//  Navegación
// -----------------------------------------------------------------------------
void uiIrA(Pantalla nueva);     // cambia de pantalla y fuerza repintado

// -----------------------------------------------------------------------------
//  Gestión de teclas (una por pantalla)
// -----------------------------------------------------------------------------
void uiTeclasPrincipal(int tecla);  // OK -> menú
void uiTeclasMenu(int tecla);       // arriba/abajo mueven, OK ejecuta, izq vuelve
void uiTeclasOpcion(int tecla);     // teclas dentro de la opción actual

// -----------------------------------------------------------------------------
//  Dibujo (una por pantalla)
// -----------------------------------------------------------------------------
void uiDibujarPrincipal();
void uiDibujarMenu();
void printMenu(byte seleccion);   // menú con la opción "seleccion" marcada
void uiDibujarOpcion();         // llama a la pantalla de la opción actual

// Una pantalla por opción del menú
void pantallaVelocidad();
void pantallaAceleracion();
void pantallaArranque();
void pantallaParada();
void pantallaParametros();
void pantallaPotenciometro();
void pantallaReset();

void uiRefrescarMedidas();      // repinta solo los datos que cambian solos
                                // (rpm real, potenciómetro) sin borrar la pantalla

// -----------------------------------------------------------------------------
//  Acciones del menú
// -----------------------------------------------------------------------------
void uiEjecutarOpcion(OpcionMenu op);   // decide qué hace cada opción del menú

// -----------------------------------------------------------------------------
//  Utilidades de dibujo
// -----------------------------------------------------------------------------
void uiImprimirLinea(byte fila, const char* texto);  // escribe y rellena con
                                                     // espacios hasta LCD_COLUMNAS
void uiFormatearFloat(float valor, byte decimales, char* buffer, byte ancho);
                                                     // envoltorio de dtostrf()
const char* uiNombreOpcion(OpcionMenu op);           // "Velocidad", "Aceleracion"...

#endif // UI_H
