#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

#define sbi(port, bit) (port) |= (1 << (bit))   // setbit
#define cbi(port, bit) (port) &= ~(1 << (bit))  // clearbit
#define getbit(port, bit) (((port) >> (bit)) & 1) // lee bit

// ============================================================================
//  CONSTANTES
// ============================================================================

// Teclas (TODO: comprobar cuál es cuál en la placa)
#define ARRIBA    2
#define ABAJO     3
#define IZQUIERDA 1
#define DERECHA   4
#define OK        5

// Motor
#define RPM_MAX   350       // rpm máximas reales del motor
const double PPR = 374;   // pulsos por vuelta del encoder

// Pantallas
#define PRINCIPAL 0
#define MENU      1
#define OPCION    2

// ============================================================================
//  PINES
// ============================================================================

// --- LCD: bus de datos D7..D0 (registro DDR, registro PORT, bit) ---
// Cableado: 0 RS, 1 RW, 4 E, 5 D0, 6 D1, 7 D2, 8 D3, 9 D4, A4 D5, 12 D6, 13 D7
// (quedan libres 2 y 3 para el encoder con attachInterrupt, y 10 y 11 para el
//  PWM del Timer1 de tallerpwm: pwm1_init() conecta OC1B y OC1C a esos pines)
#define LCD_D7_DDR   DDRC
#define LCD_D7_PORT  PORTC
#define LCD_D7_BIT   7       // PC7 (pin 13)
#define LCD_D6_DDR   DDRD
#define LCD_D6_PORT  PORTD
#define LCD_D6_BIT   6       // PD6 (pin 12)
#define LCD_D5_DDR   DDRF
#define LCD_D5_PORT  PORTF
#define LCD_D5_BIT   1       // PF1 (pin A4)
#define LCD_D4_DDR   DDRB
#define LCD_D4_PORT  PORTB
#define LCD_D4_BIT   5       // PB5 (pin 9)
#define LCD_D3_DDR   DDRB
#define LCD_D3_PORT  PORTB
#define LCD_D3_BIT   4       // PB4 (pin 8)
#define LCD_D2_DDR   DDRE
#define LCD_D2_PORT  PORTE
#define LCD_D2_BIT   6       // PE6 (pin 7)
#define LCD_D1_DDR   DDRD
#define LCD_D1_PORT  PORTD
#define LCD_D1_BIT   7       // PD7 (pin 6)
#define LCD_D0_DDR   DDRC
#define LCD_D0_PORT  PORTC
#define LCD_D0_BIT   6       // PC6 (pin 5)

// Lectura del busy flag (es el pin de D7)
#define LCD_BUSY_PIN PINC
#define LCD_BUSY_BIT 7       // PC7 (pin 13)

// --- LCD: líneas de control ---
#define LCD_RS_DDR   DDRD
#define LCD_RS_PORT  PORTD
#define LCD_RS_BIT   2       // PD2 (pin 0)
#define LCD_RW_DDR   DDRD
#define LCD_RW_PORT  PORTD
#define LCD_RW_BIT   3       // PD3 (pin 1)
#define LCD_E_DDR    DDRD
#define LCD_E_PORT   PORTD
#define LCD_E_BIT    4       // PD4 (pin 4)

// --- Teclado y potenciómetro ---
#define PIN_TECLADO  A0
#define TECLADO_DDR  DDRF
#define TECLADO_PORT PORTF
#define TECLADO_BIT  7       // PF7 (pin A0)
#define PIN_POT      A1
#define POT_DDR      DDRF
#define POT_PORT     PORTF
#define POT_BIT      6       // PF6 (pin A1)

// --- Motor (puente en H) ---
#define PIN_IN1      A2
#define IN1_DDR      DDRF
#define IN1_PORT     PORTF
#define IN1_BIT      5       // PF5 (pin A2)
#define PIN_IN2      A3
#define IN2_DDR      DDRF
#define IN2_PORT     PORTF
#define IN2_BIT      4       // PF4 (pin A3)
#define PIN_ENABLE   10      // PWM Timer1 OC1B (canal 0 de set_pwm_duty)
#define ENABLE_DDR   DDRB
#define ENABLE_PORT  PORTB
#define ENABLE_BIT   6       // PB6 (pin 10)

// --- Encoder ---
#define PIN_ENC_A    2       // con interrupción (INT1)
#define ENC_A_DDR    DDRD
#define ENC_A_PORT   PORTD
#define ENC_A_BIT    1       // PD1 (pin 2)
#define PIN_ENC_B    3       // también tiene interrupción (INT0)
#define ENC_B_DDR    DDRD
#define ENC_B_PORT   PORTD
#define ENC_B_BIT    0       // PD0 (pin 3)

#endif // CONFIG_H
