#include "ServidorWeb.h"
#include "Pacientes.h"
#include "MicroSD.h"
#include "Sesiones.h"
#include "Doctores.h"
#include <WiFi.h>
#include <WebServer.h>
#include "ModoAhorro.h"

const char* ssid="MonitorCardiaco";
const char* password="12345678";
WebServer server(80);

static int bpmActual = 0;
static int spo2Actual = -1;
static float tempActual = 0.0f;

// ================================================================
// BUFFER ECG
// ================================================================

const int TAM_BUFFER_ECG = 100;

static int bufferECG[TAM_BUFFER_ECG];
static volatile int indiceEscrituraECG = 0;
static volatile int cantidadMuestrasECG = 0;

static bool pacienteRegistrado=false;
static String cedulaPacienteActual="";
static const char* COOKIE_SESION="doctor_session=activa";

//INICIO HTML
const char pagina[] PROGMEM=R"rawliteral(
<!DOCTYPE html>
<html lang="es">
 <head>
  <meta charset="utf-8"/>
  <meta content="width=device-width,initial-scale=1" name="viewport"/>
  <title>
   Monitor de Salud
  </title>
  <style>
   :root{--p:#111c2e;--p2:#17243a;--t:#f8fafc;--m:#93a4bb;--g:#39ff88;--c:#36d7ff;--r:#ff4d67;--o:#ffb347}*{box-sizing:border-box}body{margin:0;min-height:100vh;background:linear-gradient(#06101d,#0b1525);color:var(--t);font-family:Arial}.container{max-width:920px;margin:auto;padding:14px}.card{background:linear-gradient(var(--p2),var(--p));border:1px solid #263753;border-radius:18px;padding:18px;margin-bottom:12px}.login{max-width:460px;margin:70px auto}.oculto{display:none!important}header,.doctorbar{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:14px}.badge{padding:8px 14px;border-radius:999px;background:#14351f;color:#8affb0;font-weight:bold}.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}.metric{text-align:center}.label{color:var(--m);font-size:14px}.value{font-size:50px;font-weight:800}.bpm{color:var(--r)}.spo2{color:var(--c)}.temp{color:var(--o)}.form{display:grid;grid-template-columns:1fr 1fr;gap:12px}.full{grid-column:1/3}label{display:block;color:var(--m);font-size:13px;margin:8px 0 6px}input,select,textarea{width:100%;padding:11px;border-radius:10px;border:1px solid #334764;background:#091426;color:white}button{width:100%;margin-top:12px;padding:13px;border:0;border-radius:11px;color:white;font-weight:bold;font-size:16px;cursor:pointer}button:disabled{background:#475569!important}#entrar,#guardar{background:#16a34a}#iniciar{background:#0284c7}#finalizar,#cerrar{background:#dc2626}.doctorbar button{width:auto;margin:0;padding:9px 13px}.status{display:grid;grid-template-columns:1fr 1fr;gap:10px}.item{background:#091426;border:1px solid #334764;border-radius:10px;padding:11px}.muted{color:var(--m)}.acciones{display:grid;grid-template-columns:1fr 1fr;gap:12px}.mensaje{text-align:center;min-height:20px;margin-top:10px}.ecg{grid-column:1/4}canvas{width:100%;height:260px;background:#05100a;border-radius:12px}@media(max-width:700px){.grid{grid-template-columns:1fr 1fr}.grid article:nth-child(3),.ecg{grid-column:1/3}.form,.status,.acciones{grid-template-columns:1fr}.full{grid-column:1}}
  </style>
 </head>
 <body>
  <div class="container">
   <section class="card login" id="loginVista">
    <h1>
     Acceso médico
    </h1>
    <p class="muted">
     Inicie sesión para consultar los sensores y registrar pacientes.
    </p>
    <label>
     Usuario
    </label>
    <input id="usuarioLogin"/>
    <label>
     Contraseña
    </label>
    <input id="passwordLogin" type="password"/>
    <button id="entrar" onclick="login()">
     Iniciar sesión
    </button>
    <div class="mensaje" id="mensajeLogin">
    </div>
   </section>
   <div class="oculto" id="panel">
    <div class="doctorbar">
     <div>
      <strong id="doctorNombre">
       Doctor
      </strong>
      <div class="muted" id="doctorId">
      </div>
     </div>
     <button id="cerrar" onclick="logout()">
      Cerrar sesión
     </button>
    </div>
    <header>
     <h1>
      Monitor de Salud ESP32
     </h1>
     <div class="badge" id="estado">
      NORMAL
     </div>
    </header>
    <section class="card">
     <h2>
      Registro de paciente
     </h2>
     <div class="muted" id="sd">
      Comprobando MicroSD...
     </div>
     <div class="form">
      <div>
       <label>
        Nombre completo
       </label>
       <input id="nombre"/>
      </div>
      <div>
       <label>
        Cédula
       </label>
       <input id="cedula"/>
      </div>
      <div>
       <label>
        Edad
       </label>
       <input id="edad" max="120" min="1" type="number"/>
      </div>
      <div>
       <label>
        Sexo
       </label>
       <select id="sexo">
        <option value="">
         Seleccione
        </option>
        <option>
         Masculino
        </option>
        <option>
         Femenino
        </option>
        <option>
         Otro
        </option>
       </select>
      </div>
      <div class="full">
       <label>
        Observaciones
       </label>
       <textarea id="observaciones" rows="3"></textarea>
      </div>
     </div>
     <button id="guardar" onclick="guardarPaciente()">
      Guardar paciente
     </button>
     <div class="mensaje" id="mensajePaciente">
     </div>
    </section>
    <section class="card">
     <h2>
      Control del examen
     </h2>
     <div class="status">
      <div class="item">
       <div class="muted">
        Paciente actual
       </div>
       <strong id="pacienteActual">
        No registrado
       </strong>
      </div>
      <div class="item">
       <div class="muted">
        Estado
       </div>
       <strong id="estadoSesion">
        ESPERANDO
       </strong>
      </div>
     </div>
     <div class="acciones">
      <button disabled="" id="iniciar" onclick="iniciarExamen()">
       Iniciar examen
      </button>
      <button disabled="" id="finalizar" onclick="finalizarExamen()">
       Finalizar examen
      </button>
     </div>
     <div class="mensaje" id="mensajeSesion">
     </div>
    </section>
    <section class="grid">
     <article class="card metric">
      <div class="label">
       Frecuencia cardíaca
      </div>
      <div class="value bpm" id="bpm">
       0
      </div>
      <div>
       BPM
      </div>
     </article>
     <article class="card metric">
      <div class="label">
       SpO₂
      </div>
      <div class="value spo2" id="spo2">
       --
      </div>
      <div>
       %
      </div>
     </article>
     <article class="card metric">
      <div class="label">
       Temperatura
      </div>
      <div class="value temp" id="temp">
       0.0
      </div>
      <div>
       °C
      </div>
     </article>
     <article class="card ecg">
      <h3>
       ECG en tiempo real
      </h3>
      <canvas id="ecg">
      </canvas>
     </article>
    </section>
   </div>
  </div>
  <script>
   const cv=document.getElementById('ecg'),cx=cv.getContext('2d'),pts=[];let auth=false;function resize(){cv.width=cv.clientWidth;cv.height=cv.clientHeight}window.onresize=resize;function showLogin(){auth=false;loginVista.classList.remove('oculto');panel.classList.add('oculto')}function showPanel(d){auth=true;loginVista.classList.add('oculto');panel.classList.remove('oculto');doctorNombre.textContent=d.doctorNombre;doctorId.textContent=d.doctorId;resize()}
   
   function draw(){

    cx.clearRect(0,0,cv.width,cv.height);

    if(pts.length < 2)
        return;

    let minimo = Math.min(...pts);
    let maximo = Math.max(...pts);

    // Evitar division entre cero cuando la señal es plana.
    if(maximo - minimo < 50){
        minimo -= 25;
        maximo += 25;
    }

    // Margen vertical para que la señal no toque los bordes.
    let margen = (maximo - minimo) * 0.15;

    minimo -= margen;
    maximo += margen;

    cx.beginPath();
    cx.strokeStyle = '#39ff88';
    cx.lineWidth = 2;

    pts.forEach((v,i)=>{

        let x = i * cv.width / (pts.length - 1);

        let y =
            cv.height -
            ((v - minimo) / (maximo - minimo)) *
            cv.height;

        if(i === 0){
            cx.moveTo(x,y);
        }else{
            cx.lineTo(x,y);
        }
    });

    cx.stroke();
}
async function login(){let q=new URLSearchParams({usuario:usuarioLogin.value.trim(),password:passwordLogin.value}),m=mensajeLogin;m.textContent='Verificando...';let r=await fetch('/login',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:q.toString()}),d=await r.json();m.textContent=d.mensaje;m.style.color=d.ok?'#86efac':'#fca5a5';if(d.ok)update()}
async function logout(){let r=await fetch('/logout',{method:'POST'}),d=await r.json();if(!d.ok){mensajeSesion.textContent=d.mensaje;return}showLogin();mensajeLogin.textContent='Sesión cerrada'}
async function update(){try{let r=await fetch('/datos',{cache:'no-store'});if(r.status===401){showLogin();return}let d=await r.json();showPanel(d);bpm.textContent=d.bpm;spo2.textContent=d.spo2>0?d.spo2:'--';temp.textContent=Number(d.temp).toFixed(1);sd.textContent=d.sd?'MicroSD conectada':'ADVERTENCIA: MicroSD no detectada';pacienteActual.textContent=d.paciente?d.cedula:'No registrado';estadoSesion.textContent=d.sesion?'GRABANDO':'ESPERANDO';guardar.disabled=!d.sd||d.sesion;iniciar.disabled=!d.sd||!d.paciente||d.sesion;finalizar.disabled=!d.sesion;if(Array.isArray(d.ecg)){
    d.ecg.forEach(v=>{
        pts.push(v);

        if(pts.length>220){
            pts.shift();
        }
    });
}

draw()}catch(e){}}
async function guardarPaciente(){let q=new URLSearchParams({nombre:nombre.value.trim(),cedula:cedula.value.trim(),edad:edad.value,sexo:sexo.value,observaciones:observaciones.value.trim()});let r=await fetch('/guardar-paciente',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:q.toString()});if(r.status===401){showLogin();return}let d=await r.json();mensajePaciente.textContent=d.mensaje;mensajePaciente.style.color=d.ok?'#86efac':'#fca5a5'}
async function iniciarExamen(){let r=await fetch('/iniciar-examen',{method:'POST'}),d=await r.json();mensajeSesion.textContent=d.mensaje}async function finalizarExamen(){let r=await fetch('/finalizar-examen',{method:'POST'}),d=await r.json();mensajeSesion.textContent=d.mensaje}
setInterval(()=>{if(auth)update()},150);update();
  </script>
 </body>
