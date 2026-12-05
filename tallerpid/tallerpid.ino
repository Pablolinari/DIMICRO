
#include <PID_v1.h>
#define sbi(port, bit) (port) |= (1 << (bit));   // setbit
#define cbi(port, bit) (port) &= ~(1 << (bit));  //clearbit

int ultimoEstadoA;
int ultimoEstadoB;
int direccion = 1;  //derecha
const double PPR = 823.1;

// --- VARIABLES DEL SISTEMA ---
double Setpoint, Input, Output;

// --- PARÁMETROS INICIALES DEL PID ---
// Empezamos con un PID perezoso para que los alumnos lo arreglen
double Kp = 1.0;
double Ki = 0.0;
double Kd = 0.0;

// Creamos el objeto PID
// Input: Lo que medimos (Temperatura simulada)
// Output: Lo que calculamos (Potencia del calentador simulado)
// Setpoint: Lo que queremos conseguir (Temperatura objetivo)
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);


void setup() {
  // Iniciamos comunicación serie
  Serial.begin(115200);  // ¡Ojo! Poner el Monitor Serie a 115200 baudios

  // Inicializamos variables

  Setpoint = 50.0;           // Queremos llegar a 50 grados
  pinMode(1, INPUT_PULLUP);  //encoder b
  pinMode(2, INPUT_PULLUP);  //encoder a
  pinMode(3, OUTPUT);        //IN1
  pinMode(5, OUTPUT);        //IN2
  pinMode(6, OUTPUT);        // enable
  ultimoEstadoA = digitalRead(2);
  ultimoEstadoB = digitalRead(1);
  digitalWrite(3, direccion);
  digitalWrite(5, !direccion);
  analogWrite(6, 100);

  // Configuramos el PID
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(0, 255);  // Salida tipo PWM (0 a 255)
  myPID.SetSampleTime(100);       // Calcular cada 100ms
}
long contadorA = 0;
long contadorB = 0;
unsigned long tiempoAnterior = 0;

void controlarmotor() {
  analogWrite(6, Output);

  unsigned long antes = millis();
  unsigned int pulsovuelta =0;

  while (millis() - antes < 100) {
    int estadoA = digitalRead(2);
    if (estadoA != ultimoEstadoA) {
      pulsovuelta++;
      ultimoEstadoA = estadoA;
    }
  }

  Input = (600.0 * pulsovuelta) / (PPR);
 
}

void loop() {
  // 1. LEER COMANDOS SERIE (Para sintonizar en vivo)
  delay(50);
  leerComandosSerie();

  // 2. EJECUTAR EL PID (El Cerebro)
  myPID.Compute();

  // 3. SIMULAR LA PLANTA (El Mundo Físico)
  // Esto sustituye a los sensores y actuadores reales
  controlarmotor();

  // 4. VISUALIZACIÓN (Para el Serial Plotter)
  // Imprimimos los datos para ver las gráficas
  Serial.print("Setpoint:");
  Serial.print(Setpoint);
  Serial.print(",");
  Serial.print("Input:");
  Serial.print(Input);
  Serial.print(",");
  Serial.print("Output:");
  Serial.print(Output);
  Serial.print(",");
  Serial.print("Max:");
  Serial.print(255);
  Serial.print(",");
  Serial.print("Min:");
  Serial.println(0);
  
}

// --- FUNCIÓN PARA CAMBIAR Kp, Ki, Kd EN VIVO ---
// Formato de comandos: "P2.5", "I0.1", "D10", "S60" (para setpoint)
void leerComandosSerie() {
  if (Serial.available()) {
    char letra = Serial.read();
    double valor = Serial.parseFloat();

    switch (letra) {
      case 'P':
        Kp = valor;
        myPID.SetTunings(Kp, Ki, Kd);
        break;
      case 'I':
        Ki = valor;
        myPID.SetTunings(Kp, Ki, Kd);
        break;
      case 'D':
        Kd = valor;
        myPID.SetTunings(Kp, Ki, Kd);
        break;
      case 'S': Setpoint = valor; break;  // Cambiar el objetivo
    }

    // Confirmación visual momentánea
    // Serial.print("--- Parametros actualizados: P="); Serial.print(Kp);
    // Serial.print(" I="); Serial.print(Ki);
    // Serial.print(" D="); Serial.println(Kd);
  }
}