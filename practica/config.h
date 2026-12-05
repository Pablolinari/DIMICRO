#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

#define sbi(port, bit) ((port) |= (1 << (bit)))   // set bit
#define cbi(port, bit) ((port) &= ~(1 << (bit)))  // clear bit


#define SERIAL_BAUDRATE      57600       


#define LCD_COLUMNAS         20
#define LCD_FILAS            4

// Líneas de control  (puerto B)
// pines del lcd
#define LCD_RS_DDR   DDRB
#define LCD_RS_PORT  PORTB
#define LCD_RS_BIT   PORTB6              // pin 10
#define LCD_RW_DDR   DDRB
#define LCD_RW_PORT  PORTB
#define LCD_RW_BIT   PORTB5              // pin 9
#define LCD_E_DDR    DDRB
#define LCD_E_PORT   PORTB
#define LCD_E_BIT    PORTB4              // pin 8


#define LCD_BUSY_PIN_REG     PIND
#define LCD_BUSY_BIT         PIND2

//Pines del teclado
#define TECLADO_PIN          A0

// limite de cada tecla 
#define TECLA1_MAX           73
#define TECLA2_MAX           226
#define TECLA3_MAX           401
#define TECLA4_MAX           546
#define TECLA5_MAX           890
#define TECLADO_LIBRE_MIN    1000        

// Antirrebote / autorepetición
#define TECLADO_FILTRO_LIBRE     20      // lecturas seguidas "libre" para soltar
#define TECLADO_FILTRO_PULSADA   100     // lecturas seguidas iguales para aceptar
#define TECLADO_REPE_PRIMERA     800     // ms hasta la 1ª repetición
#define TECLADO_REPE_SIGUIENTES  200     // ms entre repeticiones

// Función de cada tecla   TODO: asigna según tu placa
#define TECLA_NINGUNA        0
#define TECLA_ARRIBA         1           // TODO
#define TECLA_ABAJO          2           // TODO
#define TECLA_IZQUIERDA      3           // TODO
#define TECLA_DERECHA        4           // TODO
#define TECLA_OK             5           // TODO
//pines del motor
#define MOTOR_PIN_IN1        3           
#define MOTOR_PIN_IN2        5           
#define MOTOR_PIN_EN         6           

#define ENCODER_PIN_A        2           
#define ENCODER_PIN_B        1           

#define MOTOR_PWM_MIN        0           
#define MOTOR_PWM_MAX        255
#define MOTOR_SENTIDO_INICIAL 1   // 1 = derecha, 0 = izquierda

// Potenciómetro de velocidad y sentido: centro = parado,
// un extremo = RPM_MAX a derechas, el otro = RPM_MAX a izquierdas
#define POT_PIN              A1          // TODO: pin real del potenciómetro (A0 es el teclado)
#define POT_ZONA_MUERTA      20          // +-lecturas alrededor del centro que cuentan como 0


#define ENCODER_PPR          823.1f
#define ENCODER_FLANCOS      1           // 1 = cuentas solo cambios de A, 2 = A y B, 4 = cuadratura completa





/////MIRAR ESTO BIEN , VER CUALES SOBRAN 


// Periodo de medida de velocidad
#define VELOCIDAD_PERIODO_MS 100         
// =============================================================================
//  CONTROL PID  (librería PID_v1)
// =============================================================================
#define PID_KP               0.0         // TODO
#define PID_KI               0.0         // TODO
#define PID_KD               0.0         // TODO

#define PID_SAMPLE_TIME_MS   100         // TODO: igual o múltiplo de VELOCIDAD_PERIODO_MS
#define PID_OUT_MIN          MOTOR_PWM_MIN
#define PID_OUT_MAX          MOTOR_PWM_MAX
#define PID_DIRECCION        DIRECT      // DIRECT o REVERSE

// Consigna (setpoint) en RPM
#define RPM_SETPOINT_INICIAL 0           // TODO
#define RPM_MIN              0           // TODO
#define RPM_MAX              0           // TODO: RPM máximas reales del motor
#define RPM_PASO             10          // TODO: incremento por pulsación de tecla

// Paso al modificar Kp/Ki/Kd desde el menú
#define PID_PASO_KP          0.1         // TODO
#define PID_PASO_KI          0.1         // TODO
#define PID_PASO_KD          0.01        // TODO

// =============================================================================
//  INTERFAZ DE USUARIO
// =============================================================================
#define UI_REFRESCO_MS       250         // TODO: cada cuánto se repinta el LCD

// =============================================================================
//  VARIABLES COMPARTIDAS  (definidas en practica.ino)
//  ui.cpp las escribe desde el menú, motor.cpp las lee
// =============================================================================
extern int   consignaRpm;       // velocidad objetivo (rpm)
extern int   aceleracion;       // 1 .. 10
extern float kp, ki, kd;        // constantes del PID
extern bool  motorEnMarcha;     // true tras Arranque, false tras Parada
extern bool  usarPotenciometro; // true: velocidad por potenciómetro

#endif // CONFIG_H
