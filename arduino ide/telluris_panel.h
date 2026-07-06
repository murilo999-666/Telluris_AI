// Painel web Telluris AI — temas claro/escuro, gauges, clima
// v3.1 — CE calibrada em mS/cm (K=3,5607, compensação 2%/°C)
#ifndef TELLURIS_PANEL_H
#define TELLURIS_PANEL_H

const char HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="pt-BR" data-theme="dark">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Telluris AI</title>
<style>
font-family: system-ui, sans-serif;

*{margin:0;padding:0;box-sizing:border-box}

html[data-theme="dark"]{
  --g:#3ecf6e;--ge:#1a8c47;--gd:#0d4a26;
  --y:#f0b429;--r:#e05c5c;--p:#8b5cf6;--sky:#38bdf8;
  --bg:#080e0b;--bg2:#0f1a14;--bg3:#162010;
  --s:rgba(255,255,255,.045);--s2:rgba(255,255,255,.07);
  --b:rgba(255,255,255,.09);--b2:rgba(255,255,255,.14);
  --t:#e2f0e8;--m:rgba(226,240,232,.45);--m2:rgba(226,240,232,.65);
  --sh:0 1px 3px rgba(0,0,0,.4),0 8px 32px rgba(0,0,0,.3);
  --sh2:0 0 0 1px rgba(62,207,110,.15),0 8px 32px rgba(62,207,110,.08);
  --gauge-bg:rgba(255,255,255,.04);--input-bg:rgba(255,255,255,.06);
  --pulse:rgba(62,207,110,.25)
}
html[data-theme="light"]{
  --g:#16a34a;--ge:#15803d;--gd:#dcfce7;
  --y:#d97706;--r:#dc2626;--p:#7c3aed;--sky:#0284c7;
  --bg:#f0f7f3;--bg2:#ffffff;--bg3:#e8f5ee;
  --s:#ffffff;--s2:#f8fdf9;--b:rgba(22,163,74,.1);--b2:rgba(22,163,74,.18);
  --t:#0f2d1a;--m:rgba(15,45,26,.5);--m2:rgba(15,45,26,.7);
  --sh:0 1px 3px rgba(0,0,0,.06),0 8px 24px rgba(22,163,74,.08);
  --sh2:0 0 0 1px rgba(22,163,74,.2),0 8px 24px rgba(22,163,74,.1);
  --gauge-bg:#eef7f2;--input-bg:#f4fbf7;
  --pulse:rgba(22,163,74,.2)
}

body{
  font-family:'Inter',system-ui,-apple-system,sans-serif;
  background:var(--bg);color:var(--t);min-height:100vh;
  transition:background .4s,color .4s;
  -webkit-font-smoothing:antialiased
}

/* ── Layout ─────────────────────────────────────────── */
.wrap{max-width:520px;margin:0 auto;padding:20px 16px 80px}

/* ── Topbar ──────────────────────────────────────────── */
.topbar{display:flex;align-items:center;justify-content:space-between;margin-bottom:6px;padding:0 2px}
.logo-wrap{display:flex;align-items:center;gap:10px;flex:1;justify-content:center}
.logo-mark{width:28px;height:28px;flex-shrink:0}
.logo-text{font-size:18px;font-weight:800;letter-spacing:-.5px;
  background:linear-gradient(135deg,var(--g) 0%,#6ee7a0 100%);
  -webkit-background-clip:text;-webkit-text-fill-color:transparent}
.theme-btn{
  width:40px;height:40px;border-radius:12px;border:1px solid var(--b);
  background:var(--s);cursor:pointer;box-shadow:var(--sh);
  display:flex;align-items:center;justify-content:center;
  transition:transform .2s,background .3s,border-color .3s;color:var(--m2)
}
.theme-btn:hover{transform:scale(1.06);background:var(--s2)}
.theme-btn svg{width:18px;height:18px;transition:opacity .3s}
.sub{text-align:center;font-size:11px;color:var(--m);margin-bottom:20px;letter-spacing:.04em;text-transform:uppercase;font-weight:500}

/* ── Cards ───────────────────────────────────────────── */
.card{
  background:var(--s);border:1px solid var(--b);border-radius:18px;
  padding:18px;margin-bottom:12px;box-shadow:var(--sh);
  transition:background .3s,border-color .3s;
  animation:fadeUp .35s ease both
}
@keyframes fadeUp{
  from{opacity:0;transform:translateY(10px)}
  to{opacity:1;transform:translateY(0)}
}
.card:nth-child(1){animation-delay:.05s}
.card:nth-child(2){animation-delay:.1s}
.card:nth-child(3){animation-delay:.15s}
.card:nth-child(4){animation-delay:.2s}
.card:nth-child(5){animation-delay:.25s}

.card-title{
  font-size:12px;font-weight:600;text-transform:uppercase;letter-spacing:.06em;
  color:var(--m2);margin-bottom:14px;display:flex;align-items:center;gap:8px
}
.card-title .ic{width:14px;height:14px;opacity:.7;flex-shrink:0}
.card-title .chip{margin-left:auto}

/* ── Gauge grid ──────────────────────────────────────── */
.sensor-grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:10px}
.gauge{
  text-align:center;padding:14px 8px 12px;
  background:var(--gauge-bg);border-radius:14px;border:1px solid var(--b);
  transition:border-color .3s,box-shadow .3s;position:relative;overflow:hidden
}
.gauge::before{
  content:'';position:absolute;inset:0;border-radius:14px;
  background:linear-gradient(135deg,rgba(255,255,255,.03) 0%,transparent 60%);
  pointer-events:none
}
.gauge-ring{position:relative;width:80px;height:80px;margin:0 auto 8px}
.gauge-ring svg{transform:rotate(-90deg);width:80px;height:80px}
.gauge-ring .track{fill:none;stroke:var(--b2);stroke-width:6}
.gauge-ring .fill{
  fill:none;stroke-width:6;stroke-linecap:round;
  transition:stroke-dashoffset .9s cubic-bezier(.4,0,.2,1),stroke .4s ease
}
.gauge-ico{width:20px;height:20px;margin:0 auto 4px;opacity:.75}
.gauge-ico svg{width:20px;height:20px}
.gauge-lbl{font-size:10px;color:var(--m);margin-bottom:2px;font-weight:500;letter-spacing:.03em}
.gauge-val{font-size:16px;font-weight:700;font-variant-numeric:tabular-nums;font-family:'JetBrains Mono',monospace}
.green{color:var(--g)}.yellow{color:var(--y)}.red{color:var(--r)}.gray{color:var(--m)}

/* ── CE row ──────────────────────────────────────────── */
.ce-row{
  display:flex;align-items:center;gap:12px;padding:12px 14px;
  background:var(--gauge-bg);border-radius:12px;margin-top:10px;border:1px solid var(--b)
}
.ce-icon{width:20px;height:20px;opacity:.7;flex-shrink:0}
.ce-info{flex:1}
.ce-label{font-size:11px;color:var(--m);display:flex;align-items:center;gap:6px;margin-bottom:4px}
.ce-val{font-size:14px;font-weight:700;font-family:'JetBrains Mono',monospace;margin-bottom:4px}
.ce-bar-w{width:100%;background:var(--b2);border-radius:99px;height:4px}
.ce-bar{height:4px;border-radius:99px;transition:width 1s cubic-bezier(.4,0,.2,1),background .6s}
.ce-sub{font-size:10px;color:var(--m);margin-top:4px}

/* ── Chart ───────────────────────────────────────────── */
.chart-wrap{
  background:var(--gauge-bg);border-radius:12px;padding:12px;
  border:1px solid var(--b);margin-top:10px
}
.chart-lbl{font-size:10px;color:var(--m);margin-bottom:8px;font-weight:500;letter-spacing:.03em;text-transform:uppercase}
canvas#chartSolo{width:100%;height:68px;display:block}

