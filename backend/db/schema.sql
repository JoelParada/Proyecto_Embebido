-- ============================================================
-- Esquema del Monitor de Salud (doctores y pacientes)
-- Las tablas también se crean automáticamente con SQLModel
-- (app/models + init_db al arrancar el backend). Este script
-- sirve para configurar la base manualmente (p. ej. Supabase).
-- ============================================================

-- ------------------------- Doctores -------------------------
create table if not exists doctores (
  id serial primary key,
  nombre varchar(120) not null,
  usuario varchar(60) not null unique,
  contrasena_hash varchar(255) not null
);

-- ------------------------- Pacientes ------------------------
create table if not exists pacientes (
  id serial primary key,
  nombre varchar(120) not null,
  cedula varchar(15) not null unique,
  edad int not null,
  sexo varchar(20) not null,
  observaciones varchar(500) not null default '',
  -- Estado: 'pendiente' (recién registrado) o 'chequeado' (verificado por el doctor).
  estado varchar(20) not null default 'pendiente',
  -- Datos de los sensores guardados con el botón "Guardar datos".
  bpm int,
  spo2 int,
  temp numeric(5,2),
  ecg jsonb,
  doctor_id int references doctores(id) on delete set null
);
