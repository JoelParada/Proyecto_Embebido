#ifndef PACIENTES_H
#define PACIENTES_H
#include <Arduino.h>
bool Paciente_guardar(const String& nombre,const String& cedula,int edad,const String& sexo,const String& observaciones);
bool Paciente_guardar(const String& nombre,const String& cedula,int edad,const String& sexo,const String& observaciones,const String& doctorId,const String& doctorNombre);
#endif
