from pydantic import BaseModel


class LoginRequest(BaseModel):
    usuario: str
    password: str


class DoctorInfo(BaseModel):
    id: str
    nombre: str
    usuario: str


class LoginResponse(BaseModel):
    ok: bool
    mensaje: str
    token: str | None = None
    doctor: DoctorInfo | None = None


class ApiResponse(BaseModel):
    ok: bool
    mensaje: str
