#include "MAX30102.h"
#include "SensorMAX30102.h"
#include <Wire.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"

//MAX30105 sensor;

uint32_t irBuffer[BUFFER_SIZE];
uint32_t redBuffer[BUFFER_SIZE];

int32_t spo2 = 0;
int8_t spo2Valido = 0;

int32_t heartRate = 0;
int8_t hrValido = 0;

int spo2Estable = -1;
bool dedoDetectado = false;

const uint32_t UMBRAL_DEDO = 50000;
unsigned long ultimoDedoDetectado = 0;

unsigned long ultimaMuestra = 0;
int indiceMuestra = 0;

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

    return true;
}

void MAX30102_update()
{
    unsigned long ahora = millis();

    if (ahora - ultimaMuestra < 40)
        return;

    ultimaMuestra = ahora;

    sensor.check();

    if (!sensor.available())
        return;

    uint32_t valorRojo = sensor.getRed();
    uint32_t valorIR = sensor.getIR();

    sensor.nextSample();

    // Detectar si existe un dedo sobre el sensor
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
        return;
    }

    // No llenar el buffer sin dedo
    if (!dedoDetectado)
        return;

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
            &heartRate,
            &hrValido
        );

        if (spo2Valido && spo2 >= 70 && spo2 <= 100)
        {
            spo2Estable = spo2;
        }

        // Ventana superpuesta: conservar 75 muestras
        for (int i = 25; i < BUFFER_SIZE; i++)
        {
            irBuffer[i - 25] = irBuffer[i];
            redBuffer[i - 25] = redBuffer[i];
        }

        indiceMuestra = BUFFER_SIZE - 25;
    }
}

int MAX30102_getSpO2()
{
    if (!dedoDetectado)
        return -1;

    return spo2Estable;
}

int MAX30102_getHeartRate()
{
    if (hrValido)
        return heartRate;

    return -1;
}