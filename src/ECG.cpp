#include "ECG.h"
#include "Config.h"

// ================================================================
// CONFIGURACION
// ================================================================

// Ponlo en false si los picos aparecen hacia abajo.
const bool invertSignal = true;

// Valor enviado a la pagina web y MicroSD.
static int ecgValue = 2048;
static bool electrodosDesconectados = true;

// ================================================================
// FILTRO PASA ALTOS DE 0.5 Hz
// Coeficientes calculados para 100 muestras por segundo.
// ================================================================

static float hp_x1 = 0.0f;
static float hp_x2 = 0.0f;
static float hp_y1 = 0.0f;
static float hp_y2 = 0.0f;

const float HP_B0 = 0.97803048f;
const float HP_B1 = -1.95606096f;
const float HP_B2 = 0.97803048f;

const float HP_A1 = -1.95557824f;
const float HP_A2 = 0.95654368f;


// ================================================================
// FILTRO PASA BAJOS DE 20 Hz
// Coeficientes calculados para 100 muestras por segundo.
// ================================================================

static float lp_x1 = 0.0f;
static float lp_x2 = 0.0f;
static float lp_y1 = 0.0f;
static float lp_y2 = 0.0f;

const float LP_B0 = 0.20657208f;
const float LP_B1 = 0.41314417f;
const float LP_B2 = 0.20657208f;

const float LP_A1 = -0.36952738f;
const float LP_A2 = 0.19581571f;


// ================================================================
// INICIALIZACION
// ================================================================

void ECG_begin()
{
    pinMode(pinECG, INPUT);

    pinMode(pinLOPlus, INPUT);
    pinMode(pinLOMinus, INPUT);

    analogReadResolution(12);
    analogSetPinAttenuation(pinECG, ADC_11db);

    int lecturaInicial = analogRead(pinECG);

    if (invertSignal)
    {
        lecturaInicial = 4095 - lecturaInicial;
    }

    // Inicializar el pasa altos con la lectura inicial evita
    // un salto grande al encender el sistema.
    hp_x1 = lecturaInicial;
    hp_x2 = lecturaInicial;

    hp_y1 = 0.0f;
    hp_y2 = 0.0f;

    lp_x1 = 0.0f;
    lp_x2 = 0.0f;
    lp_y1 = 0.0f;
    lp_y2 = 0.0f;

    ecgValue = 2048;
}


// ================================================================
// ACTUALIZACION DE LA SEÑAL ECG
// ================================================================

void ECG_update()
{

        electrodosDesconectados =
        digitalRead(pinLOPlus) == HIGH ||
        digitalRead(pinLOMinus) == HIGH;

    if (electrodosDesconectados)
    {
        // Línea centrada mientras los electrodos están desconectados.
        ecgValue = 2048;

        // No continuar leyendo ni filtrando ruido.
        return;
    }

    // ============================================================
    // LEER Y FILTRAR ECG
    // ============================================================

    //int lecturaCruda = analogRead(pinECG);
    // ------------------------------------------------------------
    // 1. Lectura promediada del ADC
    // ------------------------------------------------------------

    long suma = 0;

    for (int i = 0; i < 4; i++)
    {
        suma += analogRead(pinECG);
    }

    float lecturaCruda = suma / 4.0f;

    if (invertSignal)
    {
        lecturaCruda = 4095.0f - lecturaCruda;
    }


    // ------------------------------------------------------------
    // 2. Filtro pasa altos
    // Elimina desplazamientos lentos de la linea base.
    // ------------------------------------------------------------

    float salidaHP =
        (HP_B0 * lecturaCruda) +
        (HP_B1 * hp_x1) +
        (HP_B2 * hp_x2) -
        (HP_A1 * hp_y1) -
        (HP_A2 * hp_y2);

    hp_x2 = hp_x1;
    hp_x1 = lecturaCruda;

    hp_y2 = hp_y1;
    hp_y1 = salidaHP;


    // ------------------------------------------------------------
    // 3. Filtro pasa bajos
    // Reduce ruido rapido y conserva la forma principal del ECG.
    // ------------------------------------------------------------

    float salidaLP =
        (LP_B0 * salidaHP) +
        (LP_B1 * lp_x1) +
        (LP_B2 * lp_x2) -
        (LP_A1 * lp_y1) -
        (LP_A2 * lp_y2);

    lp_x2 = lp_x1;
    lp_x1 = salidaHP;

    lp_y2 = lp_y1;
    lp_y1 = salidaLP;


    // ------------------------------------------------------------
    // 4. Centrar la señal para enviarla a la interfaz
    // ------------------------------------------------------------

    float senalVisual = 2048.0f + salidaLP;

    if (senalVisual < 0.0f)
    {
        senalVisual = 0.0f;
    }
    else if (senalVisual > 4095.0f)
    {
        senalVisual = 4095.0f;
    }

    ecgValue = static_cast<int>(senalVisual);
}


// ================================================================
// SALIDAS
// ================================================================

// El BPM ya no se calcula mediante el AD8232.
int ECG_getBPM()
{
    return 0;
}

int ECG_getValue()
{
    return ecgValue;
}

// El AD8232 ya no controla el indicador de latidos.
bool ECG_getBeat()
{
    return false;
}

bool ECG_electrodosDesconectados()
{
    return electrodosDesconectados;
}