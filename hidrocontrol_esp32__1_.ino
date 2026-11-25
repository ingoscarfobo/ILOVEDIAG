/*
  Conexiones Actuales:
    - Relé Bomba Agua -> pin 25
    - Relé Luz 1 -> pin 27
    - Relé Luz 2 -> pin 14
*/

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <time.h>

const char* ssid     = "Megacable"; //nombre de tu red
const char* password = "62";        //contraseña detu red

//Zona horaria: ajusta según tu ubicación
const char* ntpServer           = "pool.ntp.org";
const long  GMT_OFFSET_SEC      = -6 * 3600; // México Central Cambia según tu país.
const int   DAYLIGHT_OFFSET_SEC = 0;         // 3600 si tu región usa horario de verano

#define PIN_BOMBA 25
#define PIN_LUZ1  27
#define PIN_LUZ2  14

#define RELE_ON   LOW
#define RELE_OFF  HIGH

#define MAX_HORARIOS 20

//Pagina
const char PAGINA_HTML[] PROGMEM = R"HIDROHTML(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0">
<title>Panel de Control · HidroControl</title>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link href="https://fonts.googleapis.com/css2?family=Poppins:wght@500;600;700;800&family=Inter:wght@400;500;600&display=swap" rel="stylesheet">
<style>
  :root{
    --bg:#F2F4FA;
    --card:#FFFFFF;
    --text:#1C2033;
    --text-dim:#8B92A8;
    --line:#EBEDF5;
    --teal:#00D5B8;
    --blue-1:#4FACFE; --blue-2:#2F80ED;
    --orange-1:#FFD36E; --orange-2:#FF9142;
    --purple-1:#C4A6FF; --purple-2:#8B5CF6;
    --shadow:0 8px 24px rgba(30,40,90,0.08);
  }
  [data-theme="dark"]{
    --bg:#12141C;
    --card:#1E2230;
    --text:#F1F3FA;
    --text-dim:#767C93;
    --line:#2A2E3E;
    --shadow:0 8px 24px rgba(0,0,0,0.35);
  }
  *{box-sizing:border-box; margin:0; padding:0;}
  body{
    background:var(--bg);
    color:var(--text);
    font-family:'Inter', sans-serif;
    min-height:100vh;
    transition:background .3s ease, color .3s ease;
    display:flex;
    justify-content:center;
  }
  .app{
    width:100%;
    max-width:480px;
    min-height:100vh;
    padding:22px 18px 40px;
  }

  .topbar{
    display:flex; align-items:center; justify-content:space-between;
    margin-bottom:16px;
  }
  .hello{ font-family:'Poppins', sans-serif; font-weight:700; font-size:1.2rem; }
  .place{ font-size:0.74rem; color:var(--text-dim); margin-top:2px; }

  .icon-btn{
    width:40px; height:40px; border-radius:12px;
    background:var(--card); border:1px solid var(--line);
    display:flex; align-items:center; justify-content:center;
    cursor:pointer; box-shadow:var(--shadow); flex-shrink:0;
  }
  .icon-btn svg{ width:19px; height:19px; stroke:var(--text-dim); fill:none; stroke-width:2; }

  .status-chip{
    display:flex; align-items:center; gap:8px;
    background:var(--card); border:1px solid var(--line);
    border-radius:999px; padding:8px 14px;
    font-size:0.76rem; color:var(--text-dim);
    width:fit-content; margin-bottom:14px;
    box-shadow:var(--shadow);
  }
  .dot{ width:8px; height:8px; border-radius:50%; background:#C7CCDA; flex-shrink:0; transition:.3s; }
  .dot.on{ background:var(--teal); box-shadow:0 0 0 4px rgba(0,213,184,0.18); }
  .dot.err{ background:#FF5C5C; box-shadow:0 0 0 4px rgba(255,92,92,0.18); }
  .sep{ opacity:0.5; }

  .settings-drawer{
    background:var(--card); border:1px solid var(--line);
    border-radius:16px; padding:16px; margin-bottom:18px;
    box-shadow:var(--shadow);
  }
  .settings-drawer label{ font-size:0.72rem; color:var(--text-dim); display:block; margin-bottom:8px; }
  .settings-row{ display:flex; align-items:center; gap:10px; }
  .settings-row + .settings-row{ margin-top:14px; }
  .settings-row input[type="text"]{
    flex:1; background:var(--bg); border:1px solid var(--line);
    border-radius:10px; padding:10px 12px; color:var(--text);
    font-family:'Inter', sans-serif; font-size:0.85rem; outline:none;
  }
  .settings-row input[type="text"]:focus{ border-color:var(--teal); }
  .settings-row button{
    background:var(--teal); border:none; color:#fff;
    font-family:'Poppins', sans-serif; font-weight:600; font-size:0.78rem;
    padding:10px 16px; border-radius:10px; cursor:pointer;
  }
  .theme-row{ justify-content:space-between; }
  .theme-row span{ font-size:0.85rem; }

  .section-label{
    font-family:'Poppins', sans-serif; font-weight:600;
    font-size:0.8rem; letter-spacing:0.02em;
    color:var(--text-dim); margin:6px 0 12px 2px;
  }

  .devices-grid{
    display:flex; flex-direction:column; gap:14px;
  }

  .device-card{
    background:var(--card); border:1px solid var(--line);
    border-radius:20px; padding:16px;
    display:flex; flex-direction:column; gap:14px;
    box-shadow:var(--shadow);
    transition:background .3s ease, border-color .3s ease;
  }
  .device-card.on.blue{ background:linear-gradient(135deg, var(--blue-1), var(--blue-2)); border-color:transparent; }
  .device-card.on.orange{ background:linear-gradient(135deg, var(--orange-1), var(--orange-2)); border-color:transparent; }
  .device-card.on.purple{ background:linear-gradient(135deg, var(--purple-1), var(--purple-2)); border-color:transparent; }

  .card-top{ display:flex; align-items:flex-start; justify-content:space-between; }
  .icon-circle{
    width:44px; height:44px; border-radius:13px;
    display:flex; align-items:center; justify-content:center;
    transition:background .3s ease;
  }
  .icon-circle svg{ width:22px; height:22px; fill:none; stroke-width:1.8; }
  .device-card.blue .icon-circle{ background:rgba(47,128,237,0.1); }
  .device-card.blue .icon-circle svg{ stroke:var(--blue-2); }
  .device-card.orange .icon-circle{ background:rgba(255,145,66,0.14); }
  .device-card.orange .icon-circle svg{ stroke:var(--orange-2); }
  .device-card.purple .icon-circle{ background:rgba(139,92,246,0.14); }
  .device-card.purple .icon-circle svg{ stroke:var(--purple-2); }
  .device-card.on .icon-circle{ background:rgba(255,255,255,0.25); }
  .device-card.on .icon-circle svg{ stroke:#fff; }

  .device-name{ font-family:'Poppins', sans-serif; font-weight:600; font-size:0.92rem; }
  .device-status{ font-size:0.74rem; color:var(--text-dim); margin-top:2px; }
  .device-card.on .device-status{ color:rgba(255,255,255,0.85); }

  .switch{ position:relative; width:42px; height:24px; flex-shrink:0; }
  .switch.small{ width:38px; height:22px; }
  .switch input{ opacity:0; width:0; height:0; position:absolute; }
  .switch .slider{
    position:absolute; inset:0; background:#D7DBE6; border-radius:999px;
    cursor:pointer; transition:background .25s ease;
  }
  .switch .slider:before{
    content:""; position:absolute; width:18px; height:18px; left:3px; top:3px;
    background:#fff; border-radius:50%; transition:transform .25s ease;
    box-shadow:0 1px 3px rgba(0,0,0,0.25);
  }
  .switch.small .slider:before{ width:16px; height:16px; }
  .switch input:checked + .slider{ background:var(--teal); }
  .switch input:checked + .slider:before{ transform:translateX(18px); }
  .device-card.on .switch .slider{ background:rgba(255,255,255,0.4); }
  .device-card.on .switch input:checked + .slider:before{ background:#fff; }

  .timer-row{ display:flex; align-items:center; gap:8px; }
  .timer-input{
    width:56px; background:var(--bg); border:1px solid var(--line);
    border-radius:8px; padding:8px 6px; color:var(--text);
    font-family:'Inter', sans-serif; font-size:0.8rem; text-align:center; outline:none;
  }
  .device-card.on .timer-input{ background:rgba(255,255,255,0.18); border-color:rgba(255,255,255,0.4); color:#fff; }
  .timer-input::placeholder{ color:var(--text-dim); }
  .device-card.on .timer-input::placeholder{ color:rgba(255,255,255,0.7); }
  .timer-btn{
    flex:1; background:rgba(0,0,0,0.05); border:none; color:var(--text);
    font-family:'Inter', sans-serif; font-weight:600; font-size:0.72rem;
    padding:9px 10px; border-radius:8px; cursor:pointer; white-space:nowrap;
  }
  .device-card.on .timer-btn{ background:rgba(255,255,255,0.25); color:#fff; }
  .timer-active{
    display:flex; align-items:center; justify-content:space-between;
    background:rgba(0,0,0,0.05); border-radius:8px; padding:9px 12px;
    font-size:0.76rem;
  }
  .device-card.on .timer-active{ background:rgba(255,255,255,0.2); color:#fff; }
  .timer-cancel{
    background:none; border:none; color:inherit; font-size:0.7rem;
    text-decoration:underline; cursor:pointer; padding:0; opacity:0.9;
  }

  /* ---- Automatización ---- */
  .schedule-list{ display:flex; flex-direction:column; gap:10px; margin-bottom:12px; }
  .schedule-item{
    display:flex; align-items:center; gap:12px;
    background:var(--card); border:1px solid var(--line);
    border-radius:14px; padding:12px 14px;
    box-shadow:var(--shadow);
  }
  .schedule-icon{
    width:36px; height:36px; border-radius:11px; flex-shrink:0;
    display:flex; align-items:center; justify-content:center;
  }
  .schedule-icon svg{ width:18px; height:18px; fill:none; stroke:#fff; stroke-width:1.8; }
  .schedule-icon.blue{ background:linear-gradient(135deg, var(--blue-1), var(--blue-2)); }
  .schedule-icon.orange{ background:linear-gradient(135deg, var(--orange-1), var(--orange-2)); }
  .schedule-icon.purple{ background:linear-gradient(135deg, var(--purple-1), var(--purple-2)); }
  .schedule-info{ flex:1; min-width:0; }
  .schedule-title{ font-family:'Poppins', sans-serif; font-weight:600; font-size:0.82rem; }
  .schedule-sub{ font-size:0.72rem; color:var(--text-dim); margin-top:2px; }
  .schedule-delete{
    background:none; border:none; color:var(--text-dim);
    font-size:1.15rem; line-height:1; cursor:pointer; padding:4px;
  }
  .schedule-empty{
    text-align:center; color:var(--text-dim); font-size:0.8rem;
    padding:14px 0;
  }

  .add-schedule-btn{
    width:100%; background:transparent; border:1.5px dashed var(--teal);
    color:var(--teal); font-family:'Poppins', sans-serif; font-weight:600; font-size:0.82rem;
    padding:12px; border-radius:14px; cursor:pointer;
  }

  .schedule-form{
    background:var(--card); border:1px solid var(--line);
    border-radius:16px; padding:16px; margin-top:10px;
    box-shadow:var(--shadow); display:flex; flex-direction:column; gap:12px;
  }
  .schedule-form label{ font-size:0.72rem; color:var(--text-dim); display:block; margin-bottom:6px; }
  .form-select, .form-input{
    width:100%; background:var(--bg); border:1px solid var(--line);
    border-radius:10px; padding:10px 12px; color:var(--text);
    font-family:'Inter', sans-serif; font-size:0.85rem; outline:none;
  }
  .form-select:focus, .form-input:focus{ border-color:var(--teal); }

  .days-picker{ display:flex; justify-content:space-between; gap:6px; }
  .day-chip{
    flex:1; aspect-ratio:1; border-radius:50%; border:1px solid var(--line);
    background:var(--bg); color:var(--text-dim); font-family:'Inter', sans-serif; font-weight:600;
    font-size:0.75rem; cursor:pointer; transition:.2s ease;
  }
  .day-chip.active{ background:var(--teal); border-color:var(--teal); color:#fff; }

  .action-toggle{ display:flex; gap:8px; }
  .action-btn{
    flex:1; padding:10px; border-radius:10px; border:1px solid var(--line);
    background:var(--bg); color:var(--text-dim); font-family:'Inter', sans-serif; font-weight:600;
    font-size:0.8rem; cursor:pointer; transition:.2s ease;
  }
  .action-btn.active{ background:var(--teal); border-color:var(--teal); color:#fff; }

  .form-buttons{ display:flex; gap:10px; margin-top:2px; }
  .btn-secondary{
    flex:1; background:transparent; border:1px solid var(--line); color:var(--text-dim);
    font-family:'Poppins', sans-serif; font-weight:600; font-size:0.8rem; padding:10px; border-radius:10px; cursor:pointer;
  }
  .btn-primary{
    flex:1; background:var(--teal); border:none; color:#fff;
    font-family:'Poppins', sans-serif; font-weight:600; font-size:0.8rem; padding:10px; border-radius:10px; cursor:pointer;
  }
</style>
</head>
<body>

<div class="app">

  <div class="topbar">
    <div>
      <div class="hello">Panel de Control</div>
      <div class="place">OSC Technology · Red local</div>
    </div>
    <button class="icon-btn" id="btnSettings" title="Ajustes">
      <svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.7 1.7 0 0 0 .34 1.87l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.7 1.7 0 0 0-1.87-.34 1.7 1.7 0 0 0-1 1.55V21a2 2 0 1 1-4 0v-.09a1.7 1.7 0 0 0-1-1.55 1.7 1.7 0 0 0-1.87.34l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.7 1.7 0 0 0 .34-1.87 1.7 1.7 0 0 0-1.55-1H3a2 2 0 1 1 0-4h.09a1.7 1.7 0 0 0 1.55-1 1.7 1.7 0 0 0-.34-1.87l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.7 1.7 0 0 0 1.87.34H9a1.7 1.7 0 0 0 1-1.55V3a2 2 0 1 1 4 0v.09a1.7 1.7 0 0 0 1 1.55 1.7 1.7 0 0 0 1.87-.34l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.7 1.7 0 0 0-.34 1.87V9a1.7 1.7 0 0 0 1.55 1H21a2 2 0 1 1 0 4h-.09a1.7 1.7 0 0 0-1.55 1Z"/></svg>
    </button>
  </div>

  <div class="status-chip">
    <span class="dot" id="dot"></span>
    <span id="statusText">Conectando…</span>
    <span class="sep">·</span>
    <span id="lastUpdate">--:--</span>
  </div>

  <div class="settings-drawer" id="settingsDrawer" hidden>
    <label>Dirección del ESP32</label>
    <div class="settings-row">
      <input type="text" id="ipInput" value="" placeholder="vacío = este mismo dispositivo">
      <button id="btnConectar">Conectar</button>
    </div>
    <div class="settings-row theme-row">
      <span>Modo oscuro</span>
      <label class="switch small">
        <input type="checkbox" id="toggleDark">
        <span class="slider"></span>
      </label>
    </div>
  </div>

  <div class="section-label">Dispositivos</div>

  <div class="devices-grid">

    <div class="device-card blue" id="cardBomba">
      <div class="card-top">
        <div class="icon-circle">
          <svg viewBox="0 0 24 24"><path d="M12 2v6M12 22c-4 0-7-2.7-7-6.5C5 11.5 8 8 12 3c4 5 7 8.5 7 12.5C19 19.3 16 22 12 22Z"/></svg>
        </div>
        <label class="switch">
          <input type="checkbox" id="toggleBomba">
          <span class="slider"></span>
        </label>
      </div>
      <div>
        <div class="device-name">Bomba de Agua</div>
        <div class="device-status" id="statusBomba">Apagada</div>
      </div>
      <div class="timer-row" id="timerRowBomba">
        <input type="number" min="1" class="timer-input" id="timerInputBomba" placeholder="min">
        <button class="timer-btn" id="timerBtnBomba">Iniciar temporizador</button>
      </div>
      <div class="timer-active" id="timerActiveBomba" hidden>
        <span>Apaga en <span id="timerCountBomba">--:--</span></span>
        <button class="timer-cancel" id="timerCancelBomba">Cancelar</button>
      </div>
    </div>

    <div class="device-card orange" id="cardLuz1">
      <div class="card-top">
        <div class="icon-circle">
          <svg viewBox="0 0 24 24"><circle cx="12" cy="10" r="6"/><path d="M9.5 20h5M10 22h4M9 16.5h6"/></svg>
        </div>
        <label class="switch">
          <input type="checkbox" id="toggleLuz1">
          <span class="slider"></span>
        </label>
      </div>
      <div>
        <div class="device-name">Luz 1</div>
        <div class="device-status" id="statusLuz1">Apagada</div>
      </div>
      <div class="timer-row" id="timerRowLuz1">
        <input type="number" min="1" class="timer-input" id="timerInputLuz1" placeholder="min">
        <button class="timer-btn" id="timerBtnLuz1">Iniciar temporizador</button>
      </div>
      <div class="timer-active" id="timerActiveLuz1" hidden>
        <span>Apaga en <span id="timerCountLuz1">--:--</span></span>
        <button class="timer-cancel" id="timerCancelLuz1">Cancelar</button>
      </div>
    </div>

    <div class="device-card purple" id="cardLuz2">
      <div class="card-top">
        <div class="icon-circle">
          <svg viewBox="0 0 24 24"><circle cx="12" cy="10" r="6"/><path d="M9.5 20h5M10 22h4M9 16.5h6"/></svg>
        </div>
        <label class="switch">
          <input type="checkbox" id="toggleLuz2">
          <span class="slider"></span>
        </label>
      </div>
      <div>
        <div class="device-name">Luz 2</div>
        <div class="device-status" id="statusLuz2">Apagada</div>
      </div>
      <div class="timer-row" id="timerRowLuz2">
        <input type="number" min="1" class="timer-input" id="timerInputLuz2" placeholder="min">
        <button class="timer-btn" id="timerBtnLuz2">Iniciar temporizador</button>
      </div>
      <div class="timer-active" id="timerActiveLuz2" hidden>
        <span>Apaga en <span id="timerCountLuz2">--:--</span></span>
        <button class="timer-cancel" id="timerCancelLuz2">Cancelar</button>
      </div>
    </div>

  </div>

  <div class="section-label" style="margin-top:24px;">Automatización</div>

  <div class="schedule-list" id="scheduleList">
    <div class="schedule-empty" id="scheduleEmpty">Aún no hay horarios programados.</div>
  </div>

  <button class="add-schedule-btn" id="btnMostrarForm">+ Agregar automatización</button>

  <div class="schedule-form" id="scheduleForm" hidden>
    <div>
      <label>Dispositivo</label>
      <select id="formDispositivo" class="form-select">
        <option value="bomba">Bomba de Agua</option>
        <option value="luz1">Luz 1</option>
        <option value="luz2">Luz 2</option>
      </select>
    </div>
    <div>
      <label>Hora</label>
      <input type="time" id="formHora" class="form-input" value="07:00">
    </div>
    <div>
      <label>Días</label>
      <div class="days-picker" id="daysPicker">
        <button type="button" class="day-chip" data-day="1">L</button>
        <button type="button" class="day-chip" data-day="2">M</button>
        <button type="button" class="day-chip" data-day="3">X</button>
        <button type="button" class="day-chip" data-day="4">J</button>
        <button type="button" class="day-chip" data-day="5">V</button>
        <button type="button" class="day-chip" data-day="6">S</button>
        <button type="button" class="day-chip" data-day="0">D</button>
      </div>
    </div>
    <div>
      <label>Acción</label>
      <div class="action-toggle" id="actionToggle">
        <button type="button" class="action-btn active" data-accion="1">Encender</button>
        <button type="button" class="action-btn" data-accion="0">Apagar</button>
      </div>
    </div>
    <div class="form-buttons">
      <button class="btn-secondary" id="btnCancelarForm">Cancelar</button>
      <button class="btn-primary" id="btnGuardarHorario">Guardar horario</button>
    </div>
  </div>

</div>

<script>
  const dot = document.getElementById('dot');
  const statusText = document.getElementById('statusText');
  const lastUpdate = document.getElementById('lastUpdate');
  const ipInput = document.getElementById('ipInput');
  let pollTimer = null;

  document.getElementById('btnSettings').addEventListener('click', () => {
    const drawer = document.getElementById('settingsDrawer');
    drawer.hidden = !drawer.hidden;
  });

  document.getElementById('toggleDark').addEventListener('change', (e) => {
    document.documentElement.setAttribute('data-theme', e.target.checked ? 'dark' : 'light');
  });

  function urlBase(){
    const val = ipInput.value.trim();
    if (!val) return ''; // vacío = mismo origen (recomendado cuando el panel lo sirve el propio ESP32)
    if (!/^https?:\/\//i.test(val)) return 'http://' + val;
    return val;
  }

  function marcarConectado(ok){
    dot.className = 'dot ' + (ok ? 'on' : 'err');
    statusText.textContent = ok ? 'En línea' : 'Sin conexión';
    lastUpdate.textContent = new Date().toLocaleTimeString('es-ES', {hour:'2-digit', minute:'2-digit'});
  }

  function formatoMMSS(seg){
    const m = Math.floor(seg / 60);
    const s = seg % 60;
    return String(m).padStart(2,'0') + ':' + String(s).padStart(2,'0');
  }

  const dispositivos = [
    { clave:'bomba', onLabel:'Encendida', offLabel:'Apagada' },
    { clave:'luz1',  onLabel:'Encendida', offLabel:'Apagada' },
    { clave:'luz2',  onLabel:'Encendida', offLabel:'Apagada' }
  ];

  function idSufijo(clave){
    return clave === 'bomba' ? 'Bomba' : (clave === 'luz1' ? 'Luz1' : 'Luz2');
  }

  function pintarEstado(data){
    dispositivos.forEach(d => {
      const suf = idSufijo(d.clave);
      const encendido = !!data[d.clave];
      const restante = data['restante' + suf] || 0;

      document.getElementById('card' + suf).classList.toggle('on', encendido);
      document.getElementById('toggle' + suf).checked = encendido;
      document.getElementById('status' + suf).textContent = encendido ? d.onLabel : d.offLabel;

      const timerRow = document.getElementById('timerRow' + suf);
      const timerActive = document.getElementById('timerActive' + suf);
      if (restante > 0) {
        timerRow.hidden = true;
        timerActive.hidden = false;
        document.getElementById('timerCount' + suf).textContent = formatoMMSS(restante);
      } else {
        timerRow.hidden = false;
        timerActive.hidden = true;
      }
    });
  }

  async function consultarEstado(){
    try{
      const res = await fetch(urlBase() + '/api/estado', { cache:'no-store' });
      if (!res.ok) throw new Error('bad response');
      const data = await res.json();
      marcarConectado(true);
      pintarEstado(data);
    }catch(e){
      marcarConectado(false);
    }
  }

  async function enviarComando(dispositivo, nuevoEstado, segundos){
    try{
      let url = urlBase() + '/api/' + dispositivo + '?estado=' + (nuevoEstado ? '1':'0');
      if (segundos) url += '&segundos=' + segundos;
      const res = await fetch(url, { cache:'no-store' });
      if (!res.ok) throw new Error('bad response');
      const data = await res.json();
      marcarConectado(true);
      pintarEstado(data);
    }catch(e){
      marcarConectado(false);
    }
  }

  dispositivos.forEach(d => {
    const suf = idSufijo(d.clave);
    document.getElementById('toggle' + suf).addEventListener('change', (e) => {
      enviarComando(d.clave, e.target.checked);
    });
    document.getElementById('timerBtn' + suf).addEventListener('click', () => {
      const min = parseFloat(document.getElementById('timerInput' + suf).value);
      if (!min || min <= 0) return;
      enviarComando(d.clave, true, Math.round(min * 60));
    });
    document.getElementById('timerCancel' + suf).addEventListener('click', () => {
      enviarComando(d.clave, true);
    });
  });

  function iniciarPolling(){
    if (pollTimer) clearInterval(pollTimer);
    consultarEstado();
    consultarHorarios();
    pollTimer = setInterval(consultarEstado, 3000);
  }

  document.getElementById('btnConectar').addEventListener('click', iniciarPolling);

  //Automatización 

  const nombresDispositivo = { bomba:'Bomba de Agua', luz1:'Luz 1', luz2:'Luz 2' };
  const colorDispositivo   = { bomba:'blue', luz1:'orange', luz2:'purple' };
  const letrasDias = ['D','L','M','X','J','V','S']; // indice 0=domingo ... 6=sabado

  const iconosDispositivo = {
    bomba:'<svg viewBox="0 0 24 24"><path d="M12 2v6M12 22c-4 0-7-2.7-7-6.5C5 11.5 8 8 12 3c4 5 7 8.5 7 12.5C19 19.3 16 22 12 22Z"/></svg>',
    luz1:'<svg viewBox="0 0 24 24"><circle cx="12" cy="10" r="6"/><path d="M9.5 20h5M10 22h4M9 16.5h6"/></svg>',
    luz2:'<svg viewBox="0 0 24 24"><circle cx="12" cy="10" r="6"/><path d="M9.5 20h5M10 22h4M9 16.5h6"/></svg>'
  };

  let diasSeleccionados = new Set();
  let accionSeleccionada = '1';

  document.querySelectorAll('.day-chip').forEach(btn => {
    btn.addEventListener('click', () => {
      const d = btn.dataset.day;
      btn.classList.toggle('active');
      if (btn.classList.contains('active')) diasSeleccionados.add(d);
      else diasSeleccionados.delete(d);
    });
  });

  document.querySelectorAll('.action-btn').forEach(btn => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('.action-btn').forEach(b => b.classList.remove('active'));
      btn.classList.add('active');
      accionSeleccionada = btn.dataset.accion;
    });
  });

  document.getElementById('btnMostrarForm').addEventListener('click', () => {
    document.getElementById('scheduleForm').hidden = false;
    document.getElementById('btnMostrarForm').hidden = true;
  });

  function cerrarFormulario(){
    document.getElementById('scheduleForm').hidden = true;
    document.getElementById('btnMostrarForm').hidden = false;
    document.querySelectorAll('.day-chip').forEach(b => b.classList.remove('active'));
    diasSeleccionados.clear();
  }
  document.getElementById('btnCancelarForm').addEventListener('click', cerrarFormulario);

  function diasStringDesdeSet(){
    let s = '';
    for (let d = 0; d < 7; d++) s += diasSeleccionados.has(String(d)) ? '1' : '0';
    return s;
  }

  document.getElementById('btnGuardarHorario').addEventListener('click', async () => {
    const dispositivo = document.getElementById('formDispositivo').value;
    const hora = document.getElementById('formHora').value;
    if (!hora || diasSeleccionados.size === 0) return;
    const [h, m] = hora.split(':');
    const diasStr = diasStringDesdeSet();
    try{
      const url = urlBase() + '/api/horario/agregar?dispositivo=' + dispositivo +
        '&hora=' + parseInt(h) + '&minuto=' + parseInt(m) +
        '&dias=' + diasStr + '&accion=' + accionSeleccionada;
      const res = await fetch(url, { cache:'no-store' });
      const data = await res.json();
      pintarHorarios(data);
      cerrarFormulario();
    }catch(e){}
  });

  function pintarHorarios(lista){
    const cont = document.getElementById('scheduleList');
    const vacio = document.getElementById('scheduleEmpty');
    cont.querySelectorAll('.schedule-item').forEach(el => el.remove());

    if (!lista || lista.length === 0){
      vacio.hidden = false;
      return;
    }
    vacio.hidden = true;

    lista.forEach(h => {
      const diasTxt = h.dias.split('').map((v,i) => v === '1' ? letrasDias[i] : '').filter(Boolean).join(' ');
      const item = document.createElement('div');
      item.className = 'schedule-item';
      item.innerHTML =
        '<div class="schedule-icon ' + colorDispositivo[h.dispositivo] + '">' + iconosDispositivo[h.dispositivo] + '</div>' +
        '<div class="schedule-info">' +
          '<div class="schedule-title">' + nombresDispositivo[h.dispositivo] + ' · ' + (h.accion ? 'Encender' : 'Apagar') + '</div>' +
          '<div class="schedule-sub">' + String(h.hora).padStart(2,'0') + ':' + String(h.minuto).padStart(2,'0') + ' · ' + diasTxt + '</div>' +
        '</div>' +
        '<label class="switch small">' +
          '<input type="checkbox" ' + (h.activo ? 'checked' : '') + ' data-id="' + h.id + '">' +
          '<span class="slider"></span>' +
        '</label>' +
        '<button class="schedule-delete" data-id="' + h.id + '">×</button>';
      cont.appendChild(item);
    });

    cont.querySelectorAll('.switch input').forEach(inp => {
      inp.addEventListener('change', async (e) => {
        const id = e.target.dataset.id;
        try{
          const res = await fetch(urlBase() + '/api/horario/activar?id=' + id + '&activo=' + (e.target.checked ? '1' : '0'), { cache:'no-store' });
          const data = await res.json();
          pintarHorarios(data);
        }catch(err){}
      });
    });

    cont.querySelectorAll('.schedule-delete').forEach(btn => {
      btn.addEventListener('click', async (e) => {
        const id = e.currentTarget.dataset.id;
        try{
          const res = await fetch(urlBase() + '/api/horario/eliminar?id=' + id, { cache:'no-store' });
          const data = await res.json();
          pintarHorarios(data);
        }catch(err){}
      });
    });
  }

  async function consultarHorarios(){
    try{
      const res = await fetch(urlBase() + '/api/horarios', { cache:'no-store' });
      const data = await res.json();
      pintarHorarios(data);
    }catch(e){}
  }

  iniciarPolling();
</script>

</body>
</html>

)HIDROHTML";

WebServer server(80);
Preferences prefs;

struct Rele {
  uint8_t pin;
  bool estado;
  unsigned long apagadoEn; //en que debe apagarse temporizador
};

Rele bomba = { PIN_BOMBA, false, 0 };
Rele luz1  = { PIN_LUZ1,  false, 0 };
Rele luz2  = { PIN_LUZ2,  false, 0 };

struct Horario {
  bool usado;
  bool activo;
  uint8_t dispositivo;   // 0 bomba, 1 luz1, 2 luz2
  uint8_t hora;
  uint8_t minuto;
  bool dias[7];           // 0=domingo 6=sabado
  bool accion;             // true=encender, false=apagar
  long ultimoEjecutado;    
};

Horario horarios[MAX_HORARIOS];
unsigned long ultimoChequeoHorarios = 0;
unsigned long ultimoChequeoWifi = 0;
const unsigned long INTERVALO_CHEQUEO_WIFI = 10000; // revisa WiFi cada 10s para que siga actualizado
int diaUltimoReinicio = -1; // evita reiniciar más de una vez el mismo día

//Utilidades

void setCORS() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "*");
}

Rele* punteroRele(uint8_t idx){
  if (idx == 0) return &bomba;
  if (idx == 1) return &luz1;
  if (idx == 2) return &luz2;
  return nullptr;
}

int indiceDispositivo(String nombre){
  if (nombre == "bomba") return 0;
  if (nombre == "luz1")  return 1;
  if (nombre == "luz2")  return 2;
  return -1;
}

String nombreDispositivo(uint8_t idx){
  if (idx == 0) return "bomba";
  if (idx == 1) return "luz1";
  return "luz2";
}

void guardarHorarios(){
  prefs.begin("hidro", false);
  prefs.putBytes("horarios", horarios, sizeof(horarios));
  prefs.end();
}

void cargarHorarios(){
  prefs.begin("hidro", true);
  if (prefs.getBytesLength("horarios") == sizeof(horarios)) {
    prefs.getBytes("horarios", horarios, sizeof(horarios));
  }
  prefs.end();
}

//Estado de relés

unsigned long restanteSeg(Rele &r) {
  if (!r.estado || r.apagadoEn == 0) return 0;
  long ms = (long)(r.apagadoEn - millis());
  if (ms <= 0) return 0;
  return ms / 1000;
}

void enviarEstado() {
  setCORS();
  String json = "{";
  json += "\"bomba\":" + String(bomba.estado ? "true" : "false") + ",";
  json += "\"luz1\":"  + String(luz1.estado  ? "true" : "false") + ",";
  json += "\"luz2\":"  + String(luz2.estado  ? "true" : "false") + ",";
  json += "\"restanteBomba\":" + String(restanteSeg(bomba)) + ",";
  json += "\"restanteLuz1\":"  + String(restanteSeg(luz1))  + ",";
  json += "\"restanteLuz2\":"  + String(restanteSeg(luz2));
  json += "}";
  server.send(200, "application/json", json);
}

void procesarRele(Rele &r) {
  if (server.hasArg("estado")) {
    bool nuevo = server.arg("estado") == "1";
    r.estado = nuevo;
    digitalWrite(r.pin, nuevo ? RELE_ON : RELE_OFF);
    if (nuevo && server.hasArg("segundos")) {
      long seg = server.arg("segundos").toInt();
      r.apagadoEn = seg > 0 ? millis() + (unsigned long)seg * 1000UL : 0;
    } else {
      r.apagadoEn = 0;
    }
  }
  enviarEstado();
}

void handleBomba()  { setCORS(); procesarRele(bomba); }
void handleLuz1()   { setCORS(); procesarRele(luz1); }
void handleLuz2()   { setCORS(); procesarRele(luz2); }
void handleEstado() { enviarEstado(); }
void handleRoot()   { server.send_P(200, "text/html", PAGINA_HTML); }
void handleOptions(){ setCORS(); server.send(204); }

void handleSalud() {
  setCORS();
  String json = "{";
  json += "\"heapLibre\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"uptimeSeg\":" + String(millis() / 1000) + ",";
  json += "\"wifiConectado\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + ",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

//Automatizaciones

String jsonHorarios() {
  String json = "[";
  bool primero = true;
  for (int i = 0; i < MAX_HORARIOS; i++) {
    if (!horarios[i].usado) continue;
    if (!primero) json += ",";
    primero = false;
    String dias = "";
    for (int d = 0; d < 7; d++) dias += horarios[i].dias[d] ? "1" : "0";
    json += "{";
    json += "\"id\":" + String(i) + ",";
    json += "\"dispositivo\":\"" + nombreDispositivo(horarios[i].dispositivo) + "\",";
    json += "\"hora\":" + String(horarios[i].hora) + ",";
    json += "\"minuto\":" + String(horarios[i].minuto) + ",";
    json += "\"dias\":\"" + dias + "\",";
    json += "\"accion\":" + String(horarios[i].accion ? "true" : "false") + ",";
    json += "\"activo\":" + String(horarios[i].activo ? "true" : "false");
    json += "}";
  }
  json += "]";
  return json;
}

void handleHorarios() { setCORS(); server.send(200, "application/json", jsonHorarios()); }

void handleHorarioAgregar() {
  setCORS();
  if (!server.hasArg("dispositivo") || !server.hasArg("hora") || !server.hasArg("minuto") ||
      !server.hasArg("dias") || !server.hasArg("accion")) {
    server.send(400, "application/json", "{\"error\":\"faltan parametros\"}");
    return;
  }
  int idx = indiceDispositivo(server.arg("dispositivo"));
  String diasStr = server.arg("dias");
  if (idx < 0 || diasStr.length() != 7) {
    server.send(400, "application/json", "{\"error\":\"parametros invalidos\"}");
    return;
  }
  int slot = -1;
  for (int i = 0; i < MAX_HORARIOS; i++) {
    if (!horarios[i].usado) { slot = i; break; }
  }
  if (slot == -1) {
    server.send(400, "application/json", "{\"error\":\"limite de horarios alcanzado\"}");
    return;
  }
  horarios[slot].usado = true;
  horarios[slot].activo = true;
  horarios[slot].dispositivo = idx;
  horarios[slot].hora = server.arg("hora").toInt();
  horarios[slot].minuto = server.arg("minuto").toInt();
  for (int d = 0; d < 7; d++) horarios[slot].dias[d] = diasStr.charAt(d) == '1';
  horarios[slot].accion = server.arg("accion") == "1";
  horarios[slot].ultimoEjecutado = -1;
  guardarHorarios();
  server.send(200, "application/json", jsonHorarios());
}

void handleHorarioEliminar() {
  setCORS();
  if (!server.hasArg("id")) { server.send(400, "application/json", "{\"error\":\"falta id\"}"); return; }
  int id = server.arg("id").toInt();
  if (id >= 0 && id < MAX_HORARIOS) { horarios[id].usado = false; guardarHorarios(); }
  server.send(200, "application/json", jsonHorarios());
}

void handleHorarioActivar() {
  setCORS();
  if (!server.hasArg("id") || !server.hasArg("activo")) {
    server.send(400, "application/json", "{\"error\":\"parametros\"}");
    return;
  }
  int id = server.arg("id").toInt();
  if (id >= 0 && id < MAX_HORARIOS && horarios[id].usado) {
    horarios[id].activo = server.arg("activo") == "1";
    guardarHorarios();
  }
  server.send(200, "application/json", jsonHorarios());
}

void revisarConexionWifi() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi desconectado, reintentando...");
    WiFi.disconnect();
    WiFi.begin(ssid, password);
    unsigned long inicio = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - inicio < 15000) {
      delay(300);
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("WiFi reconectado. IP: ");
      Serial.println(WiFi.localIP());
    } else {
      Serial.println("No se pudo reconectar WiFi, se reintentará.");
    }
  }
}

// Reinicio de mantenimiento: solo una vez al día, a las 4:00am, y solo si
// nada está encendido en ese momento (para no cortar la bomba o luces a medias).
void revisarReinicioProgramado() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 5)) return;
  if (timeinfo.tm_hour == 4 && timeinfo.tm_min == 0 && diaUltimoReinicio != timeinfo.tm_yday) {
    if (!bomba.estado && !luz1.estado && !luz2.estado) {
      diaUltimoReinicio = timeinfo.tm_yday;
      Serial.println("Reinicio programado de mantenimiento...");
      delay(500);
      ESP.restart();
    }
  }
}

