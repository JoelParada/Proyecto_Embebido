from pydantic import BaseModel, Field


class PacienteCreate(BaseModel):
    nombre: str
    cedula: str
    edad: int = Field(ge=1, le=120)
    sexo: str
    observaciones: str = ""


class PacienteLecturas(BaseModel):
    bpm: int = 0
    spo2: int = -1
    temp: float = 0.0
    ecg: list[int] | None = None


class PacienteResponse(BaseModel):
    nombre: str
    cedula: str
    edad: int
    sexo: str
    observaciones: str = ""
    estado: str = "pendiente"
    bpm: int | None = None
    spo2: int | None = None
    temp: float | None = None
    doctor: str = ""
