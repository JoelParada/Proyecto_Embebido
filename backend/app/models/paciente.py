from typing import TYPE_CHECKING, Optional

from sqlalchemy import JSON, Column
from sqlmodel import Field, Relationship, SQLModel

if TYPE_CHECKING:
    from .doctor import Doctor


class Paciente(SQLModel, table=True):
    """Tabla de pacientes (muchos a uno con doctores)."""

    __tablename__ = "pacientes"

    id: Optional[int] = Field(default=None, primary_key=True)
    nombre: str = Field(max_length=120)
    cedula: str = Field(index=True, unique=True, max_length=15)
    edad: int
    sexo: str = Field(max_length=20)
    observaciones: str = Field(default="", max_length=500)
    # Estado: 'pendiente' (recién registrado) o 'chequeado' (verificado por el doctor).
    estado: str = Field(default="pendiente", max_length=20)

    # Datos de los sensores guardados con el botón "Guardar datos".
    bpm: Optional[int] = None
    spo2: Optional[int] = None
    temp: Optional[float] = None
    ecg: Optional[list] = Field(default=None, sa_column=Column(JSON))

    doctor_id: Optional[int] = Field(default=None, foreign_key="doctores.id")
    doctor: Optional["Doctor"] = Relationship(back_populates="pacientes")
