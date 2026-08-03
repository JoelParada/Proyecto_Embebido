from types import SimpleNamespace

from sqlalchemy.exc import DBAPIError

from ..core import offline
from ..core.connectivity import is_supabase_online
from ..repositories.paciente_repository import PacienteRepository
from ..schemas.paciente import PacienteCreate, PacienteLecturas


def _obj(fila: dict):
    return SimpleNamespace(**fila)


class PacienteService:
    """Registro, consulta y verificación de pacientes.

    Guarda en Supabase cuando hay conexión; si no, en la SSD local
    (backend/data/offline.json) y queda pendiente de sincronizar.
    """

    def __init__(self, paciente_repository: PacienteRepository):
        self._pacientes = paciente_repository

    def _mirror_paciente(self, p, doctor_nombre: str) -> None:
        offline.upsert_paciente(
            {
                "id": p.id,
                "nombre": p.nombre,
                "cedula": p.cedula,
                "edad": p.edad,
                "sexo": p.sexo,
                "observaciones": p.observaciones,
                "estado": p.estado,
                "bpm": p.bpm,
                "spo2": p.spo2,
                "temp": p.temp,
                "ecg": p.ecg,
                "doctor_id": p.doctor_id,
                "doctor_nombre": doctor_nombre,
            }
        )

    def guardar(self, doctor, datos: PacienteCreate):
        nombre = datos.nombre.strip()
        cedula = datos.cedula.strip()

        if not nombre:
            return None, "Complete el nombre del paciente"
        if len(cedula) < 6 or len(cedula) > 15 or not cedula.isdigit():
            return None, "Cédula inválida (6 a 15 dígitos)"
        if not datos.sexo:
            return None, "Seleccione el sexo"

        if is_supabase_online():
            try:
                existente = self._pacientes.get_by_cedula(cedula)
                if existente is not None:
                    payload = {
                        "nombre": nombre,
                        "cedula": cedula,
                        "edad": datos.edad,
                        "sexo": datos.sexo,
                        "observaciones": datos.observaciones.strip(),
                        "doctor_id": doctor.id,
                    }
                    self._pacientes.update(existente, payload)
                    self._mirror_paciente(existente, doctor.nombre)
                else:
                    payload = {
                        "nombre": nombre,
                        "cedula": cedula,
                        "edad": datos.edad,
                        "sexo": datos.sexo,
                        "observaciones": datos.observaciones.strip(),
                        "doctor_id": doctor.id,
                        "estado": "pendiente",
                    }
                    fila = self._pacientes.create(payload)
                    self._mirror_paciente(fila, doctor.nombre)
                return None, None
            except DBAPIError:
                pass  # la conexión cayó: continúa en modo offline

        # Modo offline: guardar en la SSD y encolar para sincronizar.
        existente = offline.get_paciente(cedula)
        estado = existente.get("estado", "pendiente") if existente else "pendiente"
        offline.upsert_paciente(
            {
                "id": existente.get("id") if existente else None,
                "nombre": nombre,
                "cedula": cedula,
                "edad": datos.edad,
                "sexo": datos.sexo,
                "observaciones": datos.observaciones.strip(),
                "estado": estado,
                "doctor_id": doctor.id,
                "doctor_nombre": doctor.nombre,
            }
        )
        offline.enqueue(
            "paciente",
            {
                "nombre": nombre,
                "cedula": cedula,
                "edad": datos.edad,
                "sexo": datos.sexo,
                "observaciones": datos.observaciones.strip(),
                "doctor_id": doctor.id,
                "doctor_usuario": doctor.usuario,
            },
        )
        return None, None

    def chequear(self, cedula: str):
        cedula = cedula.strip()

        if is_supabase_online():
            try:
                paciente = self._pacientes.get_by_cedula(cedula)
                if paciente is None:
                    return None, "Paciente no encontrado"
                fila = self._pacientes.marcar_chequeado(paciente)
                self._mirror_paciente(
                    fila, fila.doctor.nombre if fila.doctor else ""
                )
                return fila, None
            except DBAPIError:
                pass  # la conexión cayó: continúa en modo offline

        # Modo offline
        if not offline.marcar_paciente_chequeado(cedula):
            return None, "Paciente no encontrado"
        offline.enqueue("chequear", {"cedula": cedula})
        return _obj(offline.get_paciente(cedula)), None

    def guardar_datos(self, doctor, datos: PacienteLecturas, cedula: str):
        if is_supabase_online():
            try:
                paciente = self._pacientes.get_by_cedula(cedula)
                if paciente is None:
                    return None, "Paciente no encontrado"
                fila = self._pacientes.guardar_lecturas(
                    paciente,
                    datos.bpm,
                    datos.spo2,
                    datos.temp,
                    datos.ecg,
                )
                self._mirror_paciente(fila, doctor.nombre)
                return fila, None
            except DBAPIError:
                pass  # la conexión cayó: continúa en modo offline

        # Modo offline
        existente = offline.get_paciente(cedula)
        if existente is None:
            return None, "Paciente no encontrado"
        fila = dict(existente)
        fila["bpm"] = datos.bpm
        fila["spo2"] = datos.spo2
        fila["temp"] = datos.temp
        if datos.ecg is not None:
            fila["ecg"] = datos.ecg
        offline.upsert_paciente(fila)
        offline.enqueue(
            "lecturas",
            {
                "cedula": cedula,
                "bpm": datos.bpm,
                "spo2": datos.spo2,
                "temp": datos.temp,
                "ecg": datos.ecg,
            },
        )
        return _obj(fila), None

    def listar(self):
        if is_supabase_online():
            try:
                filas = self._pacientes.list_all()
                resultado = [
                    {
                        "id": p.id,
                        "nombre": p.nombre,
                        "cedula": p.cedula,
                        "edad": p.edad,
                        "sexo": p.sexo,
                        "observaciones": p.observaciones,
                        "estado": p.estado,
                        "bpm": p.bpm,
                        "spo2": p.spo2,
                        "temp": p.temp,
                        "doctor": p.doctor.nombre if p.doctor else "",
                    }
                    for p in filas
                ]
                # Refresca el espejo local para el modo offline.
                for p, r in zip(filas, resultado):
                    self._mirror_paciente(p, r["doctor"])
                return resultado
            except DBAPIError:
                pass  # la conexión cayó: continúa en modo offline

        # Modo offline
        espejo = offline.list_pacientes()
        return [
            {
                "id": p["id"],
                "nombre": p["nombre"],
                "cedula": p["cedula"],
                "edad": p["edad"],
                "sexo": p["sexo"],
                "observaciones": p["observaciones"],
                "estado": p["estado"],
                "bpm": p.get("bpm"),
                "spo2": p.get("spo2"),
                "temp": p.get("temp"),
                "doctor": p.get("doctor_nombre", ""),
            }
            for p in espejo
        ]

    def obtener_por_cedula(self, cedula: str):
        if is_supabase_online():
            try:
                return self._pacientes.get_by_cedula(cedula)
            except DBAPIError:
                pass  # la conexión cayó: continúa en modo offline
        fila = offline.get_paciente(cedula)
        return _obj(fila) if fila else None
