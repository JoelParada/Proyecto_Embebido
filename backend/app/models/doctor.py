from typing import TYPE_CHECKING, Optional

from sqlmodel import Field, Relationship, SQLModel

if TYPE_CHECKING:
    from .paciente import Paciente


class Doctor(SQLModel, table=True):
    """Tabla de doctores (uno a muchos con pacientes)."""

    __tablename__ = "doctores"

    id: Optional[int] = Field(default=None, primary_key=True)
    nombre: str = Field(max_length=120)
    usuario: str = Field(index=True, unique=True, max_length=60)
    contrasena_hash: str = Field(max_length=255)

    pacientes: list["Paciente"] = Relationship(back_populates="doctor")
