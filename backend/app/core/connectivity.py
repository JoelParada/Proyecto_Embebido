import threading
import time

from sqlalchemy import text

from ..database import engine

_TTL = 10.0
_CACHE: dict = {"online": None, "ts": 0.0}
_LOCK = threading.Lock()


def is_supabase_online(force: bool = False) -> bool:
    """Indica si Supabase responde. El resultado se cachea _TTL segundos
    para no ralentizar las peticiones cuando no hay conexión."""
    now = time.monotonic()
    with _LOCK:
        if not force and _CACHE["online"] is not None and now - _CACHE["ts"] < _TTL:
            return _CACHE["online"]
    online = _ping()
    with _LOCK:
        _CACHE["online"] = online
        _CACHE["ts"] = time.monotonic()
    return online


def _ping() -> bool:
    try:
        with engine.connect() as conn:
            conn.execute(text("SELECT 1"))
        return True
    except Exception:
        return False
