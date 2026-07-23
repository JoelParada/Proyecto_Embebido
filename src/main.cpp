#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "ECG.h"
#include "Config.h"
#include "OLED.h"
#include "MAX30102.h"
#include "ServidorWeb.h"
#include "MicroSD.h"
#include "Sesiones.h"
#include "SensorMAX30102.h"
#include "HeartRateMAX30102.h"
#include "ModoAhorro.h"
#include "Sincronizacion.h"
// ====================================================================
// CONFIGURACIÓN DE PANTALLA OLED Y PINES
// ====================================================================


// ====================================================================
// VARIABLES DE ESTADO CLÍNICO Y SISTEMA
// ====================================================================
int spo2Calculado = -1;
float tempCalculada = 36.5;
unsigned long tiempoUltimaAlarma = 0;
bool estadoAlarma = false;

const unsigned long TIEMPO_ANTIRREBOTE = 400;

// Variables para el control de la interfaz gráfica (OLED)
int xOLED = 0;
int lastYOLED = 40;
unsigned long tiempoAnterior = 0;
int estadoPantalla = 1;      // 0: BPM, 1: Gráfica, 2: SpO2/Temp, 3: Resumen
bool repintarCabecera = true;
unsigned long tiempoUltimoBoton = 0;


void setup() {
  ECG_begin();
  Serial.begin(115200);

  // Configuración de pines de salida y entrada con resistencias Pull-up internas
  pinMode(pinLED, OUTPUT); digitalWrite(pinLED, LOW);
  pinMode(pinBuzzer, OUTPUT); digitalWrite(pinBuzzer, LOW);
  // Pines de detección de electrodos AD8232
  pinMode(pinLOPlus, INPUT);
  pinMode(pinLOMinus, INPUT);
  pinMode(btnAnt, INPUT_PULLUP);
  pinMode(btnSig, INPUT_PULLUP);

  analogReadResolution(12); // Resolución ADC de la ESP32 (0 a 4095)



  // Inicialización del bus I2C y la pantalla OLED
 OLED_begin();

if(!MAX30102_begin())
{
    Serial.println("ERROR: MAX30102 no encontrado");
    while(1);
}
HeartRate_begin();

  Serial.println("MAX30102 listo"); 
  WebServer_begin();
  MicroSD_begin();
  tiempoAnterior = millis();

  ModoAhorro_begin();

  Sincronizacion_begin();
  Sincronizacion_probarLecturaSD();
}

