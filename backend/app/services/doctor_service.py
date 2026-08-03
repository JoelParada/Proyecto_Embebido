from types import SimpleNamespace

from sqlalchemy.exc import DBAPIError

from ..core import offline
from ..core.connectivity import is_supabase_online
from ..core.security import hash_password
from ..repositories.doctor_repository import DoctorRepository


def _obj(fila: dict):
    return SimpleNamespace(**fila)


class DoctorService:
    """Registro y consulta de doctores (Supabase cuando hay conexión,
    SSD local cuando no)."""

    def __init__(self, doctor_repository: DoctorRepository):
        self._doctores = doctor_repository

    def registrar(self, nombre: str, usuario: str, password: str):
        nombre = nombre.strip()
        usuario = usuario.strip()

        if not nombre:
            return None, "Complete el nombre del doctor"
        if len(usuario) < 3:
            return None, "El usuario debe tener al menos 3 caracteres"
        if len(password) < 6:
            return None, "La contraseña debe tener al menos 6 caracteres"

        contrasena_hash = hash_password(password)

        if is_supabase_online():
            try:
                if self._doctores.get_by_usuario(usuario) is not None:
                    return None, "Ese usuario ya está registrado"
                doctor = self._doctores.create(nombre, usuario, contrasena_hash)
                offline.upsert_doctor(
                    {
                        "id": doctor.id,
                        "nombre": doctor.nombre,
                        "usuario": doctor.usuario,
                        "contrasena_hash": doctor.contrasena_hash,
                    }
                )
                return doctor, None
            except DBAPIError:
                pass  # la conexión cayó: continúa en modo offline

        # Modo offline: guardar en la SSD y encolar para sincronizar.
        if offline.get_doctor_by_usuario(usuario) is not None:
            return None, "Ese usuario ya está registrado"

        fila = {
            "id": None,
            "nombre": nombre,
            "usuario": usuario,
            "contrasena_hash": contrasena_hash,
        }
        offline.upsert_doctor(fila)
        offline.enqueue(
            "doctor",
            {
                "nombre": nombre,
                "usuario": usuario,
                "contrasena_hash": contrasena_hash,
            },
        )
        return _obj(offline.get_doctor_by_usuario(usuario)), None

    def get_by_usuario(self, usuario: str):
        if is_supabase_online():
            try:
                return self._doctores.get_by_usuario(usuario)
            except DBAPIError:
                pass
        fila = offline.get_doctor_by_usuario(usuario)
        return _obj(fila) if fila else None

    def get_by_id(self, doctor_id: int):
        if is_supabase_online():
            try:
                return self._doctores.get_by_id(doctor_id)
            except DBAPIError:
                pass
        fila = offline.get_doctor_by_id(doctor_id)
        return _obj(fila) if fila else None
