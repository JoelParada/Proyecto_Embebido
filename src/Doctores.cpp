#include "Doctores.h"

static bool autenticado = false;

static String doctorId = "";
static String doctorNombre = "";
static String doctorUsuario = "";

bool Doctor_iniciarSesion(
    const String& usuario,
    const String& contrasena
)
{
    /*
     * Cuenta temporal local.
     * Más adelante podremos guardar varios doctores
     * en la microSD o validarlos con la base de datos.
     */
    if (usuario == "doctor" &&
        contrasena == "salud123")
    {
        autenticado = true;

        doctorId = "doctor_001";
        doctorNombre = "Doctor principal";
        doctorUsuario = usuario;

        Serial.println("Inicio de sesion correcto");
        Serial.println("Doctor: " + doctorNombre);

        return true;
    }

    autenticado = false;
    doctorId = "";
    doctorNombre = "";
    doctorUsuario = "";

    Serial.println("ERROR: Credenciales incorrectas");

    return false;
}

void Doctor_cerrarSesion()
{
    autenticado = false;

    doctorId = "";
    doctorNombre = "";
    doctorUsuario = "";

    Serial.println("Sesion del doctor cerrada");
}

bool Doctor_autenticado()
{
    return autenticado;
}

String Doctor_getId()
{
    return doctorId;
}

String Doctor_getNombre()
{
    return doctorNombre;
}

String Doctor_getUsuario()
{
    return doctorUsuario;
}