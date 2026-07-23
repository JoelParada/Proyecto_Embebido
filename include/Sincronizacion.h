#ifndef SINCRONIZACION_H
#define SINCRONIZACION_H

#include <Arduino.h>

void Sincronizacion_begin();

bool Sincronizacion_probarLecturaSD();

String Sincronizacion_leerValor(
    const String& rutaArchivo,
    const String& clave
);

#endif