#include "web_index.h"

const char WEB_INDEX_HTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#11100f">
<title>Pilier LED</title>
<style>
:root{
  --bg:#11100f;
  --surf:#191816;
  --surf2:#22201d;
  --line:#2c2925;
  --line2:#3b3731;
  --txt:#f2ede4;
  --mut:#8c857b;
  --acc:#e5a454;
  --acc-dim:rgba(229,164,84,.14);
  --snd:#e06d4c;
  --snd-dim:rgba(224,109,76,.14);
  --ok:#7ec699;
  --err:#e06b6b;
  --mono:ui-monospace,SFMono-Regular,"SF Mono",Menlo,Consolas,monospace;
  --sans:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
  --ease:cubic-bezier(.22,1,.36,1);
}
*{box-sizing:border-box;margin:0;padding:0}
html{-webkit-tap-highlight-color:transparent;background:var(--bg)}
body{
  min-height:100dvh;font-family:var(--sans);font-size:14px;line-height:1.4;
  color:var(--txt);background:radial-gradient(120% 60% at 50% 0%,#1c1915 0%,var(--bg) 62%);
  padding:max(14px,env(safe-area-inset-top)) max(14px,env(safe-area-inset-right))
          max(28px,env(safe-area-inset-bottom)) max(14px,env(safe-area-inset-left));
}
body.sound{--cur:var(--snd);--cur-dim:var(--snd-dim)}
body.deco{--cur:var(--acc);--cur-dim:var(--acc-dim)}
body.demo{--cur:#7ec699;--cur-dim:rgba(126,198,153,.14)}

.app{max-width:460px;margin:0 auto;display:flex;flex-direction:column;gap:14px}

/* Top hardware bar */
.hdr{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:2px 2px 4px}
.brand{display:flex;align-items:center;gap:10px}
.logo{
  width:34px;height:34px;border-radius:9px;background:var(--surf);border:1px solid var(--line);
  display:grid;place-items:center;color:var(--cur);
  box-shadow:inset 0 1px 0 rgba(255,255,255,.04);transition:color .25s var(--ease);
}
.brand h1{font-size:.98rem;font-weight:600;letter-spacing:.01em;line-height:1.15}
.brand .sub{font-family:var(--mono);font-size:.68rem;color:var(--mut);letter-spacing:.03em;margin-top:2px}
.status{
  display:flex;align-items:center;gap:6px;padding:5px 10px;border-radius:7px;
  background:var(--surf);border:1px solid var(--line);font-family:var(--mono);
  font-size:.66rem;letter-spacing:.06em;text-transform:uppercase;color:var(--mut);
}
.status .led{width:6px;height:6px;border-radius:50%;background:var(--mut);transition:background .2s,box-shadow .2s}
.status.ok{color:var(--txt)}.status.ok .led{background:var(--ok);box-shadow:0 0 8px rgba(126,198,153,.55)}
.status.off{color:var(--err);border-color:rgba(224,107,107,.3)}.status.off .led{background:var(--err)}

/* Hardware console monitor */
.console{
  background:var(--surf);border:1px solid var(--line);border-radius:12px;
  padding:14px;box-shadow:inset 0 1px 0 rgba(255,255,255,.04);
  display:grid;grid-template-columns:54px 1fr;gap:14px;align-items:center;
}
.pillar-viz{
  height:74px;padding:7px 8px;border-radius:8px;background:#100f0e;border:1px solid var(--line);
  display:grid;grid-template-columns:repeat(4,1fr);gap:4px;align-items:end;
}
.pillar-viz i{
  display:block;width:100%;height:18%;border-radius:2px;background:var(--cur);
  transition:height .14s ease-out,opacity .2s,background .25s;opacity:.85;
}
.telemetry{display:flex;flex-direction:column;gap:9px;min-width:0}
.now-row{display:flex;align-items:baseline;justify-content:space-between;gap:8px}
.now-name{font-size:.94rem;font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.now-tag{
  font-family:var(--mono);font-size:.62rem;text-transform:uppercase;letter-spacing:.1em;
  color:var(--cur);background:var(--cur-dim);padding:2px 7px;border-radius:4px;flex-shrink:0;
}
.vu-track{
  height:6px;border-radius:3px;background:#100f0e;border:1px solid var(--line);overflow:hidden;
}
.vu-fill{
  height:100%;width:0%;background:linear-gradient(90deg,var(--acc),var(--snd));
  transition:width .12s ease-out;
}
body.deco .vu-fill{background:linear-gradient(90deg,#8c6230,var(--acc))}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:6px}
.stat{background:#131210;border:1px solid #24211e;border-radius:6px;padding:5px 7px}
.stat span{display:block;font-family:var(--mono);font-size:.58rem;letter-spacing:.08em;color:var(--mut);text-transform:uppercase}
.stat b{display:block;font-family:var(--mono);font-size:.78rem;font-weight:600;color:var(--txt);margin-top:1px}
body.deco .sound-stat{display:none}
.deco-note{display:none;font-size:.74rem;color:var(--mut);line-height:1.35}
body.deco .deco-note{display:block}

/* Profile switch */
.switch{
  display:grid;grid-template-columns:1fr 1fr 1fr;gap:5px;padding:4px;
  background:var(--surf);border:1px solid var(--line);border-radius:10px;
}
.demo-bar{
  display:none;flex-direction:column;gap:8px;padding:12px;border-radius:10px;
  background:var(--surf);border:1px solid var(--line);
}
body.demo .demo-bar{display:flex}
.demo-nav{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.demo-nav button{
  display:flex;align-items:center;justify-content:center;gap:6px;padding:9px;border-radius:8px;
  border:1px solid var(--line2);background:var(--surf2);color:var(--txt);
  font:inherit;font-size:.78rem;font-weight:600;cursor:pointer;
}
.demo-nav button:active{transform:scale(.98)}
.demo-sec{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
.demo-sec button{
  padding:6px 4px;border-radius:7px;border:1px solid var(--line);background:#131210;
  color:var(--mut);font-family:var(--mono);font-size:.7rem;font-weight:600;cursor:pointer;
}
.demo-sec button.active{border-color:var(--cur);color:var(--txt);background:var(--cur-dim)}
.switch button{
  display:flex;align-items:center;justify-content:center;gap:8px;
  border:1px solid transparent;background:transparent;color:var(--mut);
  font:inherit;font-size:.82rem;font-weight:600;padding:10px 8px;border-radius:7px;
  cursor:pointer;transition:background .18s var(--ease),color .18s var(--ease),border-color .18s var(--ease);
}
.switch button.active{
  background:var(--surf2);color:var(--txt);border-color:var(--line2);
  box-shadow:inset 0 1px 0 rgba(255,255,255,.05);
}
.switch button.active svg{color:var(--cur)}
.switch button:active{transform:scale(.985)}

/* Section header */
.sec-h{
  display:flex;align-items:center;justify-content:space-between;
  font-family:var(--mono);font-size:.65rem;letter-spacing:.13em;text-transform:uppercase;
  color:var(--mut);padding:0 2px;margin-bottom:-6px;
}

/* 2-column mode grid (no nested scroll trap!) */
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.tile{
  position:relative;display:flex;flex-direction:column;align-items:flex-start;gap:7px;
  text-align:left;padding:12px;border-radius:10px;
  background:var(--surf);border:1px solid var(--line);color:var(--txt);
  font:inherit;cursor:pointer;
  box-shadow:inset 0 1px 0 rgba(255,255,255,.03);
  transition:border-color .16s var(--ease),background .16s var(--ease),transform .1s var(--ease);
}
.tile:active{transform:scale(.975)}
.tile .top{width:100%;display:flex;align-items:center;justify-content:space-between}
.tile .ico{
  width:28px;height:28px;border-radius:7px;background:#131210;border:1px solid #26231f;
  display:grid;place-items:center;color:var(--mut);transition:color .18s,border-color .18s,background .18s;
}
.tile .dot{width:5px;height:5px;border-radius:50%;background:var(--line2);transition:background .18s,box-shadow .18s}
.tile b{font-size:.82rem;font-weight:600;letter-spacing:-.01em;line-height:1.2}
.tile small{font-size:.69rem;color:var(--mut);line-height:1.25}
.tile.active{border-color:var(--cur);background:linear-gradient(180deg,var(--cur-dim) 0%,var(--surf) 100%)}
.tile.active .ico{color:var(--cur);border-color:rgba(255,255,255,.1);background:rgba(0,0,0,.25)}
.tile.active .dot{background:var(--cur);box-shadow:0 0 8px var(--cur)}

/* Faders card */
.panel{
  background:var(--surf);border:1px solid var(--line);border-radius:12px;
  padding:14px;display:flex;flex-direction:column;gap:14px;
  box-shadow:inset 0 1px 0 rgba(255,255,255,.03);
}
.fader{display:flex;flex-direction:column;gap:7px}
.fader-h{display:flex;align-items:center;justify-content:space-between;gap:8px}
.fader-l{display:flex;align-items:center;gap:7px;font-size:.8rem;color:var(--mut)}
.fader-l svg{color:var(--cur);opacity:.85}
.fader output{
  font-family:var(--mono);font-size:.76rem;font-weight:600;color:var(--txt);
  background:#12110f;border:1px solid var(--line);border-radius:5px;padding:2px 7px;min-width:46px;text-align:right;
}
input[type=range]{
  --p:50%;
  width:100%;height:6px;-webkit-appearance:none;appearance:none;border-radius:3px;outline:none;cursor:pointer;
  background:linear-gradient(90deg,var(--cur) 0%,var(--cur) var(--p),#100f0e var(--p),#100f0e 100%);
  border:1px solid var(--line);
}
input[type=range]::-webkit-slider-thumb{
  -webkit-appearance:none;width:20px;height:20px;border-radius:6px;
  background:var(--txt);border:2px solid #11100f;
  box-shadow:0 2px 8px rgba(0,0,0,.55);cursor:pointer;
}
input[type=range]::-moz-range-thumb{
  width:18px;height:18px;border-radius:5px;background:var(--txt);border:2px solid #11100f;cursor:pointer;
}
body.deco .mic-only{display:none}
.cycle-row{
  display:flex;align-items:center;justify-content:space-between;gap:10px;
  padding-top:10px;border-top:1px solid var(--line);
}
.tog{
  position:relative;width:44px;height:24px;border-radius:12px;border:1px solid var(--line2);
  background:#100f0e;cursor:pointer;padding:0;transition:background .2s var(--ease),border-color .2s;
}
.tog i{
  position:absolute;top:2px;left:2px;width:18px;height:18px;border-radius:50%;
  background:var(--mut);transition:transform .2s var(--ease),background .2s;
}
.tog.on{background:var(--cur-dim);border-color:var(--cur)}
.tog.on i{transform:translateX(20px);background:var(--cur)}
.dur-row{display:none;grid-template-columns:repeat(4,1fr);gap:6px;margin-top:2px}
.dur-row.show{display:grid}
.dur-row button{
  padding:7px 4px;border-radius:7px;border:1px solid var(--line);background:#131210;
  color:var(--mut);font-family:var(--mono);font-size:.72rem;font-weight:600;cursor:pointer;
  transition:border-color .16s,color .16s,background .16s;
}
.dur-row button.active{border-color:var(--cur);color:var(--txt);background:var(--cur-dim)}
.now-tags{display:flex;align-items:center;gap:5px;flex-shrink:0}
.auto-tag{
  display:none;font-family:var(--mono);font-size:.58rem;letter-spacing:.08em;text-transform:uppercase;
  color:var(--ok);background:rgba(126,198,153,.13);padding:2px 6px;border-radius:4px;
}
.auto-tag.show{display:inline-block}

.toast{
  position:fixed;left:50%;bottom:max(16px,env(safe-area-inset-bottom));
  transform:translateX(-50%) translateY(10px);
  padding:7px 13px;border-radius:8px;background:var(--surf2);border:1px solid var(--line2);
  font-family:var(--mono);font-size:.7rem;color:var(--txt);opacity:0;pointer-events:none;
  transition:opacity .18s,transform .18s var(--ease);z-index:20;
}
.toast.show{opacity:1;transform:translateX(-50%) translateY(0)}
.toast.err{color:var(--err);border-color:rgba(224,107,107,.35)}
svg{display:block;flex-shrink:0}
</style>
</head>
<body class="deco">
<div class="app">
  <header class="hdr">
    <div class="brand">
      <div class="logo">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round">
          <path d="M6 20V4M10 20V7M14 20V5M18 20V9"/>
        </svg>
      </div>
      <div>
        <h1>Pilier LED</h1>
        <div class="sub" id="ipLine">connexion…</div>
      </div>
    </div>
    <div class="status ok" id="liveDot"><span class="led"></span><span id="liveTxt">En ligne</span></div>
  </header>

  <section class="console">
    <div class="pillar-viz" id="pViz"><i></i><i></i><i></i><i></i></div>
    <div class="telemetry">
      <div class="now-row">
        <div class="now-name" id="nowName">—</div>
        <div class="now-tags">
          <span class="auto-tag" id="autoTag">Auto</span>
          <span class="now-tag" id="nowTag">Déco</span>
        </div>
      </div>
      <div class="vu-track"><div class="vu-fill" id="vuFill"></div></div>
      <div class="stats sound-stat">
        <div class="stat"><span>Micro</span><b id="vPeak">0</b></div>
        <div class="stat"><span>Moyenne</span><b id="vAvg">0</b></div>
        <div class="stat"><span>Beats/s</span><b id="vBeat">0</b></div>
      </div>
      <div class="deco-note" id="decoNote">Éclairage d'ambiance continu — micro inactif</div>
    </div>
  </section>

  <div class="switch" role="tablist">
    <button type="button" id="profNormal" role="tab">
      <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
        <path d="M9 18h6M10 22h4M12 2v2M4.9 4.9l1.4 1.4M19.1 4.9l-1.4 1.4M8 14a5 5 0 1 1 8 0c-.8.8-1.2 1.6-1.3 2.5H9.3C9.2 15.6 8.8 14.8 8 14Z"/>
      </svg>
      <span>Déco</span>
    </button>
    <button type="button" id="profSound" role="tab">
      <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
        <path d="M4 14v-4M8 18V6M12 20V4M16 16V8M20 13v-2"/>
      </svg>
      <span>Son</span>
    </button>
    <button type="button" id="profDemo" role="tab">
      <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
        <polygon points="6 4 20 12 6 20 6 4"/>
      </svg>
      <span>Démo</span>
    </button>
  </div>

  <div class="demo-bar" id="demoBar">
    <div class="demo-nav">
      <button type="button" id="demoPrev">← Précédent</button>
      <button type="button" id="demoNext">Suivant →</button>
    </div>
    <div class="demo-sec" id="demoSecRow">
      <button type="button" data-d="3">3s</button>
      <button type="button" data-d="5">5s</button>
      <button type="button" data-d="8">8s</button>
      <button type="button" data-d="12">12s</button>
    </div>
  </div>

  <div class="sec-h"><span id="animTitle">Ambiances</span><span id="modeCount"></span></div>
  <div class="grid" id="modes"></div>

  <div class="sec-h"><span>Réglages</span><span id="rssiLine"></span></div>
  <section class="panel">
    <div class="fader">
      <div class="fader-h">
        <span class="fader-l">
          <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round">
            <circle cx="12" cy="12" r="4"/><path d="M12 2v3M12 19v3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M2 12h3M19 12h3M4.9 19.1 7 17M17 7l2.1-2.1"/>
          </svg>
          Luminosité
        </span>
        <output id="oBright">96</output>
      </div>
      <input type="range" id="bright" min="10" max="200" value="96">
    </div>

    <div class="fader mic-only">
      <div class="fader-h">
        <span class="fader-l">
          <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
            <rect x="9" y="3" width="6" height="11" rx="3"/><path d="M5 11a7 7 0 0 0 14 0M12 18v3M8 21h8"/>
          </svg>
          Sensibilité micro
        </span>
        <output id="oSense">800</output>
      </div>
      <input type="range" id="sense" min="80" max="1023" value="800">
    </div>

    <div class="fader mic-only">
      <div class="fader-h">
        <span class="fader-l">
          <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
            <path d="M3 12h4l2.5-7 5 14 2.5-7H21"/>
          </svg>
          Seuil beat
        </span>
        <output id="oBeat">30</output>
      </div>
      <input type="range" id="beat" min="5" max="80" value="30">
    </div>

    <div class="cycle-row">
      <span class="fader-l">
        <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
          <path d="M21 12a9 9 0 0 1-15.4 6.4L3 16M3 12a9 9 0 0 1 15.4-6.4L21 8M21 3v5h-5M3 21v-5h5"/>
        </svg>
        Défilement auto
      </span>
      <button type="button" class="tog" id="autoTog" aria-pressed="false"><i></i></button>
    </div>
    <div class="dur-row" id="durRow">
      <button type="button" data-s="30">30s</button>
      <button type="button" data-s="60">1 min</button>
      <button type="button" data-s="180">3 min</button>
      <button type="button" data-s="600">10 min</button>
    </div>

    <div class="cycle-row">
      <span class="fader-l">
        <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
          <path d="M10 13a5 5 0 0 0 7.5.5l2.5-2.5a5 5 0 0 0-7-7l-1.5 1.5M14 11a5 5 0 0 0-7.5-.5L4 13a5 5 0 0 0 7 7l1.5-1.5"/>
        </svg>
        Symbiose Wi-Fi (2 modules)
      </span>
      <button type="button" class="tog on" id="syncTog" aria-pressed="true"><i></i></button>
    </div>
  </section>
</div>
<div class="toast" id="toast"></div>

<script>
const $=id=>document.getElementById(id);

const MODE_DESC=[
  "Bas vers haut + crête",
  "Depuis le centre",
  "Relief 4 bandes",
  "Anneaux sur beat",
  "Ondes & étincelles",
  "Impact 2D centré",
  "Feu réactif audio",
  "Spectrogramme montant",
  "Faisceau pendulaire",
  "Rideaux 2D musicaux",
  "Flashs doux sur beat",
  "4 colonnes dynamiques",
  "Hélice 3D musicale",
  "Tirs lumineux beat",
  "Pluie cyber audio",
  "Fusées sur les beats"
];
const AMBIENT_DESC=[
  "Ambre chaud respirant",
  "Feu 2D doux",
  "Rideaux émeraude",
  "Houle bleu turquoise",
  "Dégradé crépuscule",
  "Nuit & points dorés",
  "Bulles chaudes lentes",
  "Arc-en-ciel satiné",
  "Gouttes & éclairs doux",
  "Pluie verte verticale",
  "Double spirale 3D",
  "Nuages & étoiles",
  "Feu électrique bleu",
  "Canopée & spores or",
  "Cohérence 4s / 6s",
  "Gerbes d'étincelles"
];

// Icônes SVG custom (trait fin 1.7px, 24×24)
const svgWrap=p=>'<svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">'+p+'</svg>';
const SOUND_ICONS=[
  '<path d="M5 19V11M10 19V6M14 19V8M19 19v-6M5 7h14"/>',
  '<path d="M4 12h16M7 8v8M12 4v16M17 8v8"/>',
  '<path d="M5 19v-7M10 19V5M14 19V5M19 19v-7"/>',
  '<path d="M4 12h16M7 8c3-2 7-2 10 0M7 16c3 2 7 2 10 0"/>',
  '<path d="M5 15c4-2 10-2 14 0M7 10c3-1.5 7-1.5 10 0M12 3v3M10.5 4.5h3M18 5v2M17 6h2"/>',
  '<circle cx="12" cy="12" r="2.5"/><circle cx="12" cy="12" r="6"/><circle cx="12" cy="12" r="9.5" stroke-dasharray="3 3"/>',
  '<path d="M12 3c2 3.5 5 5.8 5 10a5 5 0 0 1-10 0c0-2.4 1.3-4.6 3-6.3.2 1.8 1.2 2.8 2 3.3 0-2.5.8-5 0-7Z"/>',
  '<path d="M5 18h14M5 14h14M7 10h10M9 6h6M12 3v3"/>',
  '<path d="M4 12h16M7 8h10M9 16h6"/>',
  '<path d="M4 18c2-6 4-12 6-12s2 12 4 12 4-8 6-12"/>',
  '<path d="M13 2 5 13h6l-1 9 9-12h-6l0-8Z"/>',
  '<path d="M5 19v-9M10 19V5M14 19v-6M19 19v-11M4 7h3M9 3h2M13 10h2M18 5h2"/>',
  '<path d="M7 4c6 3 10 5 10 8s-4 5-10 8M17 4c-6 3-10 5-10 8s4 5 10 8"/>',
  '<path d="M19 5 7 17M15 5h4v4M6 14l-2 2M10 18l-2 2"/>',
  '<path d="M6 4v8M11 6v12M16 4v10M20 8v10"/><circle cx="6" cy="14" r="1" fill="currentColor"/><circle cx="11" cy="20" r="1" fill="currentColor"/>',
  '<path d="M12 19v-7M12 8V4M12 8l-5-3M12 8l5-3M12 8l-6 2M12 8l6 2"/>'
];
const DECO_ICONS=[
  '<path d="M7 15a5 5 0 0 1 10 0H7ZM12 15v5M9 20h6M12 4v2"/>',
  '<path d="M12 3c2.2 3.5 5.5 6 5.5 10.5a5.5 5.5 0 0 1-11 0c0-2.8 1.6-5.2 3.4-7 .2 1.9 1.1 2.9 2.1 3.5 0-2.6.6-5 0-7Z"/>',
  '<path d="M5 19c1-7 3-13 5-13s2 10 4 10 3-8 5-12"/>',
  '<path d="M3 10c2.2-2 4.3-2 6.5 0s4.3 2 6.5 0 3.5-2 5 0M3 16c2.2-2 4.3-2 6.5 0s4.3 2 6.5 0 3.5-2 5 0"/>',
  '<path d="M3 17h18M6 17a6 6 0 0 1 12 0M12 6v2M5.6 9.6l1.4 1.4M18.4 9.6 17 11"/>',
  '<circle cx="8" cy="8" r="1.5" fill="currentColor"/><circle cx="16" cy="7" r="1" fill="currentColor"/><circle cx="15" cy="14" r="1.8" fill="currentColor"/><circle cx="7" cy="16" r="1" fill="currentColor"/><circle cx="12" cy="11" r="1.2" fill="currentColor"/>',
  '<path d="M9 4h6l2 14a2 2 0 0 1-2 2H9a2 2 0 0 1-2-2L9 4Z"/><circle cx="12" cy="10" r="2.2"/><circle cx="11.5" cy="15.5" r="1.5"/>',
  '<path d="M4 18 18 4M4 12 12 4M10 20 20 10"/>',
  '<path d="M6 14a4 4 0 0 1 .8-7.9A5.5 5.5 0 0 1 17.5 8a3.5 3.5 0 0 1 .5 7H6ZM8 17l-1 3M13 15l-2 4h3l-1 3M17 17l-1 3"/>',
  '<path d="M6 4v9M11 6v12M16 3v11M19 9v9"/><circle cx="6" cy="15" r="1" fill="currentColor"/><circle cx="16" cy="16" r="1" fill="currentColor"/>',
  '<path d="M7 3c5 3 10 5 10 9s-5 6-10 9M17 3c-5 3-10 5-10 9s5 6 10 9M8 7h8M8 17h8"/>',
  '<circle cx="12" cy="12" r="7" stroke-dasharray="4 3"/><circle cx="12" cy="12" r="2.5"/><circle cx="18" cy="6" r="1" fill="currentColor"/><circle cx="6" cy="18" r="1" fill="currentColor"/>',
  '<path d="M12 2c2.5 4 6 6.5 6 11a6 6 0 0 1-12 0c0-3 1.8-5.5 3.6-7.4.3 2 1.2 3 2.4 3.6 0-2.8.6-5.2 0-7.2Z"/><path d="M12 12v5"/>',
  '<path d="M12 20V10M12 10C12 6 8 4 5 5c0 4 3 6 7 5ZM12 12c0-4 4-6 7-5 0 4-3 6-7 5Z"/>',
  '<circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2"/>',
  '<path d="M12 20v-7M12 9V4M12 9 7 5M12 9l5-4M12 9l-6 2M12 9l6 2"/>'
];

// État local faisant foi pendant les interactions utilisateur
const state={
  sound:false,demo:false,mode:0,ambientMode:0,demoStep:0,demoSec:5,
  brightness:96,sensitivity:800,beat:30,
  autoCycle:false,autoCycleSec:60,sync:true,
  modes:[],ambientModes:[],demoModes:[],
  mic:0,avg:0,peaks:0,rssi:0,ip:''
};

let listProfile=null,writeEpoch=0,lockUntil=0,dragging=null,inFlight=false,pendingPatch=null,pollTimer=null,failCount=0;

function toast(msg,isErr){
  const el=$('toast');el.textContent=msg;el.className='toast show'+(isErr?' err':'');
  clearTimeout(toast._t);toast._t=setTimeout(()=>el.classList.remove('show'),isErr?2200:1000);
}

function paintSliderTrack(el){
  const min=+el.min,max=+el.max,val=+el.value;
  el.style.setProperty('--p',((val-min)*100/(max-min)).toFixed(1)+'%');
}

function syncSlidersFromState(){
  const map=[['bright','oBright',state.brightness],['sense','oSense',state.sensitivity],['beat','oBeat',state.beat]];
  map.forEach(([id,out,val])=>{
    if(dragging===id)return;
    const el=$(id);el.value=val;$(out).textContent=val;paintSliderTrack(el);
  });
}

function renderHeaderAndViz(){
  const profKey=state.demo?'demo':(state.sound?'sound':'deco');
  document.body.classList.toggle('sound',profKey==='sound');
  document.body.classList.toggle('deco',profKey==='deco');
  document.body.classList.toggle('demo',profKey==='demo');
  $('profSound').classList.toggle('active',profKey==='sound');
  $('profNormal').classList.toggle('active',profKey==='deco');
  $('profDemo').classList.toggle('active',profKey==='demo');
  $('nowTag').textContent=profKey==='demo'?'Démo':(profKey==='sound'?'Son':'Déco');
  $('autoTag').classList.toggle('show',state.autoCycle&&!state.demo);
  $('autoTog').classList.toggle('on',state.autoCycle);
  $('autoTog').setAttribute('aria-pressed',state.autoCycle?'true':'false');
  $('durRow').classList.toggle('show',state.autoCycle);
  [...$('durRow').children].forEach(b=>b.classList.toggle('active',+b.dataset.s===state.autoCycleSec));
  [...$('demoSecRow').children].forEach(b=>b.classList.toggle('active',+b.dataset.d===state.demoSec));
  $('syncTog').classList.toggle('on',state.sync);
  $('syncTog').setAttribute('aria-pressed',state.sync?'true':'false');
  const names=profKey==='demo'?state.demoModes:(profKey==='sound'?state.modes:state.ambientModes);
  const idx=profKey==='demo'?state.demoStep:(profKey==='sound'?state.mode:state.ambientMode);
  $('nowName').textContent=names[idx]||'—';
  $('animTitle').textContent=profKey==='demo'?'Séquence Démo (Reel)':(profKey==='sound'?'Animations micro':'Ambiances');
  $('modeCount').textContent=names.length?((idx+1)+' / '+names.length):'';
  $('ipLine').textContent=state.ip?state.ip:'hors ligne';
  $('rssiLine').textContent=state.rssi?(state.rssi+' dBm'):'';
  $('vPeak').textContent=state.mic;$('vAvg').textContent=state.avg;$('vBeat').textContent=state.peaks;

  const bars=$('pViz').children;
  if(state.sound){
    const ref=Math.max(100,state.sensitivity||500);
    const lvl=Math.min(1,state.mic/ref);
    const pct=Math.max(8,Math.round(lvl*100));
    $('vuFill').style.width=pct+'%';
    const hSide=Math.max(14,Math.round(pct*0.78));
    const hMid=Math.max(18,pct);
    bars[0].style.height=hSide+'%';bars[1].style.height=hMid+'%';
    bars[2].style.height=hMid+'%';bars[3].style.height=hSide+'%';
  }else{
    const pct=Math.round((state.brightness-10)*100/190);
    $('vuFill').style.width=Math.max(8,pct)+'%';
    const b=Math.max(22,Math.round(25+pct*0.65));
    bars[0].style.height=(b-10)+'%';bars[1].style.height=b+'%';
    bars[2].style.height=b+'%';bars[3].style.height=(b-10)+'%';
  }
}

function renderGrid(force){
  const profKey=state.demo?'demo':(state.sound?'sound':'deco');
  const names=profKey==='demo'?state.demoModes:(profKey==='sound'?state.modes:state.ambientModes);
  const active=profKey==='demo'?state.demoStep:(profKey==='sound'?state.mode:state.ambientMode);
  const demoMap=[[1,0],[1,1],[1,11],[1,4],[1,5],[1,6],[1,7],[1,13],[1,15],[0,1],[0,10],[0,8]];
  const desc=profKey==='demo'?demoMap.map(([s,idx])=>s?'Son · '+(MODE_DESC[idx]||''):'Déco · '+(AMBIENT_DESC[idx]||'')):(profKey==='sound'?MODE_DESC:AMBIENT_DESC);
  const icons=profKey==='demo'?demoMap.map(([s,idx])=>s?SOUND_ICONS[idx]:DECO_ICONS[idx]):(profKey==='sound'?SOUND_ICONS:DECO_ICONS);
  const box=$('modes');

  if(force||listProfile!==profKey||box.children.length!==names.length){
    box.innerHTML='';
    names.forEach((n,i)=>{
      const b=document.createElement('button');
      b.type='button';b.className='tile'+(i===active?' active':'');
      b.innerHTML='<div class="top"><span class="ico">'+svgWrap(icons[i]||icons[0])+'</span><span class="dot"></span></div>'
                 +'<b>'+n+'</b><small>'+(desc[i]||'')+'</small>';
      b.onclick=()=>pickMode(i);
      box.appendChild(b);
    });
    listProfile=profKey;
  }else{
    [...box.children].forEach((el,i)=>el.classList.toggle('active',i===active));
  }
}

// File d'envoi sérialisée : fusionne les changements rapides, ne perd JAMAIS un clic ni un slider
function enqueuePatch(patch){
  writeEpoch++;
  lockUntil=Date.now()+1100;
  pendingPatch=Object.assign(pendingPatch||{},patch);
  if(!inFlight)flushPatch();
}

async function flushPatch(){
  if(inFlight||!pendingPatch)return;
  inFlight=true;
  while(pendingPatch){
    const batch=pendingPatch;
    pendingPatch=null;
    const params=new URLSearchParams();
    Object.entries(batch).forEach(([k,v])=>params.set(k,String(v)));
    try{
      const r=await fetch('/api/set?'+params.toString(),{method:'POST',cache:'no-store'});
      if(!r.ok)throw 0;
      lockUntil=Date.now()+650;
      failCount=0;
    }catch(e){
      failCount++;
      toast('Erreur de connexion',true);
      break;
    }
  }
  inFlight=false;
}

function pickMode(i){
  if(state.demo){state.demoStep=i;enqueuePatch({demoStep:i});}
  else if(state.sound){state.mode=i;enqueuePatch({mode:i});}
  else{state.ambientMode=i;enqueuePatch({ambientMode:i});}
  renderGrid(false);
  renderHeaderAndViz();
}

function setProf(kind){
  state.demo=(kind==='demo');
  if(kind==='sound')state.sound=true;
  else if(kind==='normal')state.sound=false;
  renderGrid(true);
  renderHeaderAndViz();
  enqueuePatch({profile:kind});
  schedulePoll(kind==='normal'?900:500);
}

$('profNormal').onclick=()=>setProf('normal');
$('profSound').onclick=()=>setProf('sound');
$('profDemo').onclick=()=>setProf('demo');
$('demoPrev').onclick=()=>{
  const n=state.demoModes.length||12;
  state.demoStep=(state.demoStep+n-1)%n;
  renderGrid(false);renderHeaderAndViz();
  enqueuePatch({demoDir:-1});
};
$('demoNext').onclick=()=>{
  const n=state.demoModes.length||12;
  state.demoStep=(state.demoStep+1)%n;
  renderGrid(false);renderHeaderAndViz();
  enqueuePatch({demoDir:1});
};
[...$('demoSecRow').children].forEach(b=>{
  b.onclick=()=>{
    state.demoSec=+b.dataset.d;
    renderHeaderAndViz();
    enqueuePatch({demoSec:state.demoSec});
  };
});

$('autoTog').onclick=()=>{
  state.autoCycle=!state.autoCycle;
  renderHeaderAndViz();
  enqueuePatch({autoCycle:state.autoCycle?1:0,autoCycleSec:state.autoCycleSec});
};
[...$('durRow').children].forEach(b=>{
  b.onclick=()=>{
    state.autoCycleSec=+b.dataset.s;
    renderHeaderAndViz();
    enqueuePatch({autoCycle:1,autoCycleSec:state.autoCycleSec});
  };
});
$('syncTog').onclick=()=>{
  state.sync=!state.sync;
  renderHeaderAndViz();
  enqueuePatch({sync:state.sync?1:0});
};

function bindSlider(id,outId,key){
  const el=$(id),out=$(outId);
  let deb=null;
  const commit=()=>{
    clearTimeout(deb);
    const v=+el.value;
    state[key]=v;
    enqueuePatch({[key]:v});
  };
  el.addEventListener('pointerdown',()=>{dragging=id;lockUntil=Date.now()+2000;});
  el.addEventListener('pointerup',()=>{dragging=null;commit();});
  el.addEventListener('pointercancel',()=>{dragging=null;commit();});
  el.oninput=()=>{
    const v=+el.value;
    out.textContent=v;
    paintSliderTrack(el);
    state[key]=v;
    lockUntil=Date.now()+1200;
    clearTimeout(deb);
    deb=setTimeout(()=>enqueuePatch({[key]:v}),160);
  };
  el.onchange=commit;
}
bindSlider('bright','oBright','brightness');
bindSlider('sense','oSense','sensitivity');
bindSlider('beat','oBeat','beat');

function schedulePoll(ms){
  clearTimeout(pollTimer);
  pollTimer=setTimeout(poll,ms);
}

async function poll(){
  const reqEpoch=writeEpoch;
  try{
    const r=await fetch('/api/status',{cache:'no-store'});
    if(!r.ok)throw 0;
    const j=await r.json();
    // Télémétrie toujours mise à jour
    state.mic=j.mic;state.avg=j.avg;state.peaks=j.peaks;state.rssi=j.rssi;state.ip=j.ip;
    if(j.modes&&j.modes.length)state.modes=j.modes;
    if(j.ambientModes&&j.ambientModes.length)state.ambientModes=j.ambientModes;
    if(j.demoModes&&j.demoModes.length)state.demoModes=j.demoModes;

    // On n'écrase les contrôles que si aucune interaction locale n'est en cours ou récente
    const canSyncControls=(reqEpoch===writeEpoch)&&!inFlight&&!pendingPatch&&!dragging&&(Date.now()>=lockUntil);
    if(canSyncControls){
      state.sound=!!j.soundProfile;
      state.demo=!!j.demoMode;
      state.mode=j.mode;
      state.ambientMode=j.ambientMode||0;
      if(j.demoStep!==undefined)state.demoStep=+j.demoStep;
      if(j.demoSec!==undefined)state.demoSec=+j.demoSec;
      state.brightness=j.brightness;
      state.sensitivity=j.sensitivity;
      state.beat=j.beat;
      if(j.autoCycle!==undefined)state.autoCycle=!!j.autoCycle;
      if(j.autoCycleSec!==undefined)state.autoCycleSec=+j.autoCycleSec;
      if(j.sync!==undefined)state.sync=!!j.sync;
      syncSlidersFromState();
      renderGrid(false);
    }else if(listProfile===null&&state.modes.length){
      renderGrid(true);
    }
    renderHeaderAndViz();
    $('liveDot').className='status ok';$('liveTxt').textContent='En ligne';
    failCount=0;
  }catch(e){
    failCount++;
    if(failCount>1){$('liveDot').className='status off';$('liveTxt').textContent='Hors ligne';}
  }
  // Polling doux pour ménager le NodeMCU mono-cœur (650 ms en Son, 2000 ms en Déco)
  schedulePoll(state.sound?650:2000);
}

// Initialisation
(async()=>{
  try{
    const j=await fetch('/api/status',{cache:'no-store'}).then(r=>r.json());
    state.sound=!!j.soundProfile;state.demo=!!j.demoMode;state.mode=j.mode;state.ambientMode=j.ambientMode||0;
    if(j.demoStep!==undefined)state.demoStep=+j.demoStep;
    if(j.demoSec!==undefined)state.demoSec=+j.demoSec;
    state.brightness=j.brightness;state.sensitivity=j.sensitivity;state.beat=j.beat;
    if(j.autoCycle!==undefined)state.autoCycle=!!j.autoCycle;
    if(j.autoCycleSec!==undefined)state.autoCycleSec=+j.autoCycleSec;
    if(j.sync!==undefined)state.sync=!!j.sync;
    state.mic=j.mic;state.avg=j.avg;state.peaks=j.peaks;state.rssi=j.rssi;state.ip=j.ip;
    state.modes=j.modes||[];state.ambientModes=j.ambientModes||[];state.demoModes=j.demoModes||[];
    syncSlidersFromState();
    renderGrid(true);
    renderHeaderAndViz();
  }catch(e){
    $('liveDot').className='status off';$('liveTxt').textContent='Hors ligne';
  }
  schedulePoll(state.sound?650:1800);
})();
</script>
</body>
</html>
)=====";
