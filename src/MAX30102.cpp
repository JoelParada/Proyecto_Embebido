#include "MAX30102.h"
#include "SensorMAX30102.h"

#include <Wire.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"
#include "heartRate.h"

// ================================================================
// BUFERES PARA SpO2
// ================================================================

uint32_t irBuffer[BUFFER_SIZE];
uint32_t redBuffer[BUFFER_SIZE];

int32_t spo2 = 0;
int8_t spo2Valido = 0;

// El algoritmo Maxim también calcula HR, pero no lo utilizaremos
// porque actualmente devuelve valores incorrectos como 250 BPM.
int32_t heartRateMaxim = 0;
int8_t hrMaximValido = 0;

// ================================================================
// VARIABLES DE SpO2
// ================================================================

int spo2Estable = -1;
bool dedoDetectado = false;

const uint32_t UMBRAL_DEDO = 50000;

unsigned long ultimoDedoDetectado = 0;
//unsigned long ultimaMuestra = 0;

int indiceMuestra = 0;

// ================================================================
// VARIABLES PARA BPM
// ================================================================

int bpmEstable = -1;

unsigned long tiempoUltimoLatido = 0;

const byte TOTAL_BPM = 4;

byte historialBPM[TOTAL_BPM] =
{
    0, 0, 0, 0
};

byte posicionBPM = 0;
byte cantidadBPM = 0;

// ================================================================
// REINICIAR BPM
// ================================================================

void reiniciarBPM()
{
    bpmEstable = -1;
    tiempoUltimoLatido = 0;

    posicionBPM = 0;
    cantidadBPM = 0;

    for (byte i = 0; i < TOTAL_BPM; i++)
    {
        historialBPM[i] = 0;
    }
}

// ================================================================
// INICIALIZACION
// ================================================================

bool MAX30102_begin()
{
    if (!sensor.begin(Wire, I2C_SPEED_FAST))
    {
        return false;
    }

    byte brillo = 60;
    byte promedio = 4;
    byte modoLED = 2;
    int frecuencia = 100;
    int anchoPulso = 411;
    int adc = 4096;

    sensor.setup(
        brillo,
        promedio,
        modoLED,
        frecuencia,
        anchoPulso,
        adc
    );

    reiniciarBPM();

    return true;
}

// ================================================================
// ACTUALIZAR BPM DESDE LA SEÑAL IR
// ================================================================

void actualizarBPM(uint32_t valorIR, unsigned long ahora)
{
    if (!checkForBeat(valorIR))
    {
        // Si pasan más de 3 segundos sin pulso, invalida el BPM.
        if (tiempoUltimoLatido > 0 &&
            ahora - tiempoUltimoLatido > 3000)
        {
            reiniciarBPM();
        }

        return;
    }

    // El primer latido solamente establece una referencia.
    if (tiempoUltimoLatido == 0)
    {
        tiempoUltimoLatido = ahora;
        return;
    }

    unsigned long intervalo =
        ahora - tiempoUltimoLatido;

    tiempoUltimoLatido = ahora;

    if (intervalo == 0)
    {
        return;
    }

    float bpmInstantaneo =
        60000.0f / intervalo;

    // Aceptar solamente valores fisiológicamente razonables.
    if (bpmInstantaneo < 40.0f ||
        bpmInstantaneo > 200.0f)
    {
        return;
    }

    historialBPM[posicionBPM] =
        static_cast<byte>(bpmInstantaneo);

    posicionBPM =
        (posicionBPM + 1) % TOTAL_BPM;

    if (cantidadBPM < TOTAL_BPM)
    {
        cantidadBPM++;
    }

    int suma = 0;

    for (byte i = 0; i < cantidadBPM; i++)
    {
        suma += historialBPM[i];
    }

    bpmEstable =
        suma / cantidadBPM;
}

// ================================================================
// ACTUALIZACION DEL SENSOR
// ================================================================

void MAX30102_update()
{
    unsigned long ahora = millis();

    // Con promedio 4 y frecuencia 100, se obtiene
    // aproximadamente una muestra efectiva cada 40 ms.
    /*if (ahora - ultimaMuestra < 40)
    {
        return;
    }

    ultimaMuestra = ahora;*/

    sensor.check();

    if (!sensor.available())
    {
        return;
    }

    uint32_t valorRojo = sensor.getRed();
    uint32_t valorIR = sensor.getIR();

    sensor.nextSample();

    // ============================================================
    // DETECCION DEL DEDO
    // ============================================================

    if (valorIR > UMBRAL_DEDO)
    {
        dedoDetectado = true;
        ultimoDedoDetectado = ahora;
    }
    else if (ahora - ultimoDedoDetectado > 500)
    {
        dedoDetectado = false;

        spo2Estable = -1;
        spo2Valido = 0;

        indiceMuestra = 0;

        reiniciarBPM();

        return;
    }

    if (!dedoDetectado)
    {
        return;
    }

    // ============================================================
    // CALCULAR BPM CON LA SEÑAL IR
    // ============================================================

    //actualizarBPM(valorIR, ahora);

    // ============================================================
    // LLENAR BUFER PARA SpO2
    // ============================================================

    redBuffer[indiceMuestra] = valorRojo;
    irBuffer[indiceMuestra] = valorIR;

    indiceMuestra++;

    if (indiceMuestra >= BUFFER_SIZE)
    {
        maxim_heart_rate_and_oxygen_saturation(
            irBuffer,
            BUFFER_SIZE,
            redBuffer,
            &spo2,
            &spo2Valido,
            &heartRateMaxim,
            &hrMaximValido
        );

        // ============================================================
        // CORREGIR BPM DEL ALGORITMO MAXIM
        // ============================================================

        // El sensor está configurado con promedio de 4.
        // Por eso la salida efectiva es aproximadamente 25 muestras/s,
        // mientras el algoritmo Maxim supone 100 muestras/s.
        if (hrMaximValido)
        {
            int bpmCorregido = heartRateMaxim / 4;

            if (bpmCorregido >= 25 && bpmCorregido <= 200)
            {
                bpmEstable = bpmCorregido;
            }
        }

        if (spo2Valido &&
            spo2 >= 70 &&
            spo2 <= 100)
        {
            spo2Estable = spo2;
        }
        else
        {
            spo2Estable = -1;
        }

        // Mantener las últimas 75 muestras para crear
        // una ventana superpuesta.
        for (int i = 25; i < BUFFER_SIZE; i++)
        {
            irBuffer[i - 25] = irBuffer[i];
            redBuffer[i - 25] = redBuffer[i];
        }

        indiceMuestra =
            BUFFER_SIZE - 25;
    }
}

// ================================================================
// FUNCIONES DE SALIDA
// ================================================================

int MAX30102_getSpO2()
{
    if (!dedoDetectado)
    {
        return -1;
    }

    return spo2Estable;
}

int MAX30102_getHeartRate()
{
    if (!dedoDetectado)
    {
        return -1;
    }

    return bpmEstable;
}

bool MAX30102_hayDedo()
{
    return dedoDetectado;
}