/* ── Alertas ─────────────────────────────────────────── */
.alertas-box{margin-bottom:12px}
.alerta-item{
  font-size:12px;line-height:1.55;padding:10px 14px;border-radius:12px;
  margin-bottom:8px;border:1px solid;display:flex;align-items:flex-start;gap:10px
}
.alerta-dot{width:7px;height:7px;border-radius:50%;flex-shrink:0;margin-top:4px}
.alerta-critico{background:rgba(224,92,92,.1);border-color:rgba(224,92,92,.3);color:var(--r)}
.alerta-critico .alerta-dot{background:var(--r);box-shadow:0 0 6px var(--r)}
.alerta-aviso{background:rgba(240,180,41,.08);border-color:rgba(240,180,41,.25);color:var(--y)}
.alerta-aviso .alerta-dot{background:var(--y)}
.alerta-info{background:rgba(56,189,248,.08);border-color:rgba(56,189,248,.2);color:var(--sky)}
.alerta-info .alerta-dot{background:var(--sky)}
.alerta-ok{
  font-size:12px;color:var(--g);padding:10px 14px;border-radius:12px;
  background:rgba(62,207,110,.07);border:1px solid rgba(62,207,110,.2);
  display:flex;align-items:center;gap:8px
}
.alerta-ok::before{content:'';width:7px;height:7px;border-radius:50%;background:var(--g);flex-shrink:0;animation:pulse-dot 2s ease infinite}
@keyframes pulse-dot{
  0%,100%{box-shadow:0 0 0 0 var(--pulse)}
  50%{box-shadow:0 0 0 6px transparent}
}

/* ── Clima ───────────────────────────────────────────── */
.clima-hero{
  display:flex;align-items:center;gap:14px;padding:14px 16px;
  background:linear-gradient(135deg,rgba(56,189,248,.1),rgba(62,207,110,.07));
  border-radius:14px;border:1px solid var(--b);margin-bottom:12px
}
.clima-ico{font-size:44px;line-height:1;flex-shrink:0}
.clima-hero-info{flex:1}
.clima-temp{font-size:30px;font-weight:800;line-height:1;font-family:'JetBrains Mono',monospace;letter-spacing:-1px}
.clima-desc{font-size:12px;color:var(--m2);margin-top:3px}
.clima-meta{font-size:11px;color:var(--m);margin-top:6px;display:flex;gap:10px;flex-wrap:wrap}
.clima-meta span{display:flex;align-items:center;gap:4px}
.meta-ic{width:12px;height:12px;opacity:.6}
.horas-tit{font-size:10px;font-weight:600;color:var(--m);margin:12px 0 8px;text-transform:uppercase;letter-spacing:.06em}
.horas-scroll{display:flex;gap:7px;overflow-x:auto;padding-bottom:6px;-webkit-overflow-scrolling:touch;scrollbar-width:none}
.horas-scroll::-webkit-scrollbar{display:none}
.hora-c{
  flex:0 0 54px;text-align:center;padding:8px 4px;
  background:var(--gauge-bg);border-radius:10px;border:1px solid var(--b);font-size:10px
}
.hora-c .h-t{font-weight:700;font-size:11px;font-family:'JetBrains Mono',monospace}
.hora-c .h-ico{font-size:16px;margin:3px 0}
.hora-c .h-ch{color:var(--sky);font-size:9px;margin-top:2px}
.hora-c.chuva-alta{border-color:rgba(56,189,248,.3);background:rgba(56,189,248,.07)}
.clima-dias{display:grid;grid-template-columns:repeat(7,1fr);gap:4px}
.dia-c{text-align:center;padding:7px 2px;background:var(--gauge-bg);border-radius:9px;border:1px solid var(--b);font-size:10px}
.dia-c.hoje{border-color:rgba(56,189,248,.35);background:rgba(56,189,248,.08)}
.dia-c .d-ico{font-size:16px;margin:2px 0}
.dia-c .d-max{font-weight:700;font-size:11px;font-family:'JetBrains Mono',monospace}
.dia-c .d-min{color:var(--m);font-size:10px}
.dia-c .d-ch{font-size:9px;color:var(--sky);margin-top:1px}
.dica-clima{
  font-size:12px;line-height:1.65;padding:10px 14px;border-radius:10px;
  background:rgba(62,207,110,.07);border:1px solid rgba(62,207,110,.18);
  color:var(--g);margin-top:10px
}

/* ── Forms ───────────────────────────────────────────── */
.lbl{font-size:11px;color:var(--m2);margin-bottom:5px;font-weight:500}
select,input{
  width:100%;background:var(--input-bg);color:var(--t);
  border:1px solid var(--b);border-radius:10px;padding:10px 12px;
  font-size:13px;margin-bottom:8px;outline:none;
  font-family:'Inter',system-ui,sans-serif;
  transition:border-color .2s,box-shadow .2s
}
select:focus,input:focus{border-color:var(--ge);box-shadow:0 0 0 3px rgba(62,207,110,.12)}
select{-webkit-appearance:none;appearance:none}
select option{background:var(--bg2);color:var(--t)}

.info-box{
  background:rgba(62,207,110,.06);border:1px solid rgba(62,207,110,.18);
  border-radius:10px;padding:10px 14px;font-size:12px;color:var(--g);
  margin-bottom:8px;line-height:1.7;font-family:'JetBrains Mono',monospace
}

