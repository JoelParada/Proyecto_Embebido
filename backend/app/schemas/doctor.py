from pydantic import BaseModel


class DoctorRegisterRequest(BaseModel):
    nombre: str
    usuario: str
    password: str
