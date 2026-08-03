from pydantic import BaseModel


class LecturaCreate(BaseModel):
    bpm: int = 0
    spo2: int = -1
    temp: float = 0.0
    ecg: list[int] | None = None