void loop() {
  //Serial.println("LOOP");
    

  unsigned long tiempoActualLoop = millis();

  static unsigned long ultimoBotonAhorro = 0;

if (digitalRead(btnAnt) == LOW &&
    tiempoActualLoop - ultimoBotonAhorro >= 400)
{
    ultimoBotonAhorro = tiempoActualLoop;

    ModoAhorro_registrarActividad();

    while (digitalRead(btnAnt) == LOW)
    {
        delay(10);
    }
}


ModoAhorro_update();

if (ModoAhorro_estaActivo())
{
    digitalWrite(pinLED, LOW);
    digitalWrite(pinBuzzer, LOW);

    WebServer_update(
        -1,
        -1,
        tempCalculada,
        ECG_getValue()
    );

    delay(10);
    return;
}

MAX30102_update();
HeartRate_update();

  // ====================================================================
  // TAREA 1: NAVEGACIÓN (Máquina de estados con Antirrebote)
  // ====================================================================
  // Se evalúa cada 250ms para evitar múltiples lecturas por un solo clic mecánico
  if (tiempoActualLoop - tiempoUltimoBoton > 250) {
    if (digitalRead(btnSig) == LOW) { 
      estadoPantalla = (estadoPantalla + 1) % 4; 
      display.clearDisplay(); xOLED = 0; repintarCabecera = true; 
      tiempoUltimoBoton = tiempoActualLoop;
    }
  }

  // ====================================================================
  // TAREA 2: ADQUISICIÓN Y PROCESAMIENTO ECG (Ejecución estricta cada 10ms)
  // ====================================================================
  if (tiempoActualLoop - tiempoAnterior >= 10) {
    tiempoAnterior = tiempoActualLoop;



      // Leer SpO2 solamente si el dato es válido
      int lectura = MAX30102_getSpO2();

//Serial.print("SpO2 calculado: ");
//Serial.println(lectura);

if (lectura >= 70 && lectura <= 100)
{
    spo2Calculado = lectura;
}
else
{
    spo2Calculado = -1;
}

//Serial.print(" | Enviado a web: ");
//Serial.println(spo2Calculado);  //RECORDAR BORRAR
//Serial.print("BPM MAX30102: ");
//Serial.println(HeartRate_getBPM());

      // Temperatura (por ahora sigue siendo simulada)
      tempCalculada = map(analogRead(potTemp), 0, 4095, 340, 400) / 10.0;

      // Actualizar ECG
      ECG_update();

      
      int ecgValue = ECG_getValue();
      bool ledEncendido = ECG_getBeat();
      /*
      bool electrodoDesconectado =
        digitalRead(pinLOPlus) ||
        digitalRead(pinLOMinus);

      if (electrodoDesconectado)
        {
          bpmCalculado = 0;

          digitalWrite(pinLED, LOW);
          digitalWrite(pinBuzzer, LOW);

          Serial.println("Electrodos desconectados");
          return;
        }
        */
      //Serial.print("LO+: ");
//Serial.print(digitalRead(pinLOPlus)); DESMARCAR PARA REVISAR
//Serial.print("  LO-: ");
//Serial.println(digitalRead(pinLOMinus));
    

    // Lógica consolidada de alarmas (Taquicardia, Bradicardia, Hipoxia, Fiebre, Hipotermia)
    bool alarmaCritica =
    (ECG_getBPM() > 0 &&
     (ECG_getBPM() < 50 || ECG_getBPM() > 120)) ||
    (spo2Calculado > 0 && spo2Calculado < 90) ||
    tempCalculada > 38.5 ||
    tempCalculada < 35.5;

    if (alarmaCritica) {
      if (tiempoActualLoop - tiempoUltimaAlarma > 150) { 
        estadoAlarma = !estadoAlarma;
        digitalWrite(pinBuzzer, estadoAlarma);
        tiempoUltimaAlarma = tiempoActualLoop;
      }
    } else {
      digitalWrite(pinBuzzer, ledEncendido); // Bip normal sincronizado con latido
    }

    // Dibujo en tiempo real de la onda (Exclusivo del estado 1)
    if (estadoPantalla == 1) {
      if (repintarCabecera) {
        display.fillRect(0, 0, 128, 16, SSD1306_BLACK);
        repintarCabecera = false;
      }

      int yOLED = map(ecgValue, 1500, 4000, 63, 16);
      yOLED = constrain(yOLED, 16, 63);
      int nextX = xOLED + 1;
      
      // Reinicio de la pantalla al llegar al borde derecho
      if (nextX >= SCREEN_WIDTH) {
        display.fillRect(0, 16, 128, 48, SSD1306_BLACK);
        xOLED = 0; nextX = 0; lastYOLED = yOLED;
      }
      
      display.drawLine(xOLED, lastYOLED, nextX, yOLED, SSD1306_WHITE);
      display.drawPixel(nextX, yOLED, SSD1306_WHITE);
      xOLED = nextX; lastYOLED = yOLED;

      // Refresco parcial de la cabecera para no afectar el rendimiento
      static uint8_t contadorRefresco = 0;
if (++contadorRefresco >= 4) {
    display.fillRect(72, 0, 56, 10, SSD1306_BLACK);
    display.setCursor(72, 0);
    display.print("BPM:");
    display.print(ECG_getBPM() == 0 ? "--" : String(ECG_getBPM()));
    display.display();
    contadorRefresco = 0;
}
    }
  } 

  // ====================================================================
  // TAREA 3: ACTUALIZACIÓN DE INTERFACES SECUNDARIAS (Cada 200ms)
  // ====================================================================
  static unsigned long lastUpdateSimuladores = 0;
  if (tiempoActualLoop - lastUpdateSimuladores > 200) {
    
    if (estadoPantalla != 1) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);

      switch(estadoPantalla) {
        case 0: { // Modo: Visualización ampliada de BPM
          display.setCursor(0, 20); display.setTextSize(2);
          display.print("BPM: "); 
          display.print(ECG_getBPM());
          break;
        }
        case 2: { // Modo: Sensores ambientales y de saturación
          display.setCursor(0, 10); display.print("SpO2: "); display.print(spo2Calculado); display.print("%");
          display.setCursor(0, 30); display.print("Temp: "); display.print(tempCalculada); display.print(" C");
          if(spo2Calculado < 90) { display.setCursor(0, 50); display.print("! HIPOXIA !"); }
          else if(tempCalculada > 38.5) { display.setCursor(0, 50); display.print("! FIEBRE !"); }
          break;
        }
        case 3: { // Modo: Dashboard general clínico
          display.setCursor(0, 0);  display.print("BPM:  "); display.print(ECG_getBPM());
          display.setCursor(0, 20); display.print("SpO2: "); display.print(spo2Calculado); display.print("%");
          display.setCursor(0, 40); display.print("Temp: "); display.print(tempCalculada); display.print(" C");
          break;
        }
      }
      display.display();
    }
    lastUpdateSimuladores = tiempoActualLoop;
  }
  Sesion_actualizar(
    ECG_getBPM(),
    spo2Calculado,
    ECG_getValue()
);
  WebServer_update(
    ECG_getBPM(),
    spo2Calculado,
    tempCalculada,
    ECG_getValue()
);

}