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
|         LCD         |         D4        |      10     |    PB6     |              Bus de datos              |
|         LCD         |         D5        |      11     |    PB7     |              Bus de datos              |
|         LCD         |         D6        |      12     |    PD6     |              Bus de datos              |
|         LCD         |         D7        |      13     |    PC7     | Bus de datos; aquí se lee el busy flag |
|       Teclado       | Entrada analógica |      A0     |     —      |           Divisor resistivo            |
|    Potenciómetro    | Entrada analógica |      A1     |     —      |                                        |
| Motor (puente en H) |        IN1        |      A2     |     —      |            Sentido de giro             |
| Motor (puente en H) |        IN2        |      A3     |     —      |            Sentido de giro             |
| Motor (puente en H) |       ENABLE      |      9      |    PB5     |           PWM (Timer1, OC1A)           |
|       Encoder       |      Canal A      |      2      |    PD1     |           Interrupción INT1            |
|       Encoder       |      Canal B      |      3      |    PD0     |           Interrupción INT0            |
