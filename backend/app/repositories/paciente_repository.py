from sqlmodel import Session, select

from ..models import Paciente


class PacienteRepository:
    """Acceso a la tabla 'pacientes' mediante SQLModel."""

    def __init__(self, session: Session):
        self._session = session

    def list_all(self) -> list[Paciente]:
        return list(
            self._session.exec(
                select(Paciente).order_by(Paciente.id.desc())
            ).all()
        )

    def get_by_cedula(self, cedula: str) -> Paciente | None:
        return self._session.exec(
            select(Paciente).where(Paciente.cedula == cedula)
        ).first()

    def create(self, datos: dict) -> Paciente:
        paciente = Paciente(**datos)
        self._session.add(paciente)
        self._session.commit()
        self._session.refresh(paciente)
        return paciente

    def update(self, paciente: Paciente, datos: dict) -> Paciente:
        for campo, valor in datos.items():
            setattr(paciente, campo, valor)
        self._session.add(paciente)
        self._session.commit()
        self._session.refresh(paciente)
        return paciente

    def marcar_chequeado(self, paciente: Paciente) -> Paciente:
        paciente.estado = "chequeado"
        self._session.add(paciente)
        self._session.commit()
        self._session.refresh(paciente)
        return paciente

    def guardar_lecturas(
        self,
        paciente: Paciente,
        bpm: int,
        spo2: int,
        temp: float,
        ecg,
    ) -> Paciente:
        paciente.bpm = bpm
        paciente.spo2 = spo2
        paciente.temp = temp
        if ecg is not None:
            paciente.ecg = ecg
        self._session.add(paciente)
        self._session.commit()
        self._session.refresh(paciente)
        return paciente
