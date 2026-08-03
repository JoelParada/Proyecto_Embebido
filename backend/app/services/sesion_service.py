from datetime import datetime, timezone


class SesionService:
    """Control de exámenes (sesiones) en memoria y del paciente actual.

    Como el esquema solo contempla dos tablas (doctores y pacientes),
    las sesiones activas viven en memoria por cada doctor.
    """

    def __init__(self):
        self._sesiones: dict[int, dict] = {}
        self._paciente_actual: dict[int, str] = {}

    def set_paciente_actual(self, doctor_id: int, cedula: str):
        self._paciente_actual[doctor_id] = cedula

    def get_paciente_actual(self, doctor_id: int):
        return self._paciente_actual.get(doctor_id)

    def iniciar(self, doctor_id: int, cedula: str, nombre_paciente: str):
        if doctor_id in self._sesiones:
            return None, "Ya existe una sesión activa"
        if not cedula:
            return None, "Primero registre al paciente"

        self._sesiones[doctor_id] = {
            "doctor_id": doctor_id,
            "cedula_paciente": cedula,
            "nombre_paciente": nombre_paciente,
            "iniciada_en": datetime.now(timezone.utc),
        }
        return self._sesiones[doctor_id], None

    def finalizar(self, doctor_id: int):
        sesion = self._sesiones.pop(doctor_id, None)
        if sesion is None:
            return None, "No existe una sesión activa"
        sesion["finalizada_en"] = datetime.now(timezone.utc)
        return sesion, None

    def get_active(self, doctor_id: int):
        return self._sesiones.get(doctor_id)
