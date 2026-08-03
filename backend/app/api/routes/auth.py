from fastapi import APIRouter, Depends

from ...core.config import settings
from ...core.security import create_access_token
from ...schemas.auth import ApiResponse, DoctorInfo, LoginRequest, LoginResponse
from ...services.auth_service import AuthService
from ...services.doctor_service import DoctorService
from ..deps import get_auth_service, get_doctor_service

router = APIRouter(tags=["Autenticación"])


@router.post("/login", response_model=LoginResponse)
def login(
    datos: LoginRequest,
    auth_svc: AuthService = Depends(get_auth_service),
    doctor_svc: DoctorService = Depends(get_doctor_service),
):
    doctor = auth_svc.autenticar(datos.usuario, datos.password)
    if doctor is None:
        return LoginResponse(ok=False, mensaje="Usuario o contraseña incorrectos")

    token = create_access_token(
        doctor.usuario,
        settings.JWT_SECRET,
        settings.JWT_ALGORITHM,
        settings.ACCESS_TOKEN_EXPIRE_MINUTES,
    )

    return LoginResponse(
        ok=True,
        mensaje="Inicio de sesión correcto",
        token=token,
        doctor=DoctorInfo(
            id=str(doctor.id),
            nombre=doctor.nombre,
            usuario=doctor.usuario,
        ),
    )


@router.post("/logout", response_model=ApiResponse)
def logout():
    # API sin estado: el cliente descarta el token JWT.
    return ApiResponse(ok=True, mensaje="Sesión cerrada")