/* ── Buttons ─────────────────────────────────────────── */
button{
  width:100%;border:none;border-radius:11px;padding:12px;margin-top:6px;
  font-size:13px;font-weight:600;cursor:pointer;
  transition:transform .15s,opacity .15s,box-shadow .2s;
  font-family:'Inter',system-ui,sans-serif;letter-spacing:.01em
}
button:hover:not(:disabled){transform:translateY(-1px)}
button:active:not(:disabled){transform:translateY(0)}
button:disabled{opacity:.35;cursor:not-allowed;transform:none}
.btn-p{background:linear-gradient(135deg,var(--ge),var(--g));color:#fff;box-shadow:0 4px 16px rgba(62,207,110,.25)}
.btn-p:hover:not(:disabled){box-shadow:0 6px 20px rgba(62,207,110,.35)}
.btn-stop{background:linear-gradient(135deg,#7a1a1a,#b91c1c);color:#fff}
.btn-s{background:linear-gradient(135deg,#1e4a8a,#2563eb);color:#fff}
.btn-ia{background:linear-gradient(135deg,#5b21b6,var(--p));color:#fff;box-shadow:0 4px 16px rgba(139,92,246,.25)}
.btn-ia:hover:not(:disabled){box-shadow:0 6px 20px rgba(139,92,246,.35)}
.btn-sm{padding:9px 12px;font-size:12px;margin-top:0;width:auto}

/* ── Chips ───────────────────────────────────────────── */
.chip{display:inline-flex;align-items:center;gap:4px;font-size:10px;font-weight:600;padding:3px 9px;border-radius:99px;letter-spacing:.03em}
.chip-ok{background:rgba(62,207,110,.12);color:var(--g);border:1px solid rgba(62,207,110,.25)}
.chip-err{background:rgba(224,92,92,.12);color:var(--r);border:1px solid rgba(224,92,92,.25)}
.chip-wait{background:rgba(240,180,41,.1);color:var(--y);border:1px solid rgba(240,180,41,.22)}
.chip-live{background:rgba(62,207,110,.12);color:var(--g);border:1px solid rgba(62,207,110,.25)}
.chip-live::before{content:'';width:5px;height:5px;border-radius:50%;background:var(--g);animation:pulse-dot 2s ease infinite}

/* ── WiFi status ─────────────────────────────────────── */
.wifi-st{margin-top:10px;text-align:center}

/* ── IA box ──────────────────────────────────────────── */
.ia-box{
  margin-top:12px;background:rgba(139,92,246,.08);
  border:1px solid rgba(139,92,246,.2);border-radius:12px;
  padding:14px;font-size:13px;line-height:1.75;white-space:pre-wrap;min-height:52px;
  transition:background .3s
}
.ia-box.load{color:var(--m);font-style:italic;position:relative}
.ia-box.load::after{
  content:'';position:absolute;bottom:14px;left:14px;
  width:80px;height:2px;background:var(--b2);border-radius:99px;overflow:hidden
}
.ia-box.load::before{
  content:'';position:absolute;bottom:14px;left:14px;
  width:30px;height:2px;background:var(--p);border-radius:99px;
  animation:scan .9s ease infinite;z-index:1
}
@keyframes scan{
  0%{transform:translateX(0)}
  100%{transform:translateX(50px)}
}

/* ── Histórico ───────────────────────────────────────── */
.hist-box{
  background:var(--s);border:1px solid var(--b);border-radius:18px;
  padding:18px;margin-bottom:12px;max-height:280px;overflow-y:auto;
  box-shadow:var(--sh);scrollbar-width:thin;scrollbar-color:var(--b) transparent
}
.hist-box::-webkit-scrollbar{width:4px}
.hist-box::-webkit-scrollbar-thumb{background:var(--b2);border-radius:99px}
.hist-box h2{
  font-size:11px;font-weight:600;text-transform:uppercase;letter-spacing:.06em;
  color:var(--m2);margin-bottom:12px;display:flex;align-items:center;gap:7px;width:100%
}
.hist-box h2 .ic{width:13px;height:13px;opacity:.6}
.item-l{
  background:var(--gauge-bg);border-radius:10px;padding:10px 12px;
  margin-bottom:6px;font-size:12px;border-left:2px solid var(--ge);
  animation:fadeUp .2s ease both
}
.item-l b{font-size:10px;color:var(--m);display:block;margin-bottom:4px;font-family:'JetBrains Mono',monospace}
.vals{display:flex;gap:8px;flex-wrap:wrap}
.vt{
  font-weight:600;font-size:11px;padding:2px 7px;background:var(--b);
  border-radius:6px;font-family:'JetBrains Mono',monospace
}
.item-ia{
  background:rgba(139,92,246,.06);border-radius:10px;padding:11px 12px;
  margin-bottom:6px;font-size:12px;border-left:2px solid var(--p);
  line-height:1.7;white-space:pre-wrap;animation:fadeUp .2s ease both
}
.item-ia b{font-size:10px;color:var(--m);display:block;margin-bottom:4px;font-family:'JetBrains Mono',monospace}
.vazio{color:var(--m);font-size:12px;text-align:center;padding:12px 0}

/* ── Status monitoramento ────────────────────────────── */
.status-mon{
  display:flex;justify-content:space-between;
  background:rgba(139,92,246,.07);border-radius:10px;
  padding:12px 14px;margin-bottom:8px;border:1px solid rgba(139,92,246,.15)
}
.status-mon-lbl{font-size:10px;color:var(--m);text-transform:uppercase;letter-spacing:.04em;margin-bottom:4px}
.status-mon-val{font-size:22px;font-weight:800;font-family:'JetBrains Mono',monospace}
.prox-info{font-size:11px;color:var(--m);text-align:center;margin-top:6px;font-family:'JetBrains Mono',monospace}
.config-row{display:flex;gap:8px}
.config-row input,.config-row button{flex:1;margin-bottom:0}

/* ── Footer ──────────────────────────────────────────── */
.footer{text-align:center;font-size:10px;color:var(--m);margin-top:10px;letter-spacing:.04em}
.footer span{color:var(--g);font-weight:600}

/* ── Overlay de configurações ────────────────────────── */
.cfg-backdrop{position:fixed;inset:0;background:rgba(0,0,0,.65);z-index:100;
  opacity:0;pointer-events:none;transition:opacity .25s}
.cfg-backdrop.open{opacity:1;pointer-events:all}
.cfg-panel{
  position:fixed;bottom:0;left:0;right:0;max-height:85vh;overflow-y:auto;
  background:var(--bg2);border-radius:20px 20px 0 0;z-index:101;
  padding:0 16px 32px;
  box-shadow:0 -4px 32px rgba(0,0,0,.4);
  transform:translateY(100%);transition:transform .3s cubic-bezier(.4,0,.2,1);
  scrollbar-width:thin;scrollbar-color:var(--b) transparent
}
.cfg-panel::-webkit-scrollbar{width:4px}
.cfg-panel::-webkit-scrollbar-thumb{background:var(--b2);border-radius:99px}
.cfg-panel.open{transform:translateY(0)}
.cfg-drag{width:36px;height:4px;background:var(--b2);border-radius:99px;margin:12px auto 16px}
.cfg-header{display:flex;align-items:center;justify-content:space-between;margin-bottom:16px}
.cfg-title{font-size:14px;font-weight:700;letter-spacing:-.3px;color:var(--t);display:flex;align-items:center;gap:8px}
.cfg-close{width:32px;height:32px;border-radius:10px;border:1px solid var(--b);
  background:var(--s);cursor:pointer;display:flex;align-items:center;justify-content:center;
  color:var(--m2);transition:background .2s}
.cfg-close:hover{background:var(--s2)}
.cfg-section{margin-bottom:20px}
</style>
</head>
<body>
<div class="wrap">

<!-- Topbar -->
<div class="topbar">
  <button type="button" class="theme-btn" id="btnTheme" onclick="toggleTema()" title="Alternar tema">
    <svg id="icSol" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" style="display:none"><circle cx="12" cy="12" r="5"/><line x1="12" y1="1" x2="12" y2="3"/><line x1="12" y1="21" x2="12" y2="23"/><line x1="4.22" y1="4.22" x2="5.64" y2="5.64"/><line x1="18.36" y1="18.36" x2="19.78" y2="19.78"/><line x1="1" y1="12" x2="3" y2="12"/><line x1="21" y1="12" x2="23" y2="12"/><line x1="4.22" y1="19.78" x2="5.64" y2="18.36"/><line x1="18.36" y1="5.64" x2="19.78" y2="4.22"/></svg>
    <svg id="icLua" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M21 12.79A9 9 0 1111.21 3 7 7 0 0021 12.79z"/></svg>
  </button>
  <div class="logo-wrap">
    <svg class="logo-mark" viewBox="0 0 28 28" fill="none">
      <circle cx="14" cy="14" r="13" fill="url(#lg1)" opacity=".15"/>
      <path d="M14 4 C9 4 5 8 5 13 C5 17 7.5 20.5 11 22 L14 24 L17 22 C20.5 20.5 23 17 23 13 C23 8 19 4 14 4Z" fill="url(#lg1)" opacity=".25"/>
      <ellipse cx="14" cy="18" rx="6" ry="3" fill="url(#lg1)" opacity=".4"/>
      <circle cx="14" cy="14" r="3.5" fill="url(#lg1)"/>
      <defs><linearGradient id="lg1" x1="5" y1="4" x2="23" y2="24" gradientUnits="userSpaceOnUse"><stop stop-color="#3ecf6e"/><stop offset="1" stop-color="#6ee7a0"/></linearGradient></defs>
    </svg>
    <div class="logo-text">Telluris AI</div>
  </div>
  <button type="button" class="theme-btn" id="btnCfg" onclick="abrirConfig()" title="Configurações" style="position:relative">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" style="width:18px;height:18px"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83-2.83l.06-.06A1.65 1.65 0 0 0 4.68 15a1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 2.83-2.83l.06.06A1.65 1.65 0 0 0 9 4.68a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 2.83l-.06.06A1.65 1.65 0 0 0 19.4 9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg>
    <span id="cfgDot" style="display:none;width:7px;height:7px;background:var(--g);border-radius:50%;position:absolute;top:7px;right:7px;box-shadow:0 0 0 2px var(--bg)"></span>
  </button>
</div>
<div class="sub">Monitoramento Agrícola · ESP32</div>

<!-- Alertas globais -->
<div id="alertasGlobal" class="alertas-box" style="display:none"></div>

<!-- Card Sensores -->
<div class="card">
  <div class="card-title">
    <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="2" y="3" width="20" height="14" rx="2"/><line x1="8" y1="21" x2="16" y2="21"/><line x1="12" y1="17" x2="12" y2="21"/></svg>
    Painel dos Sensores
    <span class="chip chip-live" id="chipAtualizacao">ao vivo</span>
  </div>
  <div class="sensor-grid">
    <!-- Umidade Solo -->
    <div class="gauge" id="g-us">
      <div class="gauge-ico">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M12 2 C12 2 5 10 5 15 a7 7 0 0 0 14 0 C19 10 12 2 12 2z"/></svg>
      </div>
      <div class="gauge-ring"><svg viewBox="0 0 80 80"><circle class="track" cx="40" cy="40" r="32"/><circle class="fill" id="ring-us" cx="40" cy="40" r="32" stroke="var(--g)" stroke-dasharray="201.1" stroke-dashoffset="201.1"/></svg></div>
      <div class="gauge-lbl">Umidade Solo</div>
      <div class="gauge-val gray" id="val-us">—</div>
    </div>
    <!-- Temp Solo -->
    <div class="gauge" id="g-ts">
      <div class="gauge-ico">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M14 14.76V3.5a2.5 2.5 0 0 0-5 0v11.26a4.5 4.5 0 1 0 5 0z"/></svg>
      </div>
      <div class="gauge-ring"><svg viewBox="0 0 80 80"><circle class="track" cx="40" cy="40" r="32"/><circle class="fill" id="ring-ts" cx="40" cy="40" r="32" stroke="var(--g)" stroke-dasharray="201.1" stroke-dashoffset="201.1"/></svg></div>
      <div class="gauge-lbl">Temp. Solo</div>
      <div class="gauge-val gray" id="val-ts">—</div>
    </div>
    <!-- Temp Ar -->
    <div class="gauge" id="g-ta">
      <div class="gauge-ico">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M17.5 19H9a7 7 0 1 1 6.71-9h1.79a4.5 4.5 0 1 1 0 9z"/></svg>
      </div>
      <div class="gauge-ring"><svg viewBox="0 0 80 80"><circle class="track" cx="40" cy="40" r="32"/><circle class="fill" id="ring-ta" cx="40" cy="40" r="32" stroke="var(--g)" stroke-dasharray="201.1" stroke-dashoffset="201.1"/></svg></div>
      <div class="gauge-lbl">Temp. Ar</div>
      <div class="gauge-val gray" id="val-ta">—</div>
    </div>
    <!-- Umidade Ar -->
    <div class="gauge" id="g-ua">
      <div class="gauge-ico">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M1 4v6h6"/><path d="M23 20v-6h-6"/><path d="M20.49 9A9 9 0 0 0 5.64 5.64L1 10M23 14l-4.64 4.36A9 9 0 0 1 3.51 15"/></svg>
      </div>
      <div class="gauge-ring"><svg viewBox="0 0 80 80"><circle class="track" cx="40" cy="40" r="32"/><circle class="fill" id="ring-ua" cx="40" cy="40" r="32" stroke="var(--g)" stroke-dasharray="201.1" stroke-dashoffset="201.1"/></svg></div>
      <div class="gauge-lbl">Umidade Ar</div>
      <div class="gauge-val gray" id="val-ua">—</div>
    </div>
  </div>
  <!-- CE -->
  <div class="ce-row">
    <div class="ce-icon">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><polyline points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"/></svg>
    </div>
    <div class="ce-info">
      <div class="ce-label">Condutividade Elétrica (CE) <span class="chip chip-ok" style="font-size:9px;padding:2px 7px">calibrado</span></div>
      <div class="ce-val gray" id="ceVal">—</div>
      <div class="ce-bar-w"><div class="ce-bar" id="ceBar" style="width:0%"></div></div>
      <div class="ce-sub">Condutividade a 25°C · K=3,5607 · compensação térmica 2%/°C · método: curva linear como fallback</div>
    </div>
  </div>
  <!-- Chart -->
  <div class="chart-wrap">
    <div class="chart-lbl">Tendência — umidade do solo</div>
    <canvas id="chartSolo"></canvas>
  </div>
  <button class="btn-p" onclick="lerAgora()" style="margin-top:12px">
    <svg style="width:13px;height:13px;vertical-align:-2px;margin-right:6px" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><polyline points="1 4 1 10 7 10"/><path d="M3.51 15a9 9 0 1 0 .49-3.6"/></svg>
    Ler Agora
  </button>
</div>

<!-- Card Clima -->
<div class="card" id="cardClima">
  <div class="card-title">
    <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M17.5 19H9a7 7 0 1 1 6.71-9h1.79a4.5 4.5 0 1 1 0 9z"/></svg>
    Previsão do Tempo
    <span class="chip chip-err" id="chipClima">offline</span>
  </div>
  <div class="lbl">Localização</div>
  <div class="config-row">
    <input type="text" id="cidadeClima" placeholder="Ex: Foz do Iguaçu, Curitiba...">
    <button class="btn-sm btn-s" onclick="salvarCidadeClima()">Salvar</button>
  </div>
  <div id="climaConteudo">
    <div class="vazio" id="climaVazio">Conecte à internet para ver a previsão.</div>
  </div>
</div>

<!-- Card Configurar Monitoramento -->
<div class="card">
  <div class="card-title">
    <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="3"/><path d="M19.07 4.93a10 10 0 0 1 0 14.14M4.93 4.93a10 10 0 0 0 0 14.14"/></svg>
    Configurar Monitoramento
  </div>
  <div class="lbl">Intervalo entre leituras</div>
  <select id="selIntervalo" onchange="atualizarInfo()">
    <option value="5">A cada 5 minutos</option>
    <option value="10">A cada 10 minutos</option>
    <option value="15">A cada 15 minutos</option>
    <option value="30">A cada 30 minutos</option>
    <option value="60" selected>A cada 1 hora</option>
    <option value="120">A cada 2 horas</option>
    <option value="240">A cada 4 horas</option>
    <option value="480">A cada 8 horas</option>
  </select>
  <div class="lbl">Duração total</div>
  <select id="selDuracao" onchange="atualizarInfo()">
    <option value="1">1 hora</option>
    <option value="2">2 horas</option>
    <option value="4">4 horas</option>
    <option value="6">6 horas</option>
    <option value="12">12 horas</option>
    <option value="24" selected>24 horas</option>
    <option value="48">48 horas</option>
    <option value="72">72 horas</option>
    <option value="168">7 dias</option>
  </select>
  <div class="info-box" id="infoBox">Carregando...</div>
  <button class="btn-p" id="btnIniciar" onclick="iniciarMonitoramento()">Iniciar Monitoramento</button>
  <button class="btn-stop" id="btnParar" onclick="pararMonitoramento()" style="display:none">Parar Monitoramento</button>
</div>

<!-- Card Status Monitoramento -->
<div class="card" id="cardStatus" style="display:none">
  <div class="card-title">
    <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><line x1="22" y1="12" x2="2" y2="12"/><path d="M5.45 5.11L2 12v6a2 2 0 0 0 2 2h16a2 2 0 0 0 2-2v-6l-3.45-6.89A2 2 0 0 0 16.76 4H7.24a2 2 0 0 0-1.79 1.11z"/><line x1="6" y1="16" x2="6.01" y2="16"/><line x1="10" y1="16" x2="10.01" y2="16"/></svg>
    Status do Monitoramento
  </div>
  <div class="status-mon">
    <div><div class="status-mon-lbl">Leituras realizadas</div><div class="status-mon-val" id="stLeituras">0/0</div></div>
    <div style="text-align:right"><div class="status-mon-lbl">CE atual</div><div class="status-mon-val" id="stCE">—</div></div>
  </div>
  <div class="prox-info" id="proxInfo">—</div>
</div>

<!-- Card Internet -->
<div class="card">
  <div class="card-title">
    <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M1.42 9a16 16 0 0 1 21.16 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg>
    Conexão Wi-Fi
  </div>
  <input type="text" id="ssid" placeholder="Nome da rede">
  <input type="password" id="senha" placeholder="Senha">
  <button class="btn-s" onclick="conectar()">Conectar</button>
  <div class="wifi-st"><span class="chip chip-err" id="wifiChip">Sem conexão</span></div>
</div>

<!-- Card IA -->
<div class="card">
  <div class="card-title">
    <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><polygon points="12 2 15.09 8.26 22 9.27 17 14.14 18.18 21.02 12 17.77 5.82 21.02 7 14.14 2 9.27 8.91 8.26 12 2"/></svg>
    Análise com IA
  </div>
  <button class="btn-ia" id="btnIA" disabled onclick="analisarIA()">Analisar — histórico + clima</button>
  <div class="ia-box load" id="iaBox">Conecte à internet para ativar a análise.</div>
</div>

<!-- Histórico -->
<div class="hist-box">
  <h2>
    <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><polyline points="22 12 18 12 15 21 9 3 6 12 2 12"/></svg>
    Histórico de Leituras
    <button class="btn-sm btn-stop" onclick="limparHistoricoConfirmar()" style="margin-top:0;margin-left:auto;padding:4px 10px;font-size:10px;width:auto;border-radius:8px;line-height:1.4">Limpar tudo</button>
  </h2>
  <div id="histL"><div class="vazio">Nenhuma leitura registrada.</div></div>
</div>
<div class="hist-box">
  <h2>
    <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><polygon points="12 2 15.09 8.26 22 9.27 17 14.14 18.18 21.02 12 17.77 5.82 21.02 7 14.14 2 9.27 8.91 8.26 12 2"/></svg>
    Análises de IA
  </h2>
  <div id="histIA"><div class="vazio">Nenhuma análise salva.</div></div>
</div>

<div class="footer">Telluris AI · <span>2026</span> · ESP32 v3</div>
</div>

<!-- Overlay de configurações -->
<div class="cfg-backdrop" id="cfgBackdrop" onclick="fecharConfig()"></div>
<div class="cfg-panel" id="cfgPanel">
  <div class="cfg-drag"></div>
  <div class="cfg-header">
    <div class="cfg-title">
      <svg style="width:15px;height:15px;opacity:.7" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83-2.83l.06-.06A1.65 1.65 0 0 0 4.68 15a1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 2.83-2.83l.06.06A1.65 1.65 0 0 0 9 4.68a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 2.83l-.06.06A1.65 1.65 0 0 0 19.4 9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg>
      Configurações
    </div>
    <button class="cfg-close" onclick="fecharConfig()">
      <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><line x1="18" y1="6" x2="6" y2="18"/><line x1="6" y1="6" x2="18" y2="18"/></svg>
    </button>
  </div>
  <div class="cfg-section">
    <div class="card-title" style="margin-bottom:12px">
      <svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M21 2l-2 2m-7.61 7.61a5.5 5.5 0 1 1-7.778 7.778 5.5 5.5 0 0 1 7.777-7.777zm0 0L15.5 7.5m0 0l3 3L22 7l-3-3m-3.5 3.5L19 4"/></svg>
      Chaves de API
    </div>
    <div class="info-box" id="apiStatus" style="margin-bottom:10px">verificando...</div>
    <div class="lbl">Chave NVIDIA (opcional)</div>
    <input type="password" id="apiNvidia" placeholder="nvapi-...">
    <div class="lbl">Chave Google Gemini (opcional)</div>
    <input type="password" id="apiGemini" placeholder="AIza...">
    <button class="btn-s" onclick="salvarChavesApi()">Salvar chaves</button>
    <div class="ce-sub" style="margin-top:8px">As chaves ficam só no dispositivo (NVS) e nunca no código. Revogue chaves antigas que já estiveram expostas.</div>
  </div>
</div>

<script>
const CIRC=201.1;
let intervaloAtual=60,monitorando=false,timerStatus,timerClima;
let ultimoClima=null,leiturasChart=[];

/* ── Segurança: token CSRF (X-Auth-Token) ───────────────── */
let CSRF='';
async function carregarToken(){
  try{const r=await fetch('/csrf');const d=await r.json();CSRF=d.token||'';}catch(e){CSRF='';}
}
// Cabeçalhos para rotas protegidas (JSON + token)
function authHeaders(extra){
  const h=Object.assign({'X-Auth-Token':CSRF},extra||{});
  return h;
}
// Escapa texto para inserir no DOM com segurança (evita XSS de conteúdo externo)
function escHtml(s){const d=document.createElement('div');d.textContent=(s==null?'':String(s));return d.innerHTML;}

/* ── Tema ─────────────────────────────────────────────── */
function toggleTema(){
  const h=document.documentElement;
  const next=h.getAttribute('data-theme')==='dark'?'light':'dark';
  h.setAttribute('data-theme',next);
  localStorage.setItem('telluris-theme',next);
  atualizarIconeTema(next);
  desenharGraficoSolo();
}
function atualizarIconeTema(t){
  document.getElementById('icSol').style.display=t==='dark'?'block':'none';
  document.getElementById('icLua').style.display=t==='dark'?'none':'block';
}
function initTema(){
  const s=localStorage.getItem('telluris-theme')||'dark';
  document.documentElement.setAttribute('data-theme',s);
  atualizarIconeTema(s);
}

/* ── Clima — WMO codes ────────────────────────────────── */
function wmoIcon(c){const m={0:'☀️',1:'🌤',2:'⛅',3:'☁️',45:'🌫',48:'🌫',51:'🌦',53:'🌦',55:'🌧',61:'🌧',63:'🌧',65:'🌧',80:'🌦',95:'⛈',96:'⛈',99:'⛈'};return m[c]||'🌡'}
function wmoDesc(c){const m={0:'Céu limpo',1:'Quase limpo',2:'Parcialmente nublado',3:'Nublado',45:'Neblina',51:'Garoa',61:'Chuva fraca',63:'Chuva',65:'Chuva forte',80:'Pancadas',95:'Tempestade'};return m[c]||'Variável'}

/* ── Helpers de valor ─────────────────────────────────── */
function valido(v){return v!==null&&v!==undefined&&!isNaN(v)&&v>-900}
// número formatado com sufixo, ou null se inválido (firmware manda null)
function fmtNum(v,casas,suf){return valido(v)?(parseFloat(v).toFixed(casas)+(suf||'')):null}

/* ── Gauges ───────────────────────────────────────────── */
function setGauge(id,valFmt,pct,cor){
  const el=document.getElementById('val-'+id);
  const ring=document.getElementById('ring-'+id);
  // valFmt null = leitura inválida → mostra "Erro" e zera o anel
  if(valFmt===null||pct===null||pct===undefined){
    el.textContent=valFmt===null?'Erro':'—';
    el.className='gauge-val '+(valFmt===null?'red':'gray');
    ring.style.strokeDashoffset=CIRC;
    ring.style.stroke=valFmt===null?'#e05c5c':'var(--b2)';
    return;
  }
  el.textContent=valFmt;el.className='gauge-val '+cor;
  const off=CIRC-(Math.min(100,Math.max(0,pct))/100)*CIRC;
  ring.style.strokeDashoffset=off;
  ring.style.stroke=cor==='red'?'#e05c5c':cor==='yellow'?'#f0b429':'#3ecf6e';
}

function exibirSensores(d){
  const us=d.umidSolo,ts=d.tempSolo,ta=d.tempAr,ua=d.umidAr;
  // DS18B20 (solo) tem resolução de 0,1°C; DHT11 (ar) só 1°C/1% → inteiros
  setGauge('us',fmtNum(us,1,'%'),us,us<30?'red':us<60?'yellow':'green');
  setGauge('ts',fmtNum(ts,1,'°C'),valido(ts)?Math.min(100,((ts+5)/45)*100):null,ts>35?'red':ts<10?'yellow':'green');
  setGauge('ta',fmtNum(ta,0,'°C'),valido(ta)?Math.min(100,((ta+5)/45)*100):null,ta>35?'red':ta<10?'yellow':'green');
  setGauge('ua',fmtNum(ua,0,'%'),ua,ua>85?'yellow':'green');
  if(d.ce!==undefined)exibirCE(d.ce);
}

function exibirCE(ce){
  const v=parseFloat(ce);
  const el=document.getElementById('ceVal'),bar=document.getElementById('ceBar');
  if(!valido(ce)||isNaN(v)||v<0){
    el.textContent='—';el.className='ce-val gray';
    bar.style.width='0%';bar.style.background='var(--b2)';
    return;
  }
  // Faixas agronômicas para mS/cm a 25°C:
  //   < 0,5 : solo pobre em sais (risco de deficiência mineral)
  //  0,5–1,5: faixa ideal para a maioria das hortaliças
  //  1,5–2,5: atenção — solo salino moderado
  //   > 2,5 : crítico — risco de estresse osmótico nas raízes
  let cor='green', desc='Ideal';
  if(v<0.5){cor='yellow';desc='Baixo';}
  else if(v<=1.5){cor='green';desc='Ideal';}
  else if(v<=2.5){cor='yellow';desc='Atenção';}
  else{cor='red';desc='Crítico';}
  el.textContent=v.toFixed(2)+' mS/cm  ·  '+desc;
  el.className='ce-val '+cor;
  // Barra: escala 0–5 mS/cm (acima de 5 = 100 %)
  const pct=Math.min(v/5.0*100,100).toFixed(0);
  bar.style.width=pct+'%';
  bar.style.background=cor==='red'?'#e05c5c':cor==='yellow'?'#f0b429':'#8b5cf6';
}

/* ── Gráfico ──────────────────────────────────────────── */
function desenharGraficoSolo(){
  const c=document.getElementById('chartSolo');if(!c)return;
  const ctx=c.getContext('2d'),w=c.offsetWidth||300,h=68;
  c.width=w*devicePixelRatio;c.height=h*devicePixelRatio;
  ctx.scale(devicePixelRatio,devicePixelRatio);
  const data=leiturasChart.slice(-30);
  if(data.length<2){ctx.clearRect(0,0,w,h);return}
  const pad=8,mn=Math.min(...data)-5,mx=Math.max(...data)+5;
  const dark=document.documentElement.getAttribute('data-theme')==='dark';
  const pts=data.map((v,i)=>({
    x:pad+(i/(data.length-1))*(w-2*pad),
    y:h-pad-((v-mn)/(mx-mn||1))*(h-2*pad)
  }));
  ctx.clearRect(0,0,w,h);
  /* area */
  ctx.beginPath();
  ctx.moveTo(pts[0].x,pts[0].y);
  for(let i=1;i<pts.length;i++){
    const cp=(pts[i-1].x+pts[i].x)/2;
    ctx.bezierCurveTo(cp,pts[i-1].y,cp,pts[i].y,pts[i].x,pts[i].y);
  }
  ctx.lineTo(pts[pts.length-1].x,h-pad);
  ctx.lineTo(pts[0].x,h-pad);
  ctx.closePath();
  const grad=ctx.createLinearGradient(0,0,0,h);
  grad.addColorStop(0,dark?'rgba(62,207,110,.3)':'rgba(22,163,74,.2)');
  grad.addColorStop(1,'transparent');
  ctx.fillStyle=grad;ctx.fill();
  /* linha */
  ctx.beginPath();
  ctx.moveTo(pts[0].x,pts[0].y);
  for(let i=1;i<pts.length;i++){
    const cp=(pts[i-1].x+pts[i].x)/2;
    ctx.bezierCurveTo(cp,pts[i-1].y,cp,pts[i].y,pts[i].x,pts[i].y);
  }
  ctx.strokeStyle=dark?'#3ecf6e':'#16a34a';ctx.lineWidth=2;
  ctx.lineJoin='round';ctx.stroke();
  /* ponto final */
  const lp=pts[pts.length-1];
  ctx.beginPath();ctx.arc(lp.x,lp.y,3.5,0,Math.PI*2);
  ctx.fillStyle=dark?'#3ecf6e':'#16a34a';ctx.fill();
}

function atualizarInfo(){
  const interv=+document.getElementById('selIntervalo').value;
  const duracao=+document.getElementById('selDuracao').value;
  intervaloAtual=interv;
  const leituras=Math.floor((duracao*60)/interv);
  document.getElementById('infoBox').innerHTML=`${leituras} leituras em ${duracao}h`;
}

/* ── Alertas ──────────────────────────────────────────── */
function renderAlertas(d){
  const box=document.getElementById('alertasGlobal');
  if(!d||!d.ok||!d.alertas||!d.alertas.length){
    if(d&&d.ok){
      box.style.display='block';
      box.innerHTML='<div class="alerta-ok">Nenhum alerta crítico — condições normais para manejo.</div>';
    }else{box.style.display='none';box.innerHTML=''}
    return;
  }
  box.style.display='block';
  let h='';
  d.alertas.forEach(al=>{
    const n=al.nivel||'aviso';
    const cls=n==='critico'?'alerta-critico':n==='info'?'alerta-info':'alerta-aviso';
    h+='<div class="alerta-item '+cls+'"><span class="alerta-dot"></span>'+al.msg+'</div>';
  });
  if(d.umidSolo>=0)h+='<div style="font-size:10px;color:var(--m);margin-top:4px;font-family:\'JetBrains Mono\',monospace">Umidade considerada: '+d.umidSolo.toFixed(0)+'%</div>';
  box.innerHTML=h;
}

/* ── Irrigação ────────────────────────────────────────── */
function umidSoloAtual(){
  const v=parseFloat(document.getElementById('val-us').textContent);
  return isNaN(v)?(ultimoClima&&ultimoClima.umidSolo>=0?ultimoClima.umidSolo:50):v;
}

function dicaIrrigacao(clima,umidSolo){
  if(!clima||!clima.dias||!clima.dias.length)return '';
  const chuvaAmanha=(clima.dias[1]&&clima.dias[1].chuva)||0;
  const chuvaHoje=(clima.dias[0]&&clima.dias[0].chuva)||0;
  const l=[];
  if(chuvaAmanha>=5||chuvaHoje>=8)l.push('Chuva prevista — reduza ou adie a irrigação.');
  else if(chuvaAmanha>=1)l.push('Possível chuva — irrigue com moderação.');
  if(umidSolo<30&&!chuvaAmanha)l.push('Solo seco — irrigação recomendada.');
  else if(umidSolo>80)l.push('Solo muito úmido — evite irrigar.');
  if(clima.atual&&clima.atual.temp>35)l.push('Calor intenso — irrigue ao entardecer.');
  return l.length?l.join(' '):'Condições estáveis para o manejo usual.';
}

/* ── Render clima ─────────────────────────────────────── */
function renderClima(d){
  ultimoClima=d;
  const chip=document.getElementById('chipClima');
  if(!d.ok){
    chip.className='chip chip-err';chip.textContent='indisponível';
    document.getElementById('climaConteudo').innerHTML='<div class="vazio">'+
      (d.erro==='sem_internet'?'Conecte o Wi-Fi à internet.':'Não foi possível carregar a previsão.')+'</div>';
    renderAlertas(null);return;
  }
  chip.className='chip chip-ok';chip.textContent=d.cidade||'ok';
  renderAlertas(d);
  const a=d.atual||{};
  const us=d.umidSolo>=0?d.umidSolo:umidSoloAtual();
  let html='<div class="clima-hero"><div class="clima-ico">'+wmoIcon(a.codigo)+'</div><div class="clima-hero-info">';
  html+='<div class="clima-temp">'+(a.temp!=null?a.temp.toFixed(0)+'°C':'—')+'</div>';
  html+='<div class="clima-desc">'+wmoDesc(a.codigo)+(d.cidade?' · '+d.cidade:'')+'</div>';
  html+='<div class="clima-meta">';
  html+='<span><svg class="meta-ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M12 2 C12 2 5 10 5 15 a7 7 0 0 0 14 0 C19 10 12 2 12 2z"/></svg>'+((a.umid!=null)?a.umid.toFixed(0)+'%':'—')+'</span>';
  html+='<span><svg class="meta-ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M9.59 4.59A2 2 0 1 1 11 8H2m10.59 11.41A2 2 0 1 0 14 16H2m15.73-8.27A2.5 2.5 0 1 1 19.5 12H2"/></svg>'+((a.vento!=null)?a.vento.toFixed(0)+' km/h':'—')+'</span>';
  html+='<span><svg class="meta-ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><line x1="8" y1="6" x2="8" y2="2"/><line x1="16" y1="6" x2="16" y2="2"/><path d="M2 12h20M2 7h20M2 17h20M2 22h20"/></svg>'+((a.chuva!=null)?a.chuva.toFixed(1)+' mm':'0 mm')+'</span>';
  html+='</div></div></div>';

  if(d.horas&&d.horas.length){
    html+='<div class="horas-tit">Próximas 24 horas</div><div class="horas-scroll">';
    d.horas.forEach(h=>{
      const chuvaAlta=(h.prob>=50||h.chuva>=0.8);
      html+='<div class="hora-c'+(chuvaAlta?' chuva-alta':'')+'">';
      html+='<div class="h-t">'+h.hora+'</div><div class="h-ico">'+wmoIcon(h.codigo)+'</div>';
      html+='<div>'+h.temp.toFixed(0)+'°</div>';
      html+='<div class="h-ch">'+(h.prob>0?h.prob.toFixed(0)+'%':'')+
        (h.chuva>0?' '+h.chuva.toFixed(1)+'mm':'')+'</div></div>';
    });
    html+='</div>';
  }

  if(d.dias&&d.dias.length){
    html+='<div class="horas-tit">Próximos 7 dias</div><div class="clima-dias">';
    d.dias.forEach((dia,i)=>{
      html+='<div class="dia-c'+(i===0?' hoje':'')+'"><div>'+dia.dia+'</div><div class="d-ico">'+wmoIcon(dia.codigo)+'</div>';
      html+='<div class="d-max">'+dia.max.toFixed(0)+'°</div><div class="d-min">'+dia.min.toFixed(0)+'°</div>';
      html+='<div class="d-ch">'+(dia.chuva>0?dia.chuva.toFixed(0)+'mm':'—')+'</div></div>';
    });
    html+='</div>';
  }
  html+='<div class="dica-clima">'+dicaIrrigacao(d,us)+'</div>';
  document.getElementById('climaConteudo').innerHTML=html;
}

/* ── Ações ────────────────────────────────────────────── */
async function lerAgora(){
  const chip=document.getElementById('chipAtualizacao');
  chip.className='chip chip-wait';chip.textContent='lendo...';
  try{
    const r=await fetch('/sensores',{headers:authHeaders()});const d=await r.json();
    exibirSensores(d);
    if(valido(d.umidSolo)){leiturasChart.push(parseFloat(d.umidSolo));desenharGraficoSolo();}
    adicionarLeituraUI(d);
    chip.textContent='atualizado';chip.className='chip chip-ok';
    const w=document.getElementById('wifiChip');
    if(w&&w.classList.contains('chip-ok'))await carregarClima();
  }catch(e){chip.className='chip chip-err';chip.textContent='erro'}
}

// Monta a linha de uma leitura tratando valores nulos e escapando o horário.
// Ar (DHT11) sem casas decimais; solo (DS18B20) com 1 casa.
function htmlLeitura(h,us,ts,ta,ua,ce){
  const cel=(v,casas,suf,lbl)=>`<span class="vt">${valido(v)?parseFloat(v).toFixed(casas)+suf:'—'} ${lbl}</span>`;
  const celCE=`<span class="vt">CE ${valido(ce)?parseFloat(ce).toFixed(2)+' mS/cm':'—'}</span>`;
  return `<b>${escHtml(h)}</b><div class="vals">`+
    cel(us,1,'%','solo')+cel(ts,1,'°C','solo')+
    cel(ta,0,'°C','ar')+cel(ua,0,'%','ar')+celCE+`</div>`;
}

function adicionarLeituraUI(d){
  const divL=document.getElementById('histL');
  const vazio=divL.querySelector('.vazio');if(vazio)vazio.remove();
  const agora=new Date();
  const hora=String(agora.getDate()).padStart(2,'0')+'/'+String(agora.getMonth()+1).padStart(2,'0')
    +' '+String(agora.getHours()).padStart(2,'0')+':'+String(agora.getMinutes()).padStart(2,'0');
  const item=document.createElement('div');item.className='item-l';
  item.innerHTML=htmlLeitura(hora,d.umidSolo,d.tempSolo,d.tempAr,d.umidAr,d.ce);
  divL.prepend(item);
}

async function carregarClima(){
  const chip=document.getElementById('chipClima');
  chip.className='chip chip-wait';chip.textContent='carregando';
  try{
    const r=await fetch('/previsao');const d=await r.json();
    renderClima(d);
  }catch(e){renderClima({ok:false})}
}

async function salvarCidadeClima(){
  const cidade=document.getElementById('cidadeClima').value.trim();
  if(!cidade){alert('Digite o nome da cidade.');return}
  localStorage.setItem('telluris-cidade',cidade);
  try{
    await fetch('/config-clima',{method:'POST',headers:authHeaders({'Content-Type':'application/json'}),
      body:JSON.stringify({cidade})});
    await carregarClima();
  }catch(e){alert('Erro ao salvar localização.');}
}

async function conectar(){
  const ssid=document.getElementById('ssid').value.trim();
  const senha=document.getElementById('senha').value;
  if(!ssid||!senha){alert('Preencha rede e senha.');return}
  const chip=document.getElementById('wifiChip');
  chip.className='chip chip-wait';chip.textContent='conectando...';
  try{
    const r=await fetch('/conectar-wifi',{method:'POST',headers:authHeaders({'Content-Type':'application/json'}),
      body:JSON.stringify({ssid,senha})});
    const d=await r.json();
    if(d.ok){
      chip.className='chip chip-ok';chip.textContent=d.ip;
      document.getElementById('btnIA').disabled=false;
      document.getElementById('ssid').value='';document.getElementById('senha').value='';
      await carregarClima();
      clearInterval(timerClima);timerClima=setInterval(carregarClima,30*60*1000);
    }else{chip.className='chip chip-err';chip.textContent='Falha na conexão'}
  }catch(e){chip.className='chip chip-err';chip.textContent='Erro'}
}

async function verificarWifi(){
  try{
    const r=await fetch('/wifi-status');const d=await r.json();
    const chip=document.getElementById('wifiChip');
    if(d.conectado){
      chip.className='chip chip-ok';chip.textContent=d.ip;
      document.getElementById('btnIA').disabled=false;
      document.getElementById('iaBox').textContent='Pronto para analisar.';
      carregarClima();
      clearInterval(timerClima);timerClima=setInterval(carregarClima,30*60*1000);
    }
  }catch(e){}
}

async function analisarIA(){
  const box=document.getElementById('iaBox'),btn=document.getElementById('btnIA');
  box.className='ia-box load';box.textContent='Analisando dados...';btn.disabled=true;
  try{
    const r=await fetch('/ia',{method:'POST',headers:authHeaders({'Content-Type':'application/json'}),body:'{}'});
    if(r.ok){const d=await r.json();if(d.resposta){
      box.className='ia-box';box.textContent=d.resposta;btn.disabled=false;return}}
    else{const d=await r.json().catch(()=>({}));
      if(d.erro==='sem_chave_api'){box.className='ia-box';
        box.textContent='Configure uma chave de API (NVIDIA ou Gemini) no cartão "Chaves de API" para usar a análise online. Mostrando análise local:\n\n'+regrasLocais();
        btn.disabled=false;return}}
  }catch(e){}
  box.className='ia-box';box.textContent=regrasLocais();btn.disabled=false;
}

function regrasLocais(){
  const us=parseFloat(document.getElementById('val-us').textContent)||50;
  const l=[];
  if(us<25)l.push('Solo seco — irrigue.');
  else if(us<50)l.push('Umidade baixa.');
  else if(us>80)l.push('Solo encharcado.');
  else l.push('Umidade OK.');
  if(ultimoClima&&ultimoClima.ok)l.push(dicaIrrigacao(ultimoClima,us));
  l.push('Análise local — sem conexão.');
  return l.join('\n');
}

async function iniciarMonitoramento(){
  const interv=+document.getElementById('selIntervalo').value;
  const duracao=+document.getElementById('selDuracao').value;
  try{
    const r=await fetch('/config-monitoramento',{method:'POST',
      headers:authHeaders({'Content-Type':'application/json'}),
      body:JSON.stringify({intervaloMinutos:interv,duracaoHoras:duracao})});
    const d=await r.json();
    if(d.ok){monitorando=true;
      document.getElementById('btnIniciar').style.display='none';
      document.getElementById('btnParar').style.display='block';
      document.getElementById('cardStatus').style.display='block';
      iniciarPollingStatus();
    }
  }catch(e){alert('Erro ao iniciar monitoramento.');}
}

async function pararMonitoramento(){
  await fetch('/parar-monitoramento',{method:'POST',headers:authHeaders()});
  monitorando=false;
  document.getElementById('btnIniciar').style.display='block';
  document.getElementById('btnParar').style.display='none';
  document.getElementById('cardStatus').style.display='none';
  clearInterval(timerStatus);
}

function iniciarPollingStatus(){
  clearInterval(timerStatus);
  timerStatus=setInterval(atualizarStatus,5000);
  atualizarStatus();
}

async function atualizarStatus(){
  try{
    const r=await fetch('/status-monitoramento');const d=await r.json();
    document.getElementById('stLeituras').textContent=d.leiturasFeit+'/'+d.leiturasTotal;
    const ceEl=document.getElementById('ceVal');
    // ceVal exibe "X.XX mS/cm  ·  Desc" — pega só a parte numérica com unidade
    document.getElementById('stCE').textContent=ceEl?ceEl.textContent.split('·')[0].trim():'—';
    const m=Math.floor(d.faltamSegundos/60),s=d.faltamSegundos%60;
    document.getElementById('proxInfo').textContent=d.monitorando?
      (d.faltamSegundos<=0?'Lendo...':`Próxima em ${m}min ${s}s`):'Concluído';
    if(!d.monitorando&&monitorando){
      document.getElementById('btnIniciar').style.display='block';
      document.getElementById('btnParar').style.display='none';
      clearInterval(timerStatus);
    }
  }catch(e){}
}

async function carregarHistorico(){
  try{
    const r=await fetch('/historico');const d=await r.json();
    leiturasChart=[];
    const divL=document.getElementById('histL');
    if(d.leituras&&d.leituras.length){
      divL.innerHTML='';
      // só pontos válidos entram no gráfico (null não vira 0)
      d.leituras.forEach(l=>{if(valido(l.us))leiturasChart.push(parseFloat(l.us));});
      [...d.leituras].reverse().forEach(l=>{
        const item=document.createElement('div');item.className='item-l';
        item.innerHTML=htmlLeitura(l.h,l.us,l.ts,l.ta,l.ua,l.ce);
        divL.appendChild(item);
      });
      const u=d.leituras[d.leituras.length-1];
      exibirSensores({umidSolo:u.us,tempSolo:u.ts,tempAr:u.ta,umidAr:u.ua,ce:u.ce});
      desenharGraficoSolo();
    }
    const divIA=document.getElementById('histIA');
    if(d.analises&&d.analises.length){
      divIA.innerHTML='';
      [...d.analises].reverse().forEach(a=>{
        const item=document.createElement('div');item.className='item-ia';
        // XSS-safe: o texto vem de um LLM externo → nunca usar innerHTML com ele
        const b=document.createElement('b');b.textContent=a.h;
        const span=document.createElement('span');span.textContent=a.txt;
        item.appendChild(b);item.appendChild(span);
        divIA.appendChild(item);
      });
    }
  }catch(e){}
}

window.addEventListener('load',async()=>{
  initTema();
  await carregarToken();           // token CSRF antes de qualquer rota protegida
  const cid=localStorage.getItem('telluris-cidade');
  if(cid)document.getElementById('cidadeClima').value=cid;
  try{
    const r=await fetch('/status-monitoramento');const d=await r.json();
    if(d.monitorando){monitorando=true;
      document.getElementById('btnIniciar').style.display='none';
      document.getElementById('btnParar').style.display='block';
      document.getElementById('cardStatus').style.display='block';
      iniciarPollingStatus();
    }
  }catch(e){}
  await carregarHistorico();
  await verificarWifi();
  await carregarStatusApi();
  atualizarInfo();
  window.addEventListener('resize',desenharGraficoSolo);
});

/* ── Limpar histórico ───────────────────────────────────── */
async function limparHistoricoConfirmar(){
  if(!confirm('Apagar todo o histórico de leituras e análises?')) return;
  try{
    await fetch('/limpar-historico',{method:'POST',headers:authHeaders()});
    document.getElementById('histL').innerHTML='<div class="vazio">Nenhuma leitura registrada.</div>';
    document.getElementById('histIA').innerHTML='<div class="vazio">Nenhuma análise salva.</div>';
    leiturasChart=[];desenharGraficoSolo();
    ['us','ts','ta','ua'].forEach(id=>{
      const el=document.getElementById('val-'+id);
      const ring=document.getElementById('ring-'+id);
      el.textContent='—';el.className='gauge-val gray';
      ring.style.strokeDashoffset=CIRC;ring.style.stroke='var(--b2)';
    });
    const ceEl=document.getElementById('ceVal'),ceBar=document.getElementById('ceBar');
    ceEl.textContent='—';ceEl.className='ce-val gray';ceBar.style.width='0%';
    document.getElementById('iaBox').textContent='Pronto para analisar.';
  }catch(e){alert('Erro ao limpar histórico.');}
}

/* ── Painel de configurações ────────────────────────────── */
function abrirConfig(){
  document.getElementById('cfgBackdrop').classList.add('open');
  document.getElementById('cfgPanel').classList.add('open');
  carregarStatusApi();
}
function fecharConfig(){
  document.getElementById('cfgBackdrop').classList.remove('open');
  document.getElementById('cfgPanel').classList.remove('open');
}

/* ── Chaves de API (configuração em runtime) ────────────── */
async function carregarStatusApi(){
  try{
    const r=await fetch('/status-api');const d=await r.json();
    const el=document.getElementById('apiStatus');
    const nv=d.nvidia?'✓ NVIDIA':'— NVIDIA';
    const gm=d.gemini?'✓ Gemini':'— Gemini';
    el.textContent=nv+'   '+gm;
    el.className='info-box';
    const dot=document.getElementById('cfgDot');
    if(dot) dot.style.display=(d.nvidia||d.gemini)?'block':'none';
    const w=document.getElementById('wifiChip');
    if((d.nvidia||d.gemini)&&w&&w.classList.contains('chip-ok'))
      document.getElementById('btnIA').disabled=false;
  }catch(e){}
}

async function salvarChavesApi(){
  const nv=document.getElementById('apiNvidia').value.trim();
  const gm=document.getElementById('apiGemini').value.trim();
  if(!nv&&!gm){alert('Informe ao menos uma chave.');return}
  const body={};if(nv)body.nvidia=nv;if(gm)body.gemini=gm;
  try{
    const r=await fetch('/config-api',{method:'POST',headers:authHeaders({'Content-Type':'application/json'}),
      body:JSON.stringify(body)});
    if(r.ok){document.getElementById('apiNvidia').value='';document.getElementById('apiGemini').value='';
      await carregarStatusApi();}
    else alert('Falha ao salvar as chaves.');
  }catch(e){alert('Erro ao salvar as chaves.');}
}

</script>
</body>
</html>
)rawhtml";

#endif
