# Asignación de pines

Placa: ATmega32U4 (Arduino Leonardo). Datos sacados de `config.h`.

|       Elemento      |       Señal       | Pin Arduino | Puerto AVR |                 Notas                  |
|:-------------------:|:-----------------:|:-----------:|:----------:|:--------------------------------------:|
|         LCD         |         RS        |      0      |    PD2     |                Control                 |
|         LCD         |         RW        |      1      |    PD3     |                Control                 |
|         LCD         |         E         |      4      |    PD4     |            Control (enable)            |
|         LCD         |         D0        |      5      |    PC6     |              Bus de datos              |
|         LCD         |         D1        |      6      |    PD7     |              Bus de datos              |
|         LCD         |         D2        |      7      |    PE6     |              Bus de datos              |
|         LCD         |         D3        |      8      |    PB4     |              Bus de datos              |
|         LCD         |         D4        |      9      |    PB5     |              Bus de datos              |
|         LCD         |         D5        |      A4     |    PF1     |              Bus de datos              |
|         LCD         |         D6        |      12     |    PD6     |              Bus de datos              |
|         LCD         |         D7        |      13     |    PC7     | Bus de datos; aquí se lee el busy flag |
|       Teclado       | Entrada analógica |      A0     |    PF7     |      Divisor resistivo (ADC7)          |
|    Potenciómetro    | Entrada analógica |      A1     |    PF6     |                 ADC6                   |
| Motor (puente en H) |        IN1        |      A2     |    PF5     |            Sentido de giro             |
| Motor (puente en H) |        IN2        |      A3     |    PF4     |            Sentido de giro             |
| Motor (puente en H) |       ENABLE      |      10     |    PB6     |           PWM (Timer1, OC1B)           |
|       Encoder       |      Canal A      |      2      |    PD1     |           Interrupción INT1            |
|       Encoder       |      Canal B      |      3      |    PD0     |           Interrupción INT0            |
|        Libre        |         —         |      11     |    PB7     | No conectar: `pwm1_init()` saca OC1C   |

## Compatibilidad con las funciones de Arduino y las propias

Este cableado funciona igual con `analogRead`/`analogWrite` que con
`leerAnalog`/`escribirAnalog` (`funcionesanalog.h`):

- **ENABLE en el pin 10 (OC1B):** `analogWrite(10)` usa el Timer1 canal B, y
  `set_pwm_duty` canal 0 también.
- **Pin 9 para el LCD (D4):** con `pwm1_init()` el registro OCR1A hace de TOP,
  así que el pin 9 (OC1A) no puede dar PWM y queda como pin digital.
- **Pin 11 libre:** `pwm1_init()` lo pone como salida OC1C (a 0 V).
- **No mezclar** `pwm1_init()` con `analogWrite` en el pin 10: los dos configuran
  el Timer1 y el último pisa al otro.
