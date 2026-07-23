#include "ECG.h"

//=========================
// PINES
//=========================
const int pinECG = 35;
const int pinLED = 2;

const bool invertSignal = true;

//=========================
// FILTROS
//=========================
float x0, x1, x2, y0_f, y1_f, y2_f;
const float b0 = 0.9371;
const float b1 = 0.5791;
const float b2 = 0.9371;
const float a1 = 0.5791;
const float a2 = 0.8742;

float x0_hp, x1_hp, y0_hp, y1_hp;
const float alpha_hp = 0.9695;

//=========================
// VARIABLES
//=========================
float finalSmoothedSignal = 2000.0;
float umbralDinamico = 3000.0;

unsigned long tiempoUltimoLatido = 0;

bool ledEncendido = false;
bool latidoDetectado = false;

int bpmCalculado = 0;
int ecgValue = 0;

void ECG_begin()
{
    pinMode(pinLED, OUTPUT);
    digitalWrite(pinLED, LOW);

    analogReadResolution(12);

    x1 = x2 = y1_f = y2_f = 2048.0;
    x1_hp = y1_hp = 0.0;
}

void ECG_update()
{
    unsigned long tiempoActual = millis();

    x0 = invertSignal ? (4095 - analogRead(pinECG)) : analogRead(pinECG);

    y0_f = (b0 * x0) +
           (b1 * x1) +
           (b2 * x2) -
           (a1 * y1_f) -
           (a2 * y2_f);

    x2 = x1;
    x1 = x0;

    y2_f = y1_f;
    y1_f = y0_f;

    x0_hp = y0_f;
    y0_hp = x0_hp - x1_hp + (alpha_hp * y1_hp);

    x1_hp = x0_hp;
    y1_hp = y0_hp;

    finalSmoothedSignal =
        finalSmoothedSignal * 0.82 +
        ((y0_hp + 2000.0) * 0.18);

    ecgValue = (int)finalSmoothedSignal;

    if (ecgValue > umbralDinamico)
        umbralDinamico = ecgValue;
    else
        umbralDinamico -= 4;

    umbralDinamico = constrain(umbralDinamico, 2600, 4000);

    int umbralDisparo = umbralDinamico * 0.85;

    if (!latidoDetectado && ecgValue > umbralDisparo)
    {
        latidoDetectado = true;

        if (tiempoUltimoLatido > 0)
        {
            int bpmTemporal =
                60000 / (tiempoActual - tiempoUltimoLatido);

            if (bpmTemporal > 40 && bpmTemporal < 180)
            {
                bpmCalculado =
                    bpmCalculado * 0.7 +
                    bpmTemporal * 0.3;
            }
        }

        tiempoUltimoLatido = tiempoActual;

        digitalWrite(pinLED, HIGH);
        ledEncendido = true;
    }

    if (latidoDetectado && ecgValue < 2200)
        latidoDetectado = false;

    if (ledEncendido &&
        tiempoActual - tiempoUltimoLatido > 100)
    {
        digitalWrite(pinLED, LOW);
        ledEncendido = false;
    }
}

int ECG_getBPM()
{
    return bpmCalculado;
}

int ECG_getValue()
{
    return ecgValue;
}

bool ECG_getBeat()
{
    return ledEncendido;
}
    