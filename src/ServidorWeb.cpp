#include "ServidorWeb.h"
#include "Config.h"
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

const char* ssid = "MonitorCardiaco";
const char* password = "12345678";

WebServer server(80);

// ================================================================
// BUFFER ECG
// ================================================================

const int TAM_BUFFER_ECG = 100;

static int bufferECG[TAM_BUFFER_ECG];
static volatile int indiceEscrituraECG = 0;

// ================================================================
// FRONTEND EMBEBIDO
// Este es frontend/index.html del proyecto (backend FastAPI + Supabase).
// La página hace peticiones a /api/*, que el ESP32 reenvía al PC.
// ================================================================
const char pagina[] PROGMEM=R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="utf-8"/>
  <meta content="width=device-width,initial-scale=1" name="viewport"/>
  <title>Monitor de Salud</title>
  <style>
    :root{--p:#111c2e;--p2:#17243a;--t:#f8fafc;--m:#93a4bb;--g:#39ff88;--c:#36d7ff;--r:#ff4d67;--o:#ffb347}*{box-sizing:border-box}body{margin:0;min-height:100vh;background:linear-gradient(#06101d,#0b1525);color:var(--t);font-family:Arial}.container{max-width:920px;margin:auto;padding:14px}.card{background:linear-gradient(var(--p2),var(--p));border:1px solid #263753;border-radius:18px;padding:18px;margin-bottom:12px}.login{max-width:460px;margin:70px auto}.oculto{display:none!important}header,.doctorbar{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:14px}.badge{padding:8px 14px;border-radius:999px;background:#14351f;color:#8affb0;font-weight:bold}.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}.metric{text-align:center}.label{color:var(--m);font-size:14px}.value{font-size:50px;font-weight:800}.bpm{color:var(--r)}.spo2{color:var(--c)}.temp{color:var(--o)}.form{display:grid;grid-template-columns:1fr 1fr;gap:12px}.full{grid-column:1/3}label{display:block;color:var(--m);font-size:13px;margin:8px 0 6px}input,select,textarea{width:100%;padding:11px;border-radius:10px;border:1px solid #334764;background:#091426;color:white}button{width:100%;margin-top:12px;padding:13px;border:0;border-radius:11px;color:white;font-weight:bold;font-size:16px;cursor:pointer}button:disabled{background:#475569!important}#entrar,#guardar{background:#16a34a}#iniciar{background:#0284c7}#finalizar,#cerrar{background:#dc2626}.doctorbar button{width:auto;margin:0;padding:9px 13px}.status{display:grid;grid-template-columns:1fr 1fr;gap:10px}.item{background:#091426;border:1px solid #334764;border-radius:10px;padding:11px}.muted{color:var(--m)}.acciones{display:grid;grid-template-columns:1fr 1fr;gap:12px}.mensaje{text-align:center;min-height:20px;margin-top:10px}.ecg{grid-column:1/4}canvas{width:100%;height:260px;background:#05100a;border-radius:12px}.tabs{display:flex;gap:8px;margin-bottom:12px}.tab{flex:1;background:#0b1525;border:1px solid #334764;color:var(--m);padding:11px;border-radius:11px;cursor:pointer;font-weight:bold;text-align:center}.tab.activo{background:#16a34a;color:white;border-color:#16a34a}.enlace{color:var(--c);cursor:pointer;text-decoration:underline;font-size:14px;text-align:center;display:block;margin-top:12px}#registrar{background:#0284c7}.lista{width:100%;border-collapse:collapse;margin-top:8px}.lista th,.lista td{padding:9px;border-bottom:1px solid #263753;text-align:left;font-size:13px;vertical-align:top}.lista th{color:var(--m);background:#091426}@media(max-width:700px){.grid{grid-template-columns:1fr 1fr}.grid article:nth-child(3),.ecg{grid-column:1/3}.form,.status,.acciones{grid-template-columns:1fr}.full{grid-column:1}.lista{font-size:12px}}
  </style>
</head>
<body>
  <div class="container">

    <!-- ==================== VISTA DE LOGIN / REGISTRO ==================== -->
    <section class="card login" id="loginVista">
      <h1>Acceso médico</h1>
      <p class="muted">Inicie sesión para consultar los sensores y registrar pacientes.</p>

      <div id="formLogin">
        <label>Usuario</label>
        <input id="usuarioLogin"/>
        <label>Contraseña</label>
        <input id="passwordLogin" type="password"/>
        <button id="entrar" onclick="login()">Iniciar sesión</button>
        <div class="mensaje" id="mensajeLogin"></div>
        <span class="enlace" onclick="mostrarRegistro(true)">¿No tiene cuenta? Registre su doctor aquí</span>
      </div>

      <div class="oculto" id="formRegistro">
        <label>Nombre completo del doctor</label>
        <input id="nombreDoctor"/>
        <label>Usuario</label>
        <input id="usuarioDoctor"/>
        <label>Contraseña</label>
        <input id="passwordDoctor" type="password"/>
        <button id="registrar" onclick="registrarDoctor()">Registrar doctor</button>
        <div class="mensaje" id="mensajeRegistro"></div>
        <span class="enlace" onclick="mostrarRegistro(false)">Volver a iniciar sesión</span>
      </div>
    </section>

    <!-- ==================== PANEL PRINCIPAL ==================== -->
    <div class="oculto" id="panel">
      <div class="doctorbar">
        <div>
          <strong id="doctorNombre">Doctor</strong>
          <div class="muted" id="doctorId"></div>
        </div>
        <button id="cerrar" onclick="logout()">Cerrar sesión</button>
      </div>

      <div class="tabs">
        <div class="tab activo" id="tabPaciente" onclick="cambiarTab('paciente')">Llenar datos del paciente</div>
        <div class="tab" id="tabLista" onclick="cambiarTab('lista')">Lista de pacientes</div>
      </div>

      <!-- PESTAÑA 1: Registro de paciente -->
      <div id="vistaPaciente">
        <header>
          <h1>Monitor de Salud</h1>
          <div class="badge" id="estado">NORMAL</div>
        </header>

        <section class="card">
          <h2>Registro de paciente</h2>
          <div class="muted" id="sd">Comprobando almacenamiento...</div>
          <div class="form">
            <div>
              <label>Nombre completo</label>
              <input id="nombre"/>
            </div>
            <div>
              <label>Cédula</label>
              <input id="cedula"/>
            </div>
            <div>
              <label>Edad</label>
              <input id="edad" type="number" min="1" max="120"/>
            </div>
            <div>
              <label>Sexo</label>
              <select id="sexo">
                <option value="">Seleccione</option>
                <option>Masculino</option>
                <option>Femenino</option>
                <option>Otro</option>
              </select>
            </div>
            <div class="full">
              <label>Observaciones</label>
              <textarea id="observaciones" rows="3"></textarea>
            </div>
          </div>
          <button id="guardar" onclick="guardarPaciente()">Guardar paciente</button>
          <div class="mensaje" id="mensajePaciente"></div>
        </section>

        <section class="card">
          <h2>Control del examen</h2>
          <div class="status">
            <div class="item">
              <div class="muted">Paciente actual</div>
              <strong id="pacienteActual">No registrado</strong>
            </div>
            <div class="item">
              <div class="muted">Estado</div>
              <strong id="estadoSesion">ESPERANDO</strong>
            </div>
          </div>
          <div class="acciones">
            <button disabled id="iniciar" onclick="iniciarExamen()">Iniciar examen</button>
            <button disabled id="finalizar" onclick="finalizarExamen()">Finalizar examen</button>
          </div>
          <div class="mensaje" id="mensajeSesion"></div>
        </section>

        <section class="grid">
          <article class="card metric">
            <div class="label">Frecuencia cardíaca</div>
            <div class="value bpm" id="bpm">0</div>
            <div>BPM</div>
          </article>
          <article class="card metric">
            <div class="label">SpO₂</div>
            <div class="value spo2" id="spo2">--</div>
            <div>%</div>
          </article>
          <article class="card metric">
            <div class="label">Temperatura</div>
            <div class="value temp" id="temp">0.0</div>
            <div>°C</div>
          </article>
          <article class="card ecg">
            <h3>ECG en tiempo real</h3>
            <canvas id="ecg"></canvas>
          </article>
        </section>

        <section class="card">
          <h2>Guardar datos de los sensores</h2>
          <p class="muted">Guarda en el paciente actual los valores de BPM, SpO₂, temperatura y la señal ECG.</p>
          <div class="muted" id="estadoConexion"></div>
          <button id="guardarDatos" onclick="guardarDatos()">Guardar datos</button>
          <div class="mensaje" id="mensajeDatos"></div>
        </section>
      </div>

      <!-- PESTAÑA 2: Lista de pacientes -->
      <div class="oculto" id="vistaLista">
        <section class="card">
          <h2>Lista de pacientes</h2>
          <div class="muted" id="resumenLista"></div>
          <div id="contenidoLista">Cargando pacientes...</div>
        </section>
      </div>
    </div>
  </div>

  <script>
    // ============================================================
    // CONFIGURACIÓN: la API la expone el backend FastAPI.
    // El frontend se sirve desde el propio backend, por lo que usa
    // rutas relativas. Cambie API_URL si el frontend se aloja aparte.
    // ============================================================
    const API_URL = ''; // ejemplo: 'http://localhost:8000'
    const API = API_URL + '/api';

    const cv = document.getElementById('ecg'), cx = cv.getContext('2d');
    const pts = [];
    const guardarDatosBtn = document.getElementById('guardarDatos');
    let auth = false;
    let ultimosDatos = null;

    // Referencias a los elementos del DOM
    const loginVista = document.getElementById('loginVista');
    const formLogin = document.getElementById('formLogin');
    const formRegistro = document.getElementById('formRegistro');
    const mensajeLogin = document.getElementById('mensajeLogin');
    const mensajeRegistro = document.getElementById('mensajeRegistro');
    const usuarioLogin = document.getElementById('usuarioLogin');
    const passwordLogin = document.getElementById('passwordLogin');
    const nombreDoctor = document.getElementById('nombreDoctor');
    const usuarioDoctor = document.getElementById('usuarioDoctor');
    const passwordDoctor = document.getElementById('passwordDoctor');
    const panel = document.getElementById('panel');
    const doctorNombre = document.getElementById('doctorNombre');
    const doctorId = document.getElementById('doctorId');
    const tabPaciente = document.getElementById('tabPaciente');
    const tabLista = document.getElementById('tabLista');
    const vistaPaciente = document.getElementById('vistaPaciente');
    const vistaLista = document.getElementById('vistaLista');
    const nombre = document.getElementById('nombre');
    const cedula = document.getElementById('cedula');
    const edad = document.getElementById('edad');
    const sexo = document.getElementById('sexo');
    const observaciones = document.getElementById('observaciones');
    const guardar = document.getElementById('guardar');
    const mensajePaciente = document.getElementById('mensajePaciente');
    const sd = document.getElementById('sd');
    const pacienteActual = document.getElementById('pacienteActual');
    const estadoSesion = document.getElementById('estadoSesion');
    const iniciar = document.getElementById('iniciar');
    const finalizar = document.getElementById('finalizar');
    const bpm = document.getElementById('bpm');
    const spo2 = document.getElementById('spo2');
    const temp = document.getElementById('temp');
    const resumenLista = document.getElementById('resumenLista');
    const contenidoLista = document.getElementById('contenidoLista');
    const mensajeDatos = document.getElementById('mensajeDatos');
    const mensajeSesion = document.getElementById('mensajeSesion');
    const estadoConexion = document.getElementById('estadoConexion');

    // ============================================================
    // UTILIDADES
    // ============================================================
    function resize(){ cv.width = cv.clientWidth; cv.height = cv.clientHeight; }
    window.onresize = resize;

    async function api(path, opts){
      opts = opts || {};
      opts.headers = opts.headers || {};
      opts.headers['Content-Type'] = 'application/json';
      const token = localStorage.getItem('token');
      if (token) opts.headers['Authorization'] = 'Bearer ' + token;
      const r = await fetch(API + path, opts);
      let d = null;
      try { d = await r.json(); } catch(e){}
      return { status: r.status, data: d };
    }

    function esc(v){ return String(v == null ? '' : v); }
    function escHTML(v){ return esc(v).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c])); }

    // ============================================================
    // VISTAS
    // ============================================================
    function showLogin(){
      auth = false;
      loginVista.classList.remove('oculto');
      panel.classList.add('oculto');
    }
    function showPanel(d){
      auth = true;
      loginVista.classList.add('oculto');
      panel.classList.remove('oculto');
      doctorNombre.textContent = d.doctorNombre;
      doctorId.textContent = d.doctorId;
      resize();
    }
    function mostrarRegistro(v){
      formLogin.classList.toggle('oculto', v);
      formRegistro.classList.toggle('oculto', !v);
      mensajeRegistro.textContent = '';
      mensajeLogin.textContent = '';
    }
    function cambiarTab(v){
      const esP = v === 'paciente';
      vistaPaciente.classList.toggle('oculto', !esP);
      vistaLista.classList.toggle('oculto', esP);
      tabPaciente.classList.toggle('activo', esP);
      tabLista.classList.toggle('activo', !esP);
      if (!esP) cargarPacientes();
    }

    // ============================================================
    // ECG
    // ============================================================
    function draw(){
      cx.clearRect(0, 0, cv.width, cv.height);
      if (pts.length < 2) return;

      let minimo = Math.min(...pts);
      let maximo = Math.max(...pts);

      if (maximo - minimo < 50){ minimo -= 25; maximo += 25; }

      const margen = (maximo - minimo) * 0.15;
      minimo -= margen;
      maximo += margen;

      cx.beginPath();
      cx.strokeStyle = '#39ff88';
      cx.lineWidth = 2;

      pts.forEach((v, i) => {
        const x = i * cv.width / (pts.length - 1);
        const y = cv.height - ((v - minimo) / (maximo - minimo)) * cv.height;
        if (i === 0) cx.moveTo(x, y); else cx.lineTo(x, y);
      });
      cx.stroke();
    }

    // ============================================================
    // AUTENTICACIÓN
    // ============================================================
    async function login(){
      const m = mensajeLogin;
      m.textContent = 'Verificando...';
      const r = await fetch(API + '/login', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ usuario: usuarioLogin.value.trim(), password: passwordLogin.value })
      });
      const d = await r.json();
      m.textContent = d.mensaje;
      m.style.color = d.ok ? '#86efac' : '#fca5a5';
      if (d.ok){
        localStorage.setItem('token', d.token);
        localStorage.setItem('doctor', JSON.stringify(d.doctor));
        cambiarTab('paciente');
        update();
      }
    }

    async function logout(){
      const r = await api('/logout', { method: 'POST' });
      localStorage.removeItem('token');
      localStorage.removeItem('doctor');
      showLogin();
      mensajeLogin.textContent = 'Sesión cerrada';
    }

    async function registrarDoctor(){
      const m = mensajeRegistro;
      m.textContent = 'Guardando...';
      const r = await fetch(API + '/doctores/registrar', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          nombre: nombreDoctor.value.trim(),
          usuario: usuarioDoctor.value.trim(),
          password: passwordDoctor.value
        })
      });
      const d = await r.json();
      m.textContent = d.mensaje;
      m.style.color = d.ok ? '#86efac' : '#fca5a5';
      if (d.ok){
        usuarioLogin.value = usuarioDoctor.value;
        setTimeout(() => mostrarRegistro(false), 1200);
      }
    }

    // ============================================================
    // DATOS EN TIEMPO REAL
    // ============================================================
    async function update(){
      try{
        const r = await api('/datos', { cache: 'no-store' });
        if (r.status === 401){ showLogin(); return; }
        const d = r.data;
        ultimosDatos = d;
        showPanel(d);
        bpm.textContent = d.bpm;
        spo2.textContent = d.spo2 > 0 ? d.spo2 : '--';
        temp.textContent = Number(d.temp).toFixed(1);
        sd.textContent = d.sd ? 'Almacenamiento conectado' : 'ADVERTENCIA: almacenamiento no disponible';
        pacienteActual.textContent = d.paciente ? d.cedula : 'No registrado';
        estadoSesion.textContent = d.sesion ? 'GRABANDO' : 'ESPERANDO';
        estadoConexion.textContent = d.online ? 'En línea: guardando en Supabase' : 'Sin conexión: guardando localmente (SSD)';
        estadoConexion.style.color = d.online ? '#86efac' : '#ffb347';
        guardar.disabled = !d.sd || d.sesion;
        iniciar.disabled = !d.sd || !d.paciente || d.sesion;
        finalizar.disabled = !d.sesion;
        guardarDatosBtn.disabled = !d.paciente;
        if (Array.isArray(d.ecg)){
          d.ecg.forEach(v => {
            pts.push(v);
            if (pts.length > 220) pts.shift();
          });
        }
        draw();
      }catch(e){}
    }

    async function guardarDatos(){
      const m = mensajeDatos;
      if (!ultimosDatos){
        m.textContent = 'Aún no hay lecturas de los sensores';
        m.style.color = '#fca5a5';
        return;
      }
      m.textContent = 'Guardando...';
      const r = await api('/pacientes/guardar-datos', {
        method: 'POST',
        body: JSON.stringify({
          bpm: ultimosDatos.bpm,
          spo2: ultimosDatos.spo2,
          temp: ultimosDatos.temp,
          ecg: pts.slice()
        })
      });
      if (r.status === 401){ showLogin(); return; }
      const d = r.data || {};
      m.textContent = d.mensaje || 'Error de conexión';
      m.style.color = d.ok ? '#86efac' : '#fca5a5';
    }

    // ============================================================
    // PACIENTES
    // ============================================================
    async function guardarPaciente(){
      const r = await api('/pacientes', {
        method: 'POST',
        body: JSON.stringify({
          nombre: nombre.value.trim(),
          cedula: cedula.value.trim(),
          edad: edad.value,
          sexo: sexo.value,
          observaciones: observaciones.value.trim()
        })
      });
      if (r.status === 401){ showLogin(); return; }
      const d = r.data;
      mensajePaciente.textContent = d.mensaje;
      mensajePaciente.style.color = d.ok ? '#86efac' : '#fca5a5';
    }

    async function cargarPacientes(){
      const r = await api('/pacientes', { cache: 'no-store' });
      if (r.status === 401){ showLogin(); return; }
      const d = r.data;
      if (!d.ok){ contenidoLista.textContent = d.mensaje; return; }
      const lista = d.pacientes || [];
      resumenLista.textContent = lista.length ? lista.length + ' paciente(s) registrado(s)' : '';
      if (!lista.length){
        contenidoLista.innerHTML = '<p class="muted">No hay pacientes registrados todavía.</p>';
        return;
      }
      let h = '<table class="lista"><tr><th>Nombre</th><th>Cédula</th><th>Edad</th><th>Sexo</th><th>Observaciones</th><th>BPM</th><th>SpO₂</th><th>Temp</th><th>Doctor</th><th>Estado</th><th>Acción</th></tr>';
      lista.forEach(p => {
        const pendiente = p.estado === 'pendiente';
        const badge = pendiente
          ? '<span class="badge" style="background:#4b3000;color:#ffb347">Pendiente</span>'
          : '<span class="badge" style="background:#14351f;color:#8affb0">Chequeado</span>';
        const accion = pendiente
          ? '<button style="width:auto;background:#0284c7;margin:0;padding:7px 10px;font-size:13px" onclick="chequearPaciente(\'' + escHTML(p.cedula) + '\')">Checkear</button>'
          : '<span class="muted">—</span>';
        const bpm = p.bpm != null ? escHTML(p.bpm) : '—';
        const spo2 = p.spo2 != null ? escHTML(p.spo2) : '—';
        const temp = p.temp != null ? Number(p.temp).toFixed(1) : '—';
        h += '<tr><td>' + escHTML(p.nombre) + '</td><td>' + escHTML(p.cedula) + '</td><td>' + escHTML(p.edad) + '</td><td>' + escHTML(p.sexo) + '</td><td>' + escHTML(p.observaciones) + '</td><td>' + bpm + '</td><td>' + spo2 + '</td><td>' + temp + '</td><td>' + escHTML(p.doctor) + '</td><td>' + badge + '</td><td>' + accion + '</td></tr>';
      });
      h += '</table>';
      contenidoLista.innerHTML = h;
    }

    async function chequearPaciente(cedula){
      const r = await api('/pacientes/' + encodeURIComponent(cedula) + '/chequear', { method: 'POST' });
      if (r.status === 401){ showLogin(); return; }
      cargarPacientes();
    }

    // ============================================================
    // EXAMENES
    // ============================================================
    async function iniciarExamen(){
      const r = await api('/sesiones/iniciar', { method: 'POST' });
      mensajeSesion.textContent = r.data ? r.data.mensaje : 'Error de conexión';
    }
    async function finalizarExamen(){
      const r = await api('/sesiones/finalizar', { method: 'POST' });
      mensajeSesion.textContent = r.data ? r.data.mensaje : 'Error de conexión';
    }

    // ============================================================
    // BUCLE PRINCIPAL
    // ============================================================
    setInterval(() => { if (auth) update(); }, 500);
    update();
  </script>
