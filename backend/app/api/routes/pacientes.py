from fastapi import APIRouter, Depends

from ...schemas.paciente import PacienteCreate, PacienteLecturas
from ...services.paciente_service import PacienteService
from ...services.sesion_service import SesionService
from ..deps import get_current_doctor, get_paciente_service, get_sesion_service

router = APIRouter(prefix="/pacientes", tags=["Pacientes"])


@router.get("")
def listar(
    doctor=Depends(get_current_doctor),
    paciente_svc: PacienteService = Depends(get_paciente_service),
):
    return {"ok": True, "pacientes": paciente_svc.listar()}


@router.post("")
def guardar(
    datos: PacienteCreate,
    doctor=Depends(get_current_doctor),
    paciente_svc: PacienteService = Depends(get_paciente_service),
    sesion_svc: SesionService = Depends(get_sesion_service),
):
    if sesion_svc.get_active(doctor.id) is not None:
        return {"ok": False, "mensaje": "Finalice la sesión antes de cambiar de paciente"}

    _, error = paciente_svc.guardar(doctor, datos)
    if error is not None:
        return {"ok": False, "mensaje": error}

    sesion_svc.set_paciente_actual(doctor.id, datos.cedula)
    return {"ok": True, "mensaje": "Paciente guardado y asociado al doctor"}


@router.post("/guardar-datos")
def guardar_datos(
    datos: PacienteLecturas,
    doctor=Depends(get_current_doctor),
    paciente_svc: PacienteService = Depends(get_paciente_service),
    sesion_svc: SesionService = Depends(get_sesion_service),
):
    cedula = sesion_svc.get_paciente_actual(doctor.id)
    if not cedula:
        return {"ok": False, "mensaje": "Primero registre al paciente"}

    _, error = paciente_svc.guardar_datos(doctor, datos, cedula)
    if error is not None:
        return {"ok": False, "mensaje": error}

    return {"ok": True, "mensaje": "Datos de los sensores guardados correctamente"}


@router.post("/{cedula}/chequear")
def chequear(
    cedula: str,
    doctor=Depends(get_current_doctor),
    paciente_svc: PacienteService = Depends(get_paciente_service),
):
    _, error = paciente_svc.chequear(cedula)
    if error is not None:
        return {"ok": False, "mensaje": error}

    return {"ok": True, "mensaje": "Paciente marcado como chequeado"}
