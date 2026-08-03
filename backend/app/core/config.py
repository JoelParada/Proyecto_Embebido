from pathlib import Path

from pydantic_settings import BaseSettings, SettingsConfigDict

BASE_DIR = Path(__file__).resolve().parents[2]   # backend/
PROJECT_ROOT = BASE_DIR.parent


class Settings(BaseSettings):
    model_config = SettingsConfigDict(
        env_file=str(BASE_DIR / ".env"),
        env_file_encoding="utf-8",
        extra="ignore",
    )

    # URL de conexión SQLAlchemy (Supabase/PostgreSQL).
    # Debe estar definida en backend/.env
    DATABASE_URL: str

    JWT_SECRET: str = "cambiar_este_secreto_en_el_env"
    JWT_ALGORITHM: str = "HS256"
    ACCESS_TOKEN_EXPIRE_MINUTES: int = 480
    FRONTEND_DIR: str = ""

    @property
    def frontend_path(self) -> Path:
        if self.FRONTEND_DIR:
            p = Path(self.FRONTEND_DIR)
            return p if p.is_absolute() else BASE_DIR / p
        return PROJECT_ROOT / "frontend"


settings = Settings()
