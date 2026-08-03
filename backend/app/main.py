import threading
import time
from contextlib import asynccontextmanager

from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles

from .api.routes import auth, datos, doctores, lecturas, pacientes, sesiones
from .core.config import settings
from .database import init_db
from .services.sync_service import sync_pendientes

_SYNC_ACTIVO = True


def _bucle_sincronizacion() -> None:
    """Revisa periódicamente si volvió la conexión y sincroniza lo pendiente."""
    time.sleep(5)
    while _SYNC_ACTIVO:
        try:
            sync_pendientes()
        except Exception:
            pass
        time.sleep(10)


@asynccontextmanager
async def lifespan(app: FastAPI):
    # Crea las tablas (doctores, pacientes) si no existen.
    # Si no hay conexión, se crearán en la primera sincronización.
    try:
        init_db()
    except Exception:
        pass

    hilo = threading.Thread(target=_bucle_sincronizacion, daemon=True)
    hilo.start()
    yield
    _SYNC_ACTIVO = False


app = FastAPI(
    title="Monitor de Salud API",
    description="Backend FastAPI con arquitectura de repositorios y servicios (SQLModel).",
    version="2.0.0",
    lifespan=lifespan,
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

_rutas = (
    auth.router,
    doctores.router,
    pacientes.router,
    sesiones.router,
    datos.router,
    lecturas.router,
)

for ruta in _rutas:
    app.include_router(ruta, prefix="/api")

# El frontend se sirve desde el propio backend (debe montarse al final).
frontend_dir = settings.frontend_path
if frontend_dir.exists():
    app.mount("/", StaticFiles(directory=str(frontend_dir), html=True), name="frontend")
