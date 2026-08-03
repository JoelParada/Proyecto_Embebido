from pydantic import BaseModel, Field


class SesionIniciarRequest(BaseModel):
    cedula: str = Field(min_length=1)