</html>
)rawliteral";

//FIN HTML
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

static bool auth() {
    return Doctor_autenticado() &&
           server.hasHeader("Cookie") &&
           server.header("Cookie").indexOf(COOKIE_SESION) >= 0;
}

static bool exigir() {
    if (auth())
        return true;

    respuesta(401, false, "Debe iniciar sesión");
    return false;
}

static void paginaPrincipal() {
    server.send_P(200, "text/html", pagina);
}

static void datos()
{
    if (!exigir())
        return;

    String j = "{";

    j += "\"bpm\":" + String(bpmActual) + ",";
    j += "\"spo2\":" + String(spo2Actual) + ",";
    j += "\"temp\":" + String(tempActual, 1) + ",";

    // ============================================================
    // ENVIAR BLOQUE DE MUESTRAS ECG
    // ============================================================

    j += "\"ecg\":[";

    noInterrupts();

    int cantidad = cantidadMuestrasECG;

    // Calcula desde qué posición comienza el bloque válido.
    int inicio =
        indiceEscrituraECG - cantidad;

    if (inicio < 0)
    {
        inicio += TAM_BUFFER_ECG;
    }

    for (int i = 0; i < cantidad; i++)
    {
        int posicion =
            (inicio + i) % TAM_BUFFER_ECG;

        if (i > 0)
        {
            j += ",";
        }

        j += String(bufferECG[posicion]);
    }

    // Después de enviarlas, se marca el búfer como leído.
    cantidadMuestrasECG = 0;

    interrupts();

    j += "],";

    // ============================================================
    // ESTADO GENERAL
    // ============================================================

    j += "\"sd\":";
    j += MicroSD_disponible() ? "true" : "false";
    j += ",";

    j += "\"paciente\":";
    j += pacienteRegistrado ? "true" : "false";
    j += ",";

    j += "\"cedula\":\"" + esc(cedulaPacienteActual) + "\",";

    j += "\"sesion\":";
    j += Sesion_activa() ? "true" : "false";
    j += ",";

    j += "\"doctorId\":\"" + esc(Doctor_getId()) + "\",";
    j += "\"doctorNombre\":\"" + esc(Doctor_getNombre()) + "\"}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", j);
}

