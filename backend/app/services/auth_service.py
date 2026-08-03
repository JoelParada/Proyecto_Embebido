from types import SimpleNamespace

from sqlalchemy.exc import DBAPIError

from ..core import offline
from ..core.connectivity import is_supabase_online
from ..core.security import verify_password
from ..repositories.doctor_repository import DoctorRepository


class AuthService:
    """Autenticación de doctores (Supabase online, SSD local offline)."""

    def __init__(self, doctor_repository: DoctorRepository):
        self._doctores = doctor_repository

    def autenticar(self, usuario: str, password: str):
        if is_supabase_online():
            try:
                doctor = self._doctores.get_by_usuario(usuario)
                if doctor is not None and verify_password(password, doctor.contrasena_hash):
                    return doctor
                return None
            except DBAPIError:
                pass  # la conexión cayó: continúa en modo offline

        fila = offline.get_doctor_by_usuario(usuario)
        if fila is None or not verify_password(password, fila["contrasena_hash"]):
            return None
        return SimpleNamespace(**fila)
