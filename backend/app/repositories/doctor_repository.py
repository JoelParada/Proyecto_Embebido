from sqlmodel import Session, select

from ..models import Doctor


class DoctorRepository:
    """Acceso a la tabla 'doctores' mediante SQLModel."""

    def __init__(self, session: Session):
        self._session = session

    def get_by_usuario(self, usuario: str) -> Doctor | None:
        return self._session.exec(
            select(Doctor).where(Doctor.usuario == usuario)
        ).first()

    def get_by_id(self, doctor_id: int) -> Doctor | None:
        return self._session.get(Doctor, doctor_id)

    def create(self, nombre: str, usuario: str, contrasena_hash: str) -> Doctor:
        doctor = Doctor(
            nombre=nombre,
            usuario=usuario,
            contrasena_hash=contrasena_hash,
        )
        self._session.add(doctor)
        self._session.commit()
        self._session.refresh(doctor)
        return doctor
