from collections.abc import Generator

from urllib.parse import quote, urlsplit, urlunsplit

from sqlmodel import Session, SQLModel, create_engine

from .core.config import settings


def _clean_db_url(url: str) -> str:
    """Adapta la URL de Supabase para psycopg2:
    - codifica caracteres especiales (como '@') de la contraseña,
    - quita parámetros que psycopg2 no entiende (pgbouncer, connection_limit),
    - garantiza sslmode=require."""
    parts = urlsplit(url)

    userinfo, has_userinfo, host = parts.netloc.rpartition("@")
    if has_userinfo and ":" in userinfo:
        user, _, pwd = userinfo.partition(":")
        if pwd:
            userinfo = f"{quote(user, safe='')}:{quote(pwd, safe='')}"
        netloc = f"{userinfo}@{host}"
    else:
        netloc = parts.netloc

    ignorar = {"pgbouncer", "connection_limit", "pool_timeout"}
    pairs = [
        kv
        for kv in parts.query.split("&")
        if kv and kv.split("=")[0] not in ignorar
    ]
    nombres = {kv.split("=")[0] for kv in pairs}
    if "sslmode" not in nombres:
        pairs.append("sslmode=require")
    if "connect_timeout" not in nombres:
        pairs.append("connect_timeout=5")
    return urlunsplit((parts.scheme, netloc, parts.path, "&".join(pairs), parts.fragment))


engine = create_engine(
    _clean_db_url(settings.DATABASE_URL),
    echo=False,
    pool_pre_ping=True,
)


def init_db() -> None:
    """Crea las tablas (doctores, pacientes) si no existen."""
    from . import models  # noqa: F401  (registra los modelos en SQLModel.metadata)

    SQLModel.metadata.create_all(engine)


def get_session() -> Generator[Session, None, None]:
    """Dependencia de FastAPI: entrega una sesión por request."""
    with Session(engine) as session:
        yield session
