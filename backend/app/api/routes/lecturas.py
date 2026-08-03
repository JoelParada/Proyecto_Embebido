from fastapi import APIRouter, Depends

from ...schemas.lectura import LecturaCreate
from ...services.lectura_service import LecturaService
from ..deps import get_lectura_service

router = APIRouter(prefix="/lecturas", tags=["Lecturas"])


@router.post("")
def recibir_lectura(
    datos: LecturaCreate,
    lectura_svc: LecturaService = Depends(get_lectura_service),
):
    lectura_svc.actualizar(datos.bpm, datos.spo2, datos.temp, datos.ecg)
    return {"ok": True, "mensaje": "Lectura recibida"}