</body>
</html>

)rawliteral";

static String esc(String s) {
    s.replace("\\", "\\\\");
    s.replace("\"", "\\\"");
    s.replace("\n", " ");
    s.replace("\r", " ");
    return s;
}

static void respuesta(int codigo, bool ok, const String& m) {
    String j = "{\"ok\":";
    j += ok ? "true" : "false";
    j += ",\"mensaje\":\"" + esc(m) + "\"}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(codigo, "application/json", j);
}

static void paginaPrincipal() {
    server.send_P(200, "text/html", pagina);
}

// ================================================================
// PROXY API: reenvía /api/* al backend del PC
// ================================================================
static void proxyApi() {
    String path = server.uri();

    String query = "";
    for (int i = 0; i < server.args(); i++) {
        if (server.argName(i) == "plain") continue;
        query += query.isEmpty() ? "?" : "&";
        query += server.argName(i);
        query += "=";
        query += server.arg(i);
    }

    String url = "http://";
    url += BACKEND_HOST;
    url += ":";
    url += BACKEND_PORT;
    url += path;
    url += query;

    String authH = server.header("Authorization");
    String ctH = server.header("Content-Type");

    HTTPClient http;
    http.begin(url);
    http.setTimeout(15000);

    int code = 0;
    if (server.method() == HTTP_POST) {
        http.addHeader("Content-Type", ctH.isEmpty() ? "application/json" : ctH);
        if (!authH.isEmpty()) http.addHeader("Authorization", authH);
        code = http.POST(server.arg("plain"));
    } else {
        if (!authH.isEmpty()) http.addHeader("Authorization", authH);
        code = http.GET();
    }

    String body = http.getString();
    http.end();

    if (code <= 0) {
        respuesta(502, false, "Sin conexión con el servidor");
        return;
    }

    server.sendHeader("Cache-Control", "no-store");
    server.send(code, "application/json", body);
}

