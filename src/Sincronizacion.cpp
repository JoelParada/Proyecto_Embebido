#include "Sincronizacion.h"

#include "MicroSD.h"

#include <SD.h>

void Sincronizacion_begin()
{
    Serial.println("Modulo de sincronizacion listo");
}

String Sincronizacion_leerValor(
    const String& rutaArchivo,
    const String& clave
)
{
    File archivo = SD.open(rutaArchivo);

    if (!archivo)
    {
        Serial.print("ERROR: No se pudo abrir ");
        Serial.println(rutaArchivo);
        return "";
    }

    while (archivo.available())
    {
        String linea = archivo.readStringUntil('\n');
        linea.trim();

        int separador = linea.indexOf('=');

        if (separador <= 0)
            continue;

        String claveLeida = linea.substring(0, separador);
        String valorLeido = linea.substring(separador + 1);

        claveLeida.trim();
        valorLeido.trim();

        if (claveLeida == clave)
        {
            archivo.close();
            return valorLeido;
        }
    }

    archivo.close();
    return "";
}

static String escaparJSON(String texto)
{
    texto.replace("\\", "\\\\");
    texto.replace("\"", "\\\"");
    texto.replace("\n", " ");
    texto.replace("\r", " ");

    return texto;
}

static String numeroJSON(
    const String& valor,
    const String& valorDefecto = "null"
)
{
    if (valor.length() == 0)
    {
        return valorDefecto;
    }

    return valor;
}

String Sincronizacion_crearJSONBasico(
    const String& rutaPaciente,
    const String& rutaResumen,
    const String& nombreSesion
)
{
    String json = "{";

    json += "\"doctor_codigo\":\"";
    json += escaparJSON(
        Sincronizacion_leerValor(
            rutaPaciente,
            "DoctorID"
        )
    );
    json += "\",";

    json += "\"dispositivo_codigo\":\"ESP32_001\",";

    json += "\"paciente\":{";

    json += "\"cedula\":\"";
    json += escaparJSON(
        Sincronizacion_leerValor(
            rutaPaciente,
            "Cedula"
        )
    );
    json += "\",";

    json += "\"nombre\":\"";
    json += escaparJSON(
        Sincronizacion_leerValor(
            rutaPaciente,
            "Nombre"
        )
    );
    json += "\",";

    json += "\"edad\":";
    json += numeroJSON(
        Sincronizacion_leerValor(
            rutaPaciente,
            "Edad"
        ),
        "0"
    );
    json += ",";

    json += "\"sexo\":\"";
    json += escaparJSON(
        Sincronizacion_leerValor(
            rutaPaciente,
            "Sexo"
        )
    );
    json += "\",";

    json += "\"observaciones\":\"";
    json += escaparJSON(
        Sincronizacion_leerValor(
            rutaPaciente,
            "Observaciones"
        )
    );
    json += "\"";

    json += "},";

    json += "\"sesion\":{";

    json += "\"codigo_local\":\"";
    json += escaparJSON(nombreSesion);
    json += "\",";

    json += "\"duracion_ms\":";
    json += numeroJSON(
        Sincronizacion_leerValor(
            rutaResumen,
            "Duracion_ms"
        )
    );
    json += ",";

    json += "\"bpm_promedio\":";
    json += numeroJSON(
        Sincronizacion_leerValor(
            rutaResumen,
            "BPM_promedio"
        )
    );
    json += ",";

    json += "\"bpm_minimo\":";
    json += numeroJSON(
        Sincronizacion_leerValor(
            rutaResumen,
            "BPM_minimo"
        )
    );
    json += ",";

    json += "\"bpm_maximo\":";
    json += numeroJSON(
        Sincronizacion_leerValor(
            rutaResumen,
            "BPM_maximo"
        )
    );
    json += ",";

    json += "\"spo2_promedio\":";
    json += numeroJSON(
        Sincronizacion_leerValor(
            rutaResumen,
            "SpO2_promedio"
        )
    );
    json += ",";

    json += "\"spo2_minimo\":";
    json += numeroJSON(
        Sincronizacion_leerValor(
            rutaResumen,
            "SpO2_minimo"
        )
    );
    json += ",";

    json += "\"spo2_maximo\":";
    json += numeroJSON(
        Sincronizacion_leerValor(
            rutaResumen,
            "SpO2_maximo"
        )
    );

    json += "}";

    json += "}";

    return json;
}

