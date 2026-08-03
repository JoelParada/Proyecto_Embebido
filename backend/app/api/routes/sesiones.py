from fastapi import APIRouter, Depends

from ...services.paciente_service import PacienteService
from ...services.sesion_service import SesionService
from ..deps import get_current_doctor, get_paciente_service, get_sesion_service

router = APIRouter(prefix="/sesiones", tags=["Sesiones"])


@router.post("/iniciar")
def iniciar(
    doctor=Depends(get_current_doctor),
    sesion_svc: SesionService = Depends(get_sesion_service),
    paciente_svc: PacienteService = Depends(get_paciente_service),
):
    cedula = sesion_svc.get_paciente_actual(doctor.id)
    nombre = ""
    if cedula:
        paciente = paciente_svc.obtener_por_cedula(cedula)
        if paciente is not None:
            nombre = paciente.nombre

    _, error = sesion_svc.iniciar(doctor.id, cedula, nombre)
    if error is not None:
        return {"ok": False, "mensaje": error}

    return {"ok": True, "mensaje": "Examen iniciado"}


@router.post("/finalizar")
def finalizar(
    doctor=Depends(get_current_doctor),
    sesion_svc: SesionService = Depends(get_sesion_service),
):
    _, error = sesion_svc.finalizar(doctor.id)
    if error is not None:
        return {"ok": False, "mensaje": error}

    return {"ok": True, "mensaje": "Examen finalizado y guardado"}