static void loginDoctor() {
    if (!server.hasArg("usuario") || !server.hasArg("password")) {
        respuesta(400, false, "Datos incompletos");
        return;
    }

    if (!Doctor_iniciarSesion(server.arg("usuario"), server.arg("password"))) {
        respuesta(401, false, "Usuario o contraseña incorrectos");
        return;
    }

    pacienteRegistrado = false;
    cedulaPacienteActual = "";

    server.sendHeader(
        "Set-Cookie",
        String(COOKIE_SESION) + "; Path=/; SameSite=Strict"
    );

    respuesta(200, true, "Inicio de sesión correcto");
}

static void logoutDoctor() {
    if (Sesion_activa()) {
        respuesta(409, false, "Finalice el examen antes de cerrar sesión");
        return;
    }

    Doctor_cerrarSesion();

    pacienteRegistrado = false;
    cedulaPacienteActual = "";

    server.sendHeader(
        "Set-Cookie",
        "doctor_session=; Path=/; Max-Age=0; SameSite=Strict"
    );

    respuesta(200, true, "Sesión cerrada");
}

static void guardarPacienteWeb() {
    if (!exigir())
        return;

    if (Sesion_activa()) {
        respuesta(409, false, "Finalice la sesión antes de cambiar de paciente");
        return;
    }

    if (!MicroSD_disponible()) {
        respuesta(503, false, "MicroSD no detectada");
        return;
    }

    if (!server.hasArg("nombre") ||
        !server.hasArg("cedula") ||
        !server.hasArg("edad") ||
        !server.hasArg("sexo")) {

        respuesta(400, false, "Faltan campos obligatorios");
        return;
    }

    String n = server.arg("nombre");
    String c = server.arg("cedula");
    String s = server.arg("sexo");
    String o = server.hasArg("observaciones") ? server.arg("observaciones") : "";

    bool ok = Paciente_guardar(
        n,
        c,
        server.arg("edad").toInt(),
        s,
        o,
        Doctor_getId(),
        Doctor_getNombre()
    );

    if (!ok) {
        respuesta(500, false, "No se pudo guardar el paciente");
        return;
    }

    cedulaPacienteActual = c;
    pacienteRegistrado = true;
    ModoAhorro_registrarActividad();

    respuesta(200, true, "Paciente guardado y asociado al doctor");
}

