import json
import threading
from pathlib import Path

from .config import BASE_DIR

_DATA_DIR = BASE_DIR / "data"
_ARCHIVO = _DATA_DIR / "offline.json"
_LOCK = threading.Lock()

_ESTRUCTURA = {"doctores": [], "pacientes": [], "pendientes": []}


def _nuevo() -> dict:
    return {k: list(v) for k, v in _ESTRUCTURA.items()}


def _load() -> dict:
    try:
        with open(_ARCHIVO, encoding="utf-8") as f:
            data = json.load(f)
        for k in _ESTRUCTURA:
            data.setdefault(k, [])
        return data
    except (FileNotFoundError, json.JSONDecodeError):
        return _nuevo()


def _save(data: dict) -> None:
    _DATA_DIR.mkdir(parents=True, exist_ok=True)
    tmp = _ARCHIVO.with_suffix(".tmp")
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(data, f, ensure_ascii=False, indent=2)
    tmp.replace(_ARCHIVO)


# ---------------------------------------------------------------- doctores
def upsert_doctor(fila: dict) -> None:
    with _LOCK:
        data = _load()
        idx = next(
            (i for i, d in enumerate(data["doctores"]) if d["usuario"] == fila["usuario"]),
            None,
        )
        if idx is None:
            ids = [int(d["id"]) for d in data["doctores"]]
            fila["id"] = (max(ids) + 1) if ids else 1
            data["doctores"].append(fila)
        else:
            data["doctores"][idx].update(fila)
        _save(data)


def get_doctor_by_usuario(usuario: str) -> dict | None:
    with _LOCK:
        data = _load()
        for d in data["doctores"]:
            if d["usuario"] == usuario:
                return dict(d)
    return None


def get_doctor_by_id(doctor_id) -> dict | None:
    with _LOCK:
        data = _load()
        for d in data["doctores"]:
            if int(d["id"]) == int(doctor_id):
                return dict(d)
    return None


# ---------------------------------------------------------------- pacientes
def upsert_paciente(fila: dict) -> None:
    with _LOCK:
        data = _load()
        idx = next(
            (i for i, p in enumerate(data["pacientes"]) if p["cedula"] == fila["cedula"]),
            None,
        )
        if idx is None:
            ids = [int(p["id"]) for p in data["pacientes"]]
            fila["id"] = (max(ids) + 1) if ids else 1
            data["pacientes"].append(fila)
        else:
            data["pacientes"][idx].update(fila)
        _save(data)


def get_paciente(cedula: str) -> dict | None:
    with _LOCK:
        data = _load()
        for p in data["pacientes"]:
            if p["cedula"] == cedula:
                return dict(p)
    return None


def list_pacientes() -> list:
    with _LOCK:
        data = _load()
        return [dict(p) for p in data["pacientes"]]


def marcar_paciente_chequeado(cedula: str) -> bool:
    with _LOCK:
        data = _load()
        for p in data["pacientes"]:
            if p["cedula"] == cedula:
                p["estado"] = "chequeado"
                _save(data)
                return True
    return False


# ---------------------------------------------------------------- pendientes
def enqueue(tipo: str, datos: dict) -> None:
    with _LOCK:
        data = _load()
        data["pendientes"].append({"tipo": tipo, "datos": datos})
        _save(data)


def pendientes() -> list:
    with _LOCK:
        data = _load()
        return [{"tipo": x["tipo"], "datos": dict(x["datos"])} for x in data["pendientes"]]


def reemplazar_pendientes(lista: list) -> None:
    with _LOCK:
        data = _load()
        data["pendientes"] = [dict(x) for x in lista]
        _save(data)


def clear_pendientes() -> None:
    with _LOCK:
        data = _load()
        data["pendientes"] = []
        _save(data)
