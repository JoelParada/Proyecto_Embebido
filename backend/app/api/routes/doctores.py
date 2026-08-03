from fastapi import APIRouter, Depends

from ...schemas.auth import ApiResponse
from ...schemas.doctor import DoctorRegisterRequest
from ...services.doctor_service import DoctorService
from ..deps import get_doctor_service

router = APIRouter(prefix="/doctores", tags=["Doctores"])


@router.post("/registrar", response_model=ApiResponse)
def registrar(
    datos: DoctorRegisterRequest,
    doctor_svc: DoctorService = Depends(get_doctor_service),
):
    _, error = doctor_svc.registrar(datos.nombre, datos.usuario, datos.password)
    if error is not None:
        return ApiResponse(ok=False, mensaje=error)

    return ApiResponse(ok=True, mensaje="Doctor registrado correctamente. Inicie sesión.")