void aplicarAccion(uint8_t dispositivo, bool encender) {
  Rele* r = punteroRele(dispositivo);
  if (!r) return;
  r->estado = encender;
  digitalWrite(r->pin, encender ? RELE_ON : RELE_OFF);
  r->apagadoEn = 0;
}

void revisarHorarios() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 5)) return;
  long minutoActual = time(nullptr) / 60;
  for (int i = 0; i < MAX_HORARIOS; i++) {
    if (!horarios[i].usado || !horarios[i].activo) continue;
    if (horarios[i].hora == timeinfo.tm_hour &&
        horarios[i].minuto == timeinfo.tm_min &&
        horarios[i].dias[timeinfo.tm_wday] &&
        horarios[i].ultimoEjecutado != minutoActual) {
      horarios[i].ultimoEjecutado = minutoActual;
      aplicarAccion(horarios[i].dispositivo, horarios[i].accion);
    }
  }
}

// Setup / Loop 

void setup() {
  Serial.begin(115200);

  pinMode(bomba.pin, OUTPUT); digitalWrite(bomba.pin, RELE_OFF);
  pinMode(luz1.pin,  OUTPUT); digitalWrite(luz1.pin,  RELE_OFF);
  pinMode(luz2.pin,  OUTPUT); digitalWrite(luz2.pin,  RELE_OFF);

  cargarHorarios();

  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP asignada: ");
  Serial.println(WiFi.localIP());

  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, ntpServer);

  if (MDNS.begin("hidrocontrol")) {
    Serial.println("mDNS activo: http://hidrocontrol.local"); //Pagina web del panel de control
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/estado", HTTP_GET, handleEstado);
  server.on("/api/salud",  HTTP_GET, handleSalud);
  server.on("/api/bomba",  HTTP_GET, handleBomba);
  server.on("/api/luz1",   HTTP_GET, handleLuz1);
  server.on("/api/luz2",   HTTP_GET, handleLuz2);
  server.on("/api/bomba",  HTTP_OPTIONS, handleOptions);
  server.on("/api/luz1",   HTTP_OPTIONS, handleOptions);
  server.on("/api/luz2",   HTTP_OPTIONS, handleOptions);

  server.on("/api/horarios",         HTTP_GET, handleHorarios);
  server.on("/api/horario/agregar",  HTTP_GET, handleHorarioAgregar);
  server.on("/api/horario/eliminar", HTTP_GET, handleHorarioEliminar);
  server.on("/api/horario/activar",  HTTP_GET, handleHorarioActivar);
  server.on("/api/horarios",         HTTP_OPTIONS, handleOptions);
  server.on("/api/horario/agregar",  HTTP_OPTIONS, handleOptions);
  server.on("/api/horario/eliminar", HTTP_OPTIONS, handleOptions);
  server.on("/api/horario/activar",  HTTP_OPTIONS, handleOptions);

  server.begin();
  Serial.println("Servidor web iniciado.");
}

void loop() {
  server.handleClient();

  unsigned long ahora = millis();

  if (bomba.estado && bomba.apagadoEn != 0 && ahora >= bomba.apagadoEn) {
    bomba.estado = false; bomba.apagadoEn = 0;
    digitalWrite(bomba.pin, RELE_OFF);
  }
  if (luz1.estado && luz1.apagadoEn != 0 && ahora >= luz1.apagadoEn) {
    luz1.estado = false; luz1.apagadoEn = 0;
    digitalWrite(luz1.pin, RELE_OFF);
  }
  if (luz2.estado && luz2.apagadoEn != 0 && ahora >= luz2.apagadoEn) {
    luz2.estado = false; luz2.apagadoEn = 0;
    digitalWrite(luz2.pin, RELE_OFF);
  }

  if (ahora - ultimoChequeoHorarios >= 1000) {
    ultimoChequeoHorarios = ahora;
    revisarHorarios();
    revisarReinicioProgramado();
  }

  if (ahora - ultimoChequeoWifi >= INTERVALO_CHEQUEO_WIFI) {
    ultimoChequeoWifi = ahora;
    revisarConexionWifi();
  }
}