static void iniciarExamenWeb() {
    if (!exigir())
        return;

    if (!MicroSD_disponible()) {
        respuesta(503, false, "MicroSD no detectada");
        return;
    }

    if (!pacienteRegistrado) {
        respuesta(400, false, "Primero registre al paciente");
        return;
    }

    if (Sesion_activa()) {
        respuesta(409, false, "Ya existe una sesión activa");
        return;
    }

    if (!Sesion_iniciar(cedulaPacienteActual)) {
        respuesta(500, false, "No se pudo iniciar la sesión");
        return;
    }

    ModoAhorro_registrarActividad();

    respuesta(200, true, "Examen iniciado");
}

static void finalizarExamenWeb() {
    if (!exigir())
        return;

    if (!Sesion_activa()) {
        respuesta(409, false, "No existe una sesión activa");
        return;
    }

    if (!Sesion_finalizar()) {
        respuesta(500, false, "No se pudo finalizar la sesión");
        return;
    }

    ModoAhorro_registrarActividad();

    respuesta(200, true, "Examen finalizado y guardado");
}

void WebServer_begin() {
    WiFi.mode(WIFI_AP);

    if (!WiFi.softAP(ssid, password)) {
        Serial.println("ERROR WiFi");
        return;
    }

    const char* headers[] = { "Cookie" };
    server.collectHeaders(headers, 1);

    server.on("/", HTTP_GET, paginaPrincipal);
    server.on("/datos", HTTP_GET, datos);
    server.on("/login", HTTP_POST, loginDoctor);
    server.on("/logout", HTTP_POST, logoutDoctor);
    server.on("/guardar-paciente", HTTP_POST, guardarPacienteWeb);
    server.on("/iniciar-examen", HTTP_POST, iniciarExamenWeb);
    server.on("/finalizar-examen", HTTP_POST, finalizarExamenWeb);

    server.begin();

    Serial.println("WiFi local creado");
    Serial.println(WiFi.softAPIP());
}

void WebServer_update(
    int bpm,
    int spo2,
    float temperatura
)
{
    bpmActual = bpm;
    spo2Actual = spo2;
    tempActual = temperatura;

    server.handleClient();
}

void WebServer_agregarMuestraECG(int ecg)
{
    bufferECG[indiceEscrituraECG] = ecg;

    indiceEscrituraECG++;

    if (indiceEscrituraECG >= TAM_BUFFER_ECG)
    {
        indiceEscrituraECG = 0;
    }

    if (cantidadMuestrasECG < TAM_BUFFER_ECG)
    {
        cantidadMuestrasECG++;
    }
}