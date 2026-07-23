#ifndef DOCTORES_H
#define DOCTORES_H

#include <Arduino.h>

bool Doctor_iniciarSesion(
    const String& usuario,
    const String& contrasena
);

void Doctor_cerrarSesion();

bool Doctor_autenticado();

String Doctor_getId();
String Doctor_getNombre();
String Doctor_getUsuario();

#endif