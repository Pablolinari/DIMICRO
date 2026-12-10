#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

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
//  PINES
// ============================================================================

// --- LCD: bus de datos D7..D0 (registro DDR, registro PORT, bit) ---
#define LCD_D7_DDR   DDRD
#define LCD_D7_PORT  PORTD
#define LCD_D7_BIT   2       // PD2
#define LCD_D6_DDR   DDRD
#define LCD_D6_PORT  PORTD
#define LCD_D6_BIT   3       // PD3
#define LCD_D5_DDR   DDRD
#define LCD_D5_PORT  PORTD
#define LCD_D5_BIT   1       // PD1
#define LCD_D4_DDR   DDRD
#define LCD_D4_PORT  PORTD
#define LCD_D4_BIT   0       // PD0
#define LCD_D3_DDR   DDRD
#define LCD_D3_PORT  PORTD
#define LCD_D3_BIT   4       // PD4
#define LCD_D2_DDR   DDRC
#define LCD_D2_PORT  PORTC
#define LCD_D2_BIT   6       // PC6
#define LCD_D1_DDR   DDRD
#define LCD_D1_PORT  PORTD
#define LCD_D1_BIT   7       // PD7
#define LCD_D0_DDR   DDRE
#define LCD_D0_PORT  PORTE
#define LCD_D0_BIT   6       // PE6

// Lectura del busy flag (es el pin de D7)
#define LCD_BUSY_PIN PIND
#define LCD_BUSY_BIT 2       // PD2

// --- LCD: líneas de control ---
#define LCD_RS_DDR   DDRB
#define LCD_RS_PORT  PORTB
#define LCD_RS_BIT   6       // PB6
#define LCD_RW_DDR   DDRB
#define LCD_RW_PORT  PORTB
#define LCD_RW_BIT   5       // PB5
#define LCD_E_DDR    DDRB
#define LCD_E_PORT   PORTB
#define LCD_E_BIT    4       // PB4

// --- Teclado y potenciómetro ---
#define PIN_TECLADO  A0
#define PIN_POT      A1

// --- Motor (puente en H) ---
#define PIN_IN1      3
#define PIN_IN2      5
#define PIN_ENABLE   6       // PWM

// --- Encoder ---
#define PIN_ENC_A    2       // con interrupción
#define PIN_ENC_B    1

#endif // CONFIG_H
