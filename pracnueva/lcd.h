#ifndef LCD_H
#define LCD_H

#include <Arduino.h>
#include "config.h"

// Estado del registro Display on/off control: 0000 1 D C B
byte estadoDisplay = 0x0C;

// ============================================================================
//  LCD  (igual que en el tercer taller del display)
// ============================================================================

void setIO(bool salida) {
  if (salida) {
    // solo los pines de datos
    sbi(LCD_D0_DDR, LCD_D0_BIT);
    sbi(LCD_D1_DDR, LCD_D1_BIT);
    sbi(LCD_D2_DDR, LCD_D2_BIT);
    sbi(LCD_D3_DDR, LCD_D3_BIT);
    sbi(LCD_D4_DDR, LCD_D4_BIT);
    sbi(LCD_D5_DDR, LCD_D5_BIT);
    sbi(LCD_D6_DDR, LCD_D6_BIT);
    sbi(LCD_D7_DDR, LCD_D7_BIT);
  } else {
    cbi(LCD_D0_DDR, LCD_D0_BIT);
    cbi(LCD_D1_DDR, LCD_D1_BIT);
    cbi(LCD_D2_DDR, LCD_D2_BIT);
    cbi(LCD_D3_DDR, LCD_D3_BIT);
    cbi(LCD_D4_DDR, LCD_D4_BIT);
    cbi(LCD_D5_DDR, LCD_D5_BIT);
    cbi(LCD_D6_DDR, LCD_D6_BIT);
    cbi(LCD_D7_DDR, LCD_D7_BIT);
  }
}

// Carga el código de bits en D7-D0
void cargarDatos(byte valor) {
  if (bitRead(valor, 7) == 0) {
    cbi(LCD_D7_PORT, LCD_D7_BIT);
  } else {
    sbi(LCD_D7_PORT, LCD_D7_BIT);
  }
  if (bitRead(valor, 6) == 0) {
    cbi(LCD_D6_PORT, LCD_D6_BIT);
  } else {
    sbi(LCD_D6_PORT, LCD_D6_BIT);
  }
  if (bitRead(valor, 5) == 0) {
    cbi(LCD_D5_PORT, LCD_D5_BIT);
  } else {
    sbi(LCD_D5_PORT, LCD_D5_BIT);
  }
  if (bitRead(valor, 4) == 0) {
    cbi(LCD_D4_PORT, LCD_D4_BIT);
  } else {
    sbi(LCD_D4_PORT, LCD_D4_BIT);
  }
  if (bitRead(valor, 3) == 0) {
    cbi(LCD_D3_PORT, LCD_D3_BIT);
  } else {
    sbi(LCD_D3_PORT, LCD_D3_BIT);
  }
  if (bitRead(valor, 2) == 0) {
    cbi(LCD_D2_PORT, LCD_D2_BIT);
  } else {
    sbi(LCD_D2_PORT, LCD_D2_BIT);
  }
  if (bitRead(valor, 1) == 0) {
    cbi(LCD_D1_PORT, LCD_D1_BIT);
  } else {
    sbi(LCD_D1_PORT, LCD_D1_BIT);
  }
  if (bitRead(valor, 0) == 0) {
    cbi(LCD_D0_PORT, LCD_D0_BIT);
  } else {
    sbi(LCD_D0_PORT, LCD_D0_BIT);
  }
}

// Espera a que el LCD no esté ocupado (busy flag en D7)
void isBusy() {
  setIO(false);
  cbi(LCD_RS_PORT, LCD_RS_BIT);  // RS
  sbi(LCD_RW_PORT, LCD_RW_BIT);  // RW
  sbi(LCD_E_PORT, LCD_E_BIT);  // E
  delayMicroseconds(1);
  // espera a que el LCD acabe, pero como mucho 5 ms para no colgar el programa
  unsigned long t0 = micros();
  while ((LCD_BUSY_PIN & (1 << LCD_BUSY_BIT)) != 0 && micros() - t0 < 5000) {}
  cbi(LCD_RS_PORT, LCD_RS_BIT);  // RS
  cbi(LCD_E_PORT, LCD_E_BIT);  // E
  cbi(LCD_RW_PORT, LCD_RW_BIT);  // RW
  setIO(true);
}

// Escribe un caracter por pantalla
void write(byte valor) {
  isBusy();
  sbi(LCD_RS_PORT, LCD_RS_BIT);  // RS = 1
  cbi(LCD_RW_PORT, LCD_RW_BIT);  // R/W = 0
  cargarDatos(valor);
  sbi(LCD_E_PORT, LCD_E_BIT);  // E = 1
  delayMicroseconds(1);
  cbi(LCD_E_PORT, LCD_E_BIT);  // E = 0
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
  cbi(LCD_RS_PORT, LCD_RS_BIT);  // RS = 0
  cbi(LCD_RW_PORT, LCD_RW_BIT);  // R/W = 0
  cargarDatos(valor);
  sbi(LCD_E_PORT, LCD_E_BIT);  // E = 1
  delayMicroseconds(1);
  cbi(LCD_E_PORT, LCD_E_BIT);  // E = 0
  delayMicroseconds(timeout);
}

void comando(byte valor) {
  isBusy();
  cbi(LCD_RS_PORT, LCD_RS_BIT);  // RS = 0
  cbi(LCD_RW_PORT, LCD_RW_BIT);  // R/W = 0
  cargarDatos(valor);
  sbi(LCD_E_PORT, LCD_E_BIT);  // E = 1
  delayMicroseconds(1);
  cbi(LCD_E_PORT, LCD_E_BIT);  // E = 0
}

void clear() {
  comando(0x01);
}

void setCursor(byte columna, byte fila) {
  // direcciones de inicio de cada fila
  const byte filas[4] = { 0x00, 0x40, 0x14, 0x54 };
  if (fila >= 4) {
    return;
  }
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
  sbi(LCD_RS_DDR, LCD_RS_BIT);  // RS
  sbi(LCD_RW_DDR, LCD_RW_BIT);  // RW
  sbi(LCD_E_DDR, LCD_E_BIT);  // E
  setIO(true);
  setmode();
  display();
  noCursor();
  noBlink();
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

#endif // LCD_H
