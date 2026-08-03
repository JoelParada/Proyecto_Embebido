from collections import deque


class LecturaService:
    """Últimas lecturas de los sensores en memoria.

    El ESP32 (o un simulador) hace POST a /api/lecturas para alimentar
    estas lecturas; el frontend las consume a través de /api/datos.
    """

    def __init__(self):
        self.bpm = 0
        self.spo2 = -1
        self.temp = 0.0
        self.ecg: deque[int] = deque(maxlen=220)
        self.sd = True

    def actualizar(self, bpm: int, spo2: int, temp: float, ecg=None):
        self.bpm = bpm
        self.spo2 = spo2
        self.temp = temp
        if ecg:
            self.ecg.extend(ecg)

    def get_readings(self) -> dict:
        return {
            "bpm": self.bpm,
            "spo2": self.spo2,
            "temp": self.temp,
            "ecg": list(self.ecg),
            "sd": self.sd,
        }
