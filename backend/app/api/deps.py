from fastapi import Depends, HTTPException, Security
from fastapi.security import HTTPAuthorizationCredentials, HTTPBearer
from sqlmodel import Session

from ..core.config import settings
from ..core.security import decode_access_token
from ..database import get_session
from ..repositories.doctor_repository import DoctorRepository
from ..repositories.paciente_repository import PacienteRepository
from ..services.auth_service import AuthService
from ..services.doctor_service import DoctorService
from ..services.lectura_service import LecturaService
from ..services.paciente_service import PacienteService
from ..services.sesion_service import SesionService

# Servicios sin estado persistente en BD (en memoria).
sesion_service = SesionService()
lectura_service = LecturaService()


def get_doctor_repository(session: Session = Depends(get_session)) -> DoctorRepository:
    return DoctorRepository(session)


def get_paciente_repository(session: Session = Depends(get_session)) -> PacienteRepository:
    return PacienteRepository(session)


def get_auth_service(repo: DoctorRepository = Depends(get_doctor_repository)) -> AuthService:
    return AuthService(repo)


def get_doctor_service(repo: DoctorRepository = Depends(get_doctor_repository)) -> DoctorService:
    return DoctorService(repo)


def get_paciente_service(repo: PacienteRepository = Depends(get_paciente_repository)) -> PacienteService:
    return PacienteService(repo)


def get_sesion_service() -> SesionService:
    return sesion_service


def get_lectura_service() -> LecturaService:
    return lectura_service


_bearer = HTTPBearer(auto_error=False)


def get_current_doctor(
    credentials: HTTPAuthorizationCredentials = Security(_bearer),
    doctor_svc: DoctorService = Depends(get_doctor_service),
):
    if credentials is None:
        raise HTTPException(status_code=401, detail="Debe iniciar sesión")

    payload = decode_access_token(
        credentials.credentials,
        settings.JWT_SECRET,
        settings.JWT_ALGORITHM,
    )
    if payload is None:
        raise HTTPException(status_code=401, detail="Sesión inválida o expirada")

    try:
        usuario = payload.get("sub")
    except (TypeError, ValueError):
        raise HTTPException(status_code=401, detail="Sesión inválida o expirada")

    if not usuario:
        raise HTTPException(status_code=401, detail="Sesión inválida o expirada")

    doctor = doctor_svc.get_by_usuario(usuario)
    if doctor is None:
        raise HTTPException(status_code=401, detail="Doctor no encontrado")

    return doctor
