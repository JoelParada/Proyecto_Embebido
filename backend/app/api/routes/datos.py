from fastapi import APIRouter, Depends

from ...core.connectivity import is_supabase_online
from ...services.lectura_service import LecturaService
from ...services.sesion_service import SesionService
from ..deps import get_current_doctor, get_lectura_service, get_sesion_service

router = APIRouter(tags=["Datos"])


@router.get("/datos")
def datos(
    doctor=Depends(get_current_doctor),
    sesion_svc: SesionService = Depends(get_sesion_service),
    lectura_svc: LecturaService = Depends(get_lectura_service),
):
    lecturas = lectura_svc.get_readings()
    cedula = sesion_svc.get_paciente_actual(doctor.id)
    activa = sesion_svc.get_active(doctor.id)

    return {
        "ok": True,
        "bpm": lecturas["bpm"],
        "spo2": lecturas["spo2"],
        "temp": lecturas["temp"],
        "ecg": lecturas["ecg"],
        "sd": lecturas["sd"],
        "online": is_supabase_online(),
        "paciente": bool(cedula),
        "cedula": cedula or "",
        "sesion": activa is not None,
        "doctorId": str(doctor.id),
        "doctorNombre": doctor.nombre,
    }
