from sqlmodel import Session

from ..core import offline
from ..core.connectivity import is_supabase_online
from ..database import engine, init_db
from ..repositories.doctor_repository import DoctorRepository
from ..repositories.paciente_repository import PacienteRepository


def sync_pendientes() -> int:
    """Replica en Supabase las operaciones guardadas en la SSD mientras había
    sin conexión. Devuelve cuántas se sincronizaron (0 si sigue sin conexión)."""
    if not is_supabase_online(force=True):
        return 0

    pendientes = offline.pendientes()
    if not pendientes:
        return 0

    try:
        init_db()
    except Exception:
        return 0

    sincronizados = 0
    with Session(engine) as session:
        doctores = DoctorRepository(session)
        pacientes = PacienteRepository(session)
        for op in pendientes:
            try:
                _replay(op, doctores, pacientes)
                sincronizados += 1
            except Exception:
                break

    if sincronizados:
        # Descarta solo lo ya replicado (lo que se encoló durante la
        # sincronización queda al final de la lista).
        restantes = offline.pendientes()[sincronizados:]
        if restantes:
            offline.reemplazar_pendientes(restantes)
        else:
            offline.clear_pendientes()
    return sincronizados


def _replay(op: dict, doctores: DoctorRepository, pacientes: PacienteRepository) -> None:
    tipo = op["tipo"]
    datos = op["datos"]

    if tipo == "doctor":
        if doctores.get_by_usuario(datos["usuario"]) is None:
            doctores.create(datos["nombre"], datos["usuario"], datos["contrasena_hash"])

    elif tipo == "paciente":
        doctor_id = datos.get("doctor_id")
        doc_usuario = datos.get("doctor_usuario")
        if doc_usuario:
            doc = doctores.get_by_usuario(doc_usuario)
            if doc is not None:
                doctor_id = doc.id
        payload = {
            "nombre": datos["nombre"],
            "cedula": datos["cedula"],
            "edad": datos["edad"],
            "sexo": datos["sexo"],
            "observaciones": datos.get("observaciones", ""),
            "doctor_id": doctor_id,
        }
        existente = pacientes.get_by_cedula(datos["cedula"])
        if existente is not None:
            pacientes.update(existente, payload)
        else:
            payload["estado"] = "pendiente"
            pacientes.create(payload)

    elif tipo == "lecturas":
        paciente = pacientes.get_by_cedula(datos["cedula"])
        if paciente is not None:
            pacientes.guardar_lecturas(
                paciente,
                datos["bpm"],
                datos["spo2"],
                datos["temp"],
                datos.get("ecg"),
            )

    elif tipo == "chequear":
        paciente = pacientes.get_by_cedula(datos["cedula"])
        if paciente is not None:
            pacientes.marcar_chequeado(paciente)
