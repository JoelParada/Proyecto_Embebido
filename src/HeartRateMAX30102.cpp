#include "HeartRateMAX30102.h"

#include "SensorMAX30102.h"
#include "heartRate.h"

static int bpmEstable = -1;

static const uint32_t UMBRAL_DEDO = 50000;

// Con la configuración actual:
// sampleRate = 100 y sampleAverage = 4
// se obtienen aproximadamente 25 muestras efectivas por segundo.
static const float MUESTRAS_POR_SEGUNDO = 25.0f;

static const byte TOTAL_BPM = 4;
static byte historialBPM[TOTAL_BPM] = {0, 0, 0, 0};

static byte posicionBPM = 0;
static byte cantidadBPM = 0;

static unsigned long ultimaMuestraProcesada = 0;
static unsigned long muestraUltimoLatido = 0;

static void reiniciarBPM()
{
    bpmEstable = -1;
    posicionBPM = 0;
    cantidadBPM = 0;
    muestraUltimoLatido = 0;

    for (byte i = 0; i < TOTAL_BPM; i++)
    {
        historialBPM[i] = 0;
    }
}

void HeartRate_begin()
{
    ultimaMuestraProcesada =
        SensorMAX30102_getNumeroMuestra();

    reiniciarBPM();
}

void HeartRate_update()
{
    unsigned long numeroMuestra =
        SensorMAX30102_getNumeroMuestra();

    // No procesar dos veces la misma muestra
    if (numeroMuestra == ultimaMuestraProcesada)
    {
        return;
    }

    ultimaMuestraProcesada = numeroMuestra;

    uint32_t valorIR = SensorMAX30102_getIR();

    // Sin dedo
    if (valorIR < UMBRAL_DEDO)
    {
        reiniciarBPM();
        return;
    }

    // Detectar pico de pulso
    if (!checkForBeat(valorIR))
    {
        return;
    }

    // El primer latido solo sirve como referencia
    if (muestraUltimoLatido == 0)
    {
        muestraUltimoLatido = numeroMuestra;
        return;
    }

    unsigned long diferenciaMuestras =
        numeroMuestra - muestraUltimoLatido;

    muestraUltimoLatido = numeroMuestra;

    if (diferenciaMuestras == 0)
    {
        return;
    }

    float bpmInstantaneo =
        (60.0f * MUESTRAS_POR_SEGUNDO) /
        diferenciaMuestras;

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

    bpmEstable = suma / cantidadBPM;
}

int HeartRate_getBPM()
{
    return bpmEstable;
}