bool Sincronizacion_probarLecturaSD()
{
    if (!MicroSD_disponible())
    {
        Serial.println("ERROR: MicroSD no disponible");
        return false;
    }

    File carpetaPacientes = SD.open("/PACIENTES");

    if (!carpetaPacientes || !carpetaPacientes.isDirectory())
    {
        Serial.println("ERROR: No existe la carpeta /PACIENTES");
        return false;
    }

    Serial.println();
    Serial.println("===== CONTENIDO DE LA MICROSD =====");

    File paciente = carpetaPacientes.openNextFile();

    while (paciente)
    {
        if (paciente.isDirectory())
        {
            String nombrePaciente = paciente.name();

            Serial.println();
            Serial.print("PACIENTE: ");
            Serial.println(nombrePaciente);

            // Ruta del archivo paciente.txt
            String rutaPaciente =
                String("/PACIENTES/") +
                nombrePaciente +
                "/paciente.txt";

            // Leer información del paciente
            Serial.print("  Nombre: ");
            Serial.println(
                Sincronizacion_leerValor(
                    rutaPaciente,
                    "Nombre"
                )
            );

            Serial.print("  Cedula: ");
            Serial.println(
                Sincronizacion_leerValor(
                    rutaPaciente,
                    "Cedula"
                )
            );

            Serial.print("  Doctor ID: ");
            Serial.println(
                Sincronizacion_leerValor(
                    rutaPaciente,
                    "DoctorID"
                )
            );

            Serial.print("  Doctor: ");
            Serial.println(
                Sincronizacion_leerValor(
                    rutaPaciente,
                    "DoctorNombre"
                )
            );

            File elemento = paciente.openNextFile();

            while (elemento)
            {
                if (elemento.isDirectory())
                {
                    String nombreSesion = elemento.name();

                    Serial.print("  Sesion encontrada: ");
                    Serial.println(nombreSesion);

                    String rutaResumen =
                        String("/PACIENTES/") +
                        nombrePaciente +
                        "/" +
                        nombreSesion +
                        "/resumen.txt";

                    Serial.print("    Duracion_ms: ");
                    Serial.println(
                        Sincronizacion_leerValor(
                            rutaResumen,
                            "Duracion_ms"
                        )
                    );

                    Serial.print("    BPM promedio: ");
                    Serial.println(
                        Sincronizacion_leerValor(
                            rutaResumen,
                            "BPM_promedio"
                        )
                    );

                    Serial.print("    BPM minimo: ");
                    Serial.println(
                        Sincronizacion_leerValor(
                            rutaResumen,
                            "BPM_minimo"
                        )
                    );

                    Serial.print("    BPM maximo: ");
                    Serial.println(
                        Sincronizacion_leerValor(
                            rutaResumen,
                            "BPM_maximo"
                        )
                    );

                    Serial.print("    SpO2 promedio: ");
                    Serial.println(
                        Sincronizacion_leerValor(
                            rutaResumen,
                            "SpO2_promedio"
                        )
                    );

                    Serial.print("    SpO2 minimo: ");
                    Serial.println(
                        Sincronizacion_leerValor(
                            rutaResumen,
                            "SpO2_minimo"
                        )
                    );

                    Serial.print("    SpO2 maximo: ");
                    Serial.println(
                        Sincronizacion_leerValor(
                            rutaResumen,
                            "SpO2_maximo"
                        )
                    );

                    Serial.print("    Estado: ");
                    Serial.println(
                        Sincronizacion_leerValor(
                            rutaResumen,
                            "Estado"
                        )
                        
                    );
                }
                else
                {
                    Serial.print("  Archivo encontrado: ");
                    Serial.println(elemento.name());
                }

                elemento.close();
                elemento = paciente.openNextFile();
            }
        }

        paciente.close();
        paciente = carpetaPacientes.openNextFile();
    }

    carpetaPacientes.close();

    Serial.println();
    Serial.println("===== FIN DE LECTURA =====");

    return true;
}