// ================================================================
// LECTURAS EN TIEMPO REAL: envía los sensores al backend (/api/lecturas)
// ================================================================
static unsigned long ultimoEnvioLecturas = 0;

static void enviarLecturas(int bpm, int spo2, float temp) {
    if (millis() - ultimoEnvioLecturas < 1000) return;
    ultimoEnvioLecturas = millis();

    String body = "{\"bpm\":";
    body += bpm;
    body += ",\"spo2\":";
    body += spo2;
    body += ",\"temp\":";
    body += String(temp, 1);
    body += ",\"ecg\":[";

    noInterrupts();
    for (int i = 0; i < TAM_BUFFER_ECG; i++) {
        if (i > 0) body += ",";
        int posicion = (indiceEscrituraECG + i) % TAM_BUFFER_ECG;
        body += String(bufferECG[posicion]);
    }
    interrupts();

    body += "]}";

    String url = "http://";
    url += BACKEND_HOST;
    url += ":";
    url += BACKEND_PORT;
    url += "/api/lecturas";

    HTTPClient http;
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(5000);
    http.POST(body);
    http.end();
}

void WebServer_begin() {
    WiFi.mode(WIFI_AP);

    if (!WiFi.softAP(ssid, password)) {
        Serial.println("ERROR WiFi");
        return;
    }

    const char* headers[] = { "Authorization", "Content-Type" };
    server.collectHeaders(headers, 2);

    server.on("/", HTTP_GET, paginaPrincipal);
    server.onNotFound(proxyApi);

    server.begin();

    Serial.println("WiFi local creado");
    Serial.println(WiFi.softAPIP());
}

void WebServer_update(int bpm, int spo2, float temperatura) {
    server.handleClient();
    enviarLecturas(bpm, spo2, temperatura);
}

void WebServer_agregarMuestraECG(int ecg) {
    bufferECG[indiceEscrituraECG] = ecg;

    indiceEscrituraECG++;

    if (indiceEscrituraECG >= TAM_BUFFER_ECG) {
        indiceEscrituraECG = 0;
    }
}
