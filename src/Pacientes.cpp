#include "Pacientes.h"
#include "MicroSD.h"
#include <SD.h>

static bool cedulaValida(const String& c){
  if(c.length()<6||c.length()>15) return false;
  for(size_t i=0;i<c.length();i++) if(!isDigit(c[i])) return false;
  return true;
}

bool Paciente_guardar(const String& n,const String& c,int e,const String& s,const String& o){
  return Paciente_guardar(n,c,e,s,o,"","");
}

bool Paciente_guardar(const String& n,const String& c,int e,const String& s,const String& o,const String& doctorId,const String& doctorNombre){
  if(!MicroSD_disponible()) return false;
  if(n.isEmpty()||!cedulaValida(c)||e<1||e>120||s.isEmpty()) return false;
  if(!SD.exists("/PACIENTES")&&!SD.mkdir("/PACIENTES")) return false;
  String carpeta="/PACIENTES/"+c;
  if(!SD.exists(carpeta)&&!SD.mkdir(carpeta)) return false;
  String ruta=carpeta+"/paciente.txt";
  if(SD.exists(ruta)) SD.remove(ruta);
  File f=SD.open(ruta,FILE_WRITE);
  if(!f) return false;
  f.println("DoctorID="+doctorId);
  f.println("DoctorNombre="+doctorNombre);
  f.println("Nombre="+n);
  f.println("Cedula="+c);
  f.println("Edad="+String(e));
  f.println("Sexo="+s);
  f.println("Observaciones="+o);
  f.close();
  Serial.println("Paciente guardado: "+ruta);
  return true;
}
