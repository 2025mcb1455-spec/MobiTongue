#pragma once
const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MobiTongue Control</title>
<style>
:root{--bg:#0e131a;--panel:#151c25;--cell:#1f2833;--line:#2a3542;--text:#d8e0ea;--mute:#8091a5;--zone:#ff5a5a;--ok:#3ecf8e;--warn:#f5b942;--bad:#ff5a5a;--blue:#4da3ff;--lo:#3ecf8e;--md:#f5b942;--hi:#ff6b5a}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:14px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{display:flex;flex-wrap:wrap;align-items:center;gap:8px;padding:10px 16px;border-bottom:1px solid var(--line);position:sticky;top:0;background:var(--bg);z-index:9}
h1{font-size:19px;margin:0 10px 0 0}h1 b{color:var(--zone)}
.pill{padding:3px 10px;border-radius:999px;background:var(--panel);border:1px solid var(--line);font-size:12px;color:var(--mute);white-space:nowrap}
.pill.ok{color:var(--ok);border-color:#285f48}.pill.bad{color:var(--bad);border-color:#6e2c2c}.pill.warn{color:var(--warn);border-color:#6d5420}.pill.info{color:#9cc9ff;border-color:#2b4d73}
.sp{flex:1}
button{font:inherit;color:var(--text);background:var(--cell);border:1px solid var(--line);border-radius:8px;padding:7px 14px;cursor:pointer;touch-action:manipulation}
button:hover{border-color:#4a5c72}button.on{background:var(--blue);border-color:var(--blue);color:#fff}
#estop{background:#b3261e;border-color:#d0352c;color:#fff;font-weight:800;padding:9px 18px}
#arm{font-weight:700}#arm.armed{background:#1f5c43;border-color:var(--ok);color:#fff}
main{display:grid;grid-template-columns:minmax(300px,560px) minmax(300px,1fr);gap:16px;padding:16px;max-width:1240px;margin:auto;align-items:start}
.col{display:flex;flex-direction:column;gap:16px;min-width:0}
@media(max-width:900px){main{display:flex;flex-direction:column}.col{display:contents}
 #cCmd{order:1}#cLog{order:2}#cSpd{order:3}#cMap{order:4}#cHealth{order:5}#cMan{order:6}#cRaw{order:7}#cSet{order:8}.hs{grid-template-columns:repeat(2,1fr)}#log{height:320px}}
.card{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:14px}
.card h2{font-size:12px;text-transform:uppercase;letter-spacing:1.2px;color:var(--mute);margin:0 0 10px;font-weight:650;display:flex;justify-content:space-between;align-items:center;gap:8px}
#gw{position:relative;width:100%;margin:auto;touch-action:none;user-select:none}
#grid{position:absolute;inset:0;display:grid;gap:4px}
.c{background:var(--cell);border-radius:5px;display:flex;align-items:center;justify-content:center;font-size:clamp(9px,1.6vw,12px);color:#8fa3b8;font-variant-numeric:tabular-nums;min-width:0;overflow:hidden}
#ov{position:absolute;inset:0;pointer-events:none}
.z{position:absolute;border:2px solid rgba(255,90,90,.8);border-radius:8px;display:flex;align-items:center;justify-content:center;font-weight:750;color:rgba(255,120,120,.95);font-size:clamp(11px,2.4vw,20px);text-shadow:0 1px 3px #000;transition:background .12s}
.z.dash{border-style:dashed}.z.act{background:rgba(255,90,90,.24)}#zc.act{background:rgba(77,163,255,.22);border-color:#4da3ff;color:#9cc9ff}
.seam{position:absolute;background:rgba(255,255,255,.22)}
.c.zU{box-shadow:inset 0 0 0 1.5px #a855f7}.c.zD{box-shadow:inset 0 0 0 1.5px #06b6d4}.c.zL{box-shadow:inset 0 0 0 1.5px #f59e0b}.c.zR{box-shadow:inset 0 0 0 1.5px #ef4444}
.c.zX{background:repeating-linear-gradient(45deg,#1b2532 0 5px,#0e141c 5px 10px)}
.c.zon{box-shadow:inset 0 0 0 3px #fff}
#zleg{display:none;justify-content:center;gap:14px;flex-wrap:wrap;margin-top:6px;font-size:12px;color:var(--mute)}
#zleg i{display:inline-block;width:10px;height:10px;border-radius:3px;margin-right:5px;vertical-align:-1px}
#dot{position:absolute;width:24px;height:24px;margin:-12px 0 0 -12px;border-radius:50%;background:#fff;box-shadow:0 0 0 4px rgba(77,163,255,.65),0 0 20px #4da3ff;display:none;transition:left .06s,top .06s}
#dot.weak{opacity:.35}
.lbl{display:flex;justify-content:space-around;color:var(--mute);font-size:12px;margin-top:8px;text-align:center}
.big{display:flex;align-items:center;gap:16px}
#arrow{width:96px;height:96px;flex:none;border-radius:18px;background:var(--cell);display:flex;align-items:center;justify-content:center;font-size:56px;line-height:1;color:var(--mute);transition:all .12s}
#arrow.go{background:#1d3b5c;color:#fff;box-shadow:0 0 24px rgba(77,163,255,.35)}
#dirTxt{font-size:30px;font-weight:800;letter-spacing:1px}
#subTxt{color:var(--mute);font-size:13px}
#tierBadge{display:inline-block;margin-top:6px;padding:4px 12px;border-radius:8px;font-weight:800;font-size:15px;letter-spacing:.5px;background:var(--cell);color:var(--mute)}
.t0{background:var(--lo)!important;color:#08261a!important}.t1{background:var(--md)!important;color:#2e2104!important}.t2{background:var(--hi)!important;color:#2e0904!important}
.wheels{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:14px}
.wh{background:var(--cell);border-radius:10px;padding:10px;text-align:center;border:2px solid transparent}
.wh span{display:block;font-size:12px;color:var(--mute)}.wh b{font-size:20px;display:block}.wh small{color:var(--mute)}
.wh.fwd{border-color:var(--ok)}.wh.fwd b{color:var(--ok)}.wh.back{border-color:#ff9f5a}.wh.back b{color:#ff9f5a}
.seg{display:flex;gap:6px}.seg button{flex:1;padding:12px 6px;font-weight:800;display:flex;flex-direction:column;align-items:center;gap:2px}.seg button small{font-weight:500;opacity:.8;font-size:11px}
#tiers button{cursor:default}#tiers.manual button{cursor:pointer}
#tiers button.cur{transform:scale(1.04);box-shadow:0 0 18px rgba(255,255,255,.18)}
.row{display:flex;justify-content:space-between;align-items:center;gap:10px;margin:7px 0}
.bar{position:relative;height:16px;background:var(--cell);border-radius:6px;overflow:hidden;flex:1}
.bar .f{position:absolute;top:0;bottom:0;background:var(--blue);transition:all .06s}
.bar .t{position:absolute;top:-2px;bottom:-2px;width:2px;background:#fff;opacity:.8}
.bar .m{position:absolute;left:50%;top:0;bottom:0;width:1px;background:#556}
.k{color:var(--mute);min-width:78px;font-size:13px}.v{font-variant-numeric:tabular-nums;min-width:52px;text-align:right}
#meter{position:relative;height:42px;border-radius:8px;overflow:hidden;background:var(--cell);margin-top:14px}
#meter .sg{position:absolute;top:0;bottom:0;opacity:.35;display:flex;align-items:center;justify-content:center;font-size:11px;font-weight:800;color:#0e131a;overflow:hidden;white-space:nowrap;transition:opacity .1s}
#meter .sg.cur{opacity:1}
#needle{position:absolute;top:-2px;bottom:-2px;width:4px;margin-left:-2px;background:#fff;box-shadow:0 0 8px #fff;transition:left .06s}
#peakM{position:absolute;top:0;bottom:0;width:2px;margin-left:-1px;background:#9cc9ff;opacity:.8}
.mlbl{position:relative;height:16px;font-size:11px;color:var(--mute)}.mlbl span{position:absolute;transform:translateX(-50%)}
.readout{display:flex;justify-content:space-between;margin-top:4px;font-size:13px}
.thr{display:grid;grid-template-columns:auto 1fr auto auto;gap:8px 10px;align-items:center;margin-top:10px;font-size:13px}
.thr b{min-width:70px}.thr input{width:100%}.thr .val{font-variant-numeric:tabular-nums;min-width:40px;text-align:right}
.thr button{padding:4px 8px;font-size:12px}
.stats{display:grid;grid-template-columns:repeat(5,1fr);gap:8px;margin-top:10px}
.stat{background:var(--cell);border-radius:8px;padding:8px}.stat .k{font-size:11px;display:block;min-width:0}.stat .v{text-align:left;font-size:16px;font-weight:700}
#pad{display:grid;grid-template-columns:repeat(3,64px);grid-template-rows:repeat(3,56px);gap:6px;justify-content:center;margin-top:4px}
#pad button{font-size:22px;padding:0}button.held{background:var(--blue)!important;color:#fff}
.mt{display:grid;grid-template-columns:1fr 1fr;gap:6px;margin-top:8px}.mt button{font-size:12px;padding:8px 4px}
details{border-top:1px solid var(--line);padding-top:8px;margin-top:8px}details:first-of-type{border-top:0;margin-top:0;padding-top:0}
summary{cursor:pointer;font-weight:650;padding:4px 0}
.set{margin:10px 0}.set label{display:flex;justify-content:space-between;gap:8px;font-size:13px}
input[type=range]{width:100%;accent-color:var(--blue)}
.set select{width:100%;background:var(--cell);color:var(--text);border:1px solid var(--line);border-radius:6px;padding:6px;margin-top:4px}
.h{color:var(--mute);font-size:11.5px;margin-top:2px}
.chk{display:flex;align-items:center;gap:8px;font-size:13px;margin:8px 0}.chk input{width:17px;height:17px;accent-color:var(--blue);flex:none}
#cLog{grid-column:1/-1}
#now{display:flex;align-items:center;gap:14px;background:#0b1016;border:1px solid var(--line);border-radius:10px;padding:10px 14px;margin-bottom:10px}
#nowA{font-size:34px;width:46px;text-align:center}#nowT{font-size:22px;font-weight:800;letter-spacing:.5px}#nowS{color:var(--mute);font-size:13px}
.lf{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin-bottom:8px}.lf button{padding:5px 11px;font-size:13px}
#log{height:420px;overflow:auto;font:14px/1.6 ui-monospace,Consolas,monospace;color:#b8c4d2;background:#0b1016;border-radius:8px;padding:8px 10px;white-space:pre-wrap;resize:vertical}
#log div{padding:2px 6px;border-radius:5px;border-left:4px solid transparent;margin:1px 0}
#log .tm{color:#6f8094;margin-right:8px}#log .dur{color:#8fa3b8;margin-left:8px;font-size:12.5px}
#log .cmd{color:#cfe4ff;border-left-color:#4da3ff;background:rgba(77,163,255,.07)}
#log .cmd.go{font-weight:700}
#log .safe{color:#ffb4b4;border-left-color:#ff5a5a;background:rgba(255,90,90,.09);font-weight:600}
#log .eng{color:#b6f5d6;border-left-color:#3ecf8e;background:rgba(62,207,142,.09);font-weight:700}
#log .set{color:#d9c99a;border-left-color:#8a7a45}
#log.f-cmd div:not(.cmd),#log.f-safe div:not(.safe):not(.eng),#log.f-set div:not(.set){display:none}
#engBox{display:flex;align-items:center;gap:12px;background:var(--cell);border:2px solid var(--line);border-radius:12px;padding:10px 12px;margin-bottom:14px}
#engBox.on{border-color:var(--ok);background:#12301f}#engBox.rel{border-color:var(--warn);background:#2e2610}#engBox.ing{border-color:#a78bfa;background:#221a3a}
#engIc{font-size:28px;width:40px;text-align:center}#engT{font-weight:800;font-size:18px}#engS{color:var(--mute);font-size:12.5px}
#engBar{height:8px;background:#0b1016;border-radius:4px;overflow:hidden;margin-top:6px}#engBar div{height:100%;width:0;background:#a78bfa;transition:width .08s}
#engBtns{margin-left:auto;display:flex;flex-direction:column;gap:6px}#engBtns button{padding:5px 10px;font-size:12px}
.hs{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}.hs .stat .v{font-size:15px}
.stat.bad .v{color:var(--bad)}.stat.warn .v{color:var(--warn)}.stat.ok .v{color:var(--ok)}
#zc .ep{position:absolute;left:0;bottom:0;height:100%;width:0;background:rgba(167,139,250,.35);border-radius:6px;pointer-events:none}
.wsu{margin-top:14px;border-top:1px solid var(--line);padding-top:10px}
.wsu h3{margin:0 0 4px;font-size:14px}.wrow{display:grid;grid-template-columns:1fr auto auto auto;gap:8px;align-items:center;margin:7px 0;font-size:13px}
.wrow small{display:block;color:var(--mute);font-size:11px}.wrow select{background:var(--cell);color:var(--text);border:1px solid var(--line);border-radius:6px;padding:6px}
.wrow button{padding:7px 10px;font-size:12px}.wrow label{display:flex;align-items:center;gap:5px;white-space:nowrap}
#wsWarn{display:none;color:#ffb4b4;font-size:12.5px;margin-top:6px}
.jxy{display:flex;gap:16px;margin-top:8px;font-size:13px;color:var(--mute)}.jxy b{color:var(--text);font-variant-numeric:tabular-nums}
.btns{display:flex;flex-wrap:wrap;gap:8px;margin-top:10px}
#banner{display:none;background:#3b2a0c;color:#ffd58a;border-bottom:1px solid #6d5420;padding:8px 16px;font-size:13px}
.muted{color:var(--mute);font-size:12px}
.raws{display:grid;grid-template-columns:1fr 1fr;gap:14px}
.rg{display:grid;grid-template-columns:repeat(8,1fr);gap:3px}.rg .c{aspect-ratio:1;font-size:10px;border-radius:3px}
.rt{font-size:12px;color:var(--mute);margin-bottom:4px}
#wiz{display:none;margin-top:12px;background:#10233a;border:1px solid #2b4d73;border-radius:10px;padding:12px}
#wiz p{margin:6px 0}#wiz .big2{font-size:17px}
</style>
</head>
<body>
<header>
  <h1>Mobi<b>Tongue</b></h1>
  <span class="pill" id="pLink">Dashboard: connecting…</span>
  <span class="pill" id="pBle">Mouthpiece: –</span>
  <span class="pill" id="pEng">DISENGAGED</span>
  <span class="pill info" id="pSpd">Speed: –</span>
  <span class="pill warn" id="pLim" style="display:none"></span>
  <span class="pill" id="pBat" style="display:none"></span>
  <span class="pill" id="pCar" style="display:none"></span>
  <span class="pill" id="pFail" style="display:none"></span>
  <span class="sp"></span>
  <button id="arm">ARM</button>
  <button id="estop" title="Space bar">■ E-STOP</button>
</header>
<div id="banner">Demo mode – no car connected. Press on the map to act as the tongue; the longer you hold, the harder you press (mouse wheel also changes pressure). <b>Engage:</b> hold in the centre box for 1.5 s. <b>Shift + press</b> = flat-tongue press (whole tongue).</div>
<main>
<div class="col">
  <div class="card" id="cMap">
    <h2><span>Tongue pressure map</span><span class="muted" id="fps">– fps</span></h2>
    <div id="gw">
      <div id="grid"></div>
      <div id="ov">
        <div class="seam" id="seam"></div>
        <div class="z" id="zF">Up</div><div class="z" id="zB">Down</div>
        <div class="z" id="zL">Left</div><div class="z" id="zR">Right</div>
        <div class="z" id="zc"><div class="ep" id="zcp"></div><span id="zct">Nothing</span></div>
        <div id="dot"></div>
      </div>
    </div>
    <div id="zleg"><span><i style="background:#a855f7"></i>UP</span><span><i style="background:#06b6d4"></i>DOWN</span><span><i style="background:#f59e0b"></i>LEFT</span><span><i style="background:#ef4444"></i>RIGHT</span><span><i style="background:#3a4656"></i>Dead zone = nothing</span></div>
    <div class="lbl"><span id="lblA"></span><span id="lblB"></span></div>
    <div class="stats">
      <div class="stat"><span class="k">Centre X</span><span class="v" id="sx">–</span></div>
      <div class="stat"><span class="k">Centre Y</span><span class="v" id="sy">–</span></div>
      <div class="stat"><span class="k">Total press</span><span class="v" id="sp">–</span></div>
      <div class="stat"><span class="k">Detecting</span><span class="v" id="sc">–</span></div>
      <div class="stat"><span class="k">Cells touched</span><span class="v" id="sac">–</span></div>
    </div>
  </div>
  <div class="card" id="cRaw">
    <h2><span>Raw sensors &amp; orientation</span></h2>
    <div class="raws">
      <div><div class="rt" id="rt0">Sensor 1 (address 1)</div><div class="rg" id="rg0"></div></div>
      <div><div class="rt" id="rt1">Sensor 2 (address 2)</div><div class="rg" id="rg1"></div></div>
    </div>
    <div class="h" style="margin-top:6px">Exactly what each sensor reports (4 rows × 8 columns, row 0 at the top), before any rotation.</div>
    <div class="btns"><button id="wizBtn" class="on">▶ Orientation wizard</button></div>
    <div id="wiz"></div>
  </div>
  <div class="card" id="cHealth">
    <h2><span>Safety &amp; link health</span><button id="rstStats" style="padding:3px 9px;font-size:11px">Reset counters</button></h2>
    <div class="hs">
      <div class="stat" id="hHz"><span class="k">Valid packets</span><span class="v">–</span></div>
      <div class="stat" id="hLost"><span class="k">Lost packets</span><span class="v">–</span></div>
      <div class="stat" id="hCrc"><span class="k">CRC errors</span><span class="v">–</span></div>
      <div class="stat" id="hDup"><span class="k">Duplicate / late</span><span class="v">–</span></div>
      <div class="stat" id="hGap"><span class="k">Longest gap (1 s)</span><span class="v">–</span></div>
      <div class="stat" id="hRssi"><span class="k">Signal (RSSI)</span><span class="v">–</span></div>
      <div class="stat" id="hTmp"><span class="k">Mouthpiece chip</span><span class="v">–</span></div>
      <div class="stat" id="hFw"><span class="k">Mouthpiece firmware</span><span class="v">–</span></div>
      <div class="stat" id="hRead"><span class="k">Sensor read time (1 + 2)</span><span class="v">–</span></div>
      <div class="stat" id="hTxf"><span class="k">XIAO failed sends</span><span class="v">–</span></div>
      <div class="stat" id="hLoop"><span class="k">Car program loop (max)</span><span class="v">–</span></div>
      <div class="stat" id="hUp"><span class="k">Car running for (restarts)</span><span class="v">–</span></div>
    </div>
    <div class="h" style="margin-top:8px"><b>Where does a delay come from?</b> Valid packets low + long sensor read time → the sensors are slow. Failed sends rising → Bluetooth congestion. Long gap but read time OK → radio problem (move the ESP32 away from the motor wires). Long program loop → the car's own program was busy.</div>
    <div class="h" style="margin-top:8px">Every packet is a heartbeat with a CRC check and a sequence number. Corrupted, duplicated and late packets are thrown away. If no valid packet arrives within the link-watchdog time (Settings → Engage &amp; safety stops), the motors stop.</div>
  </div>
</div>
<div class="col">
  <div class="card" id="cCmd">
    <h2><span>Command being run</span><span class="muted" id="cmdSrc"></span></h2>
    <div id="engBox"><span id="engIc">🔒</span><div style="flex:1;min-width:0"><div id="engT">DISENGAGED</div><div id="engS">Press HARD in the centre and hold to engage</div><div id="engBar"><div></div></div></div>
      <div id="engBtns"><button id="engOn">Engage</button><button id="engOff">Disengage</button></div></div>
    <div class="big">
      <div id="arrow">■</div>
      <div><div id="dirTxt">STOP</div><div id="subTxt">Waiting for data</div><span id="tierBadge">NO PRESS</span></div>
    </div>
    <div class="wheels">
      <div class="wh" id="whL"><span>LEFT wheels</span><b id="whLd">■ STOP</b><small id="whLv">0</small></div>
      <div class="wh" id="whR"><span>RIGHT wheels</span><b id="whRd">■ STOP</b><small id="whRv">0</small></div>
    </div>
    <div class="row" style="margin-top:12px"><span class="k">Left power</span><div class="bar" id="bl"><div class="m"></div><div class="f"></div><div class="t"></div></div><span class="v" id="vl">0</span></div>
    <div class="row"><span class="k">Right power</span><div class="bar" id="br"><div class="m"></div><div class="f"></div><div class="t"></div></div><span class="v" id="vr">0</span></div>
    <div class="muted">White tick = target, blue = actual power (−255 back … +255 forward).</div>
    <div class="jxy"><span>Wheelchair joystick equivalent:</span><span>X <b id="jx">0</b> %</span><span>Y <b id="jy">0</b> %</span></div>
  </div>
  <div class="card" id="cSpd">
    <h2><span>Speed</span><span class="muted" id="spdHint"></span></h2>
    <div class="seg" id="smode"><button data-m="0">AUTO – from pressure</button><button data-m="1">MANUAL – buttons</button></div>
    <div class="seg" id="tiers" style="margin-top:10px">
      <button data-l="0">LOW<small id="sl0"></small></button>
      <button data-l="1">MEDIUM<small id="sl1"></small></button>
      <button data-l="2">HIGH<small id="sl2"></small></button>
    </div>
    <div id="meter">
      <div class="sg" id="sg0" style="background:#556">STOP</div>
      <div class="sg" id="sg1" style="background:var(--lo)">LOW</div>
      <div class="sg" id="sg2" style="background:var(--md)">MEDIUM</div>
      <div class="sg" id="sg3" style="background:var(--hi)">HIGH</div>
      <div id="peakM"></div><div id="engM" style="position:absolute;top:0;bottom:0;width:3px;margin-left:-1px;background:#a78bfa"></div><div id="needle"></div>
    </div>
    <div class="mlbl" id="mlbl"></div>
    <div class="readout"><span>Pressure now: <b id="pNow">0</b></span><span>Peak (last 3 s): <b id="pPeak">0</b></span></div>
    <div class="thr">
      <b style="color:var(--lo)">LOW from</b><input type="range" id="tAct" min="0" max="400" step="1"><span class="val" id="vAct"></span><button data-u="act">Use peak</button>
      <b style="color:var(--md)">MEDIUM from</b><input type="range" id="tMed" min="0" max="400" step="1"><span class="val" id="vMed"></span><button data-u="thrMed">Use peak</button>
      <b style="color:var(--hi)">HIGH from</b><input type="range" id="tHigh" min="0" max="400" step="1"><span class="val" id="vHigh"></span><button data-u="thrHigh">Use peak</button>
      <b style="color:#a78bfa">ENGAGE press</b><input type="range" id="tEng" min="0" max="400" step="1"><span class="val" id="vEng"></span><button data-u="engThr">Use peak</button>
    </div>
    <div class="h" style="margin-top:8px">Below LOW the car stops (dead-man switch). Purple line = how hard you press in the centre to engage / disengage. To tune: press as you would for each speed, read the <b>Peak</b>, then click <b>Use peak</b> on that row.</div>
    <div class="chk" id="ctrRow" style="margin-top:10px"><input type="checkbox" id="qCs"><label for="qCs">Manual mode: hold tongue in the centre to switch speed</label></div>
  </div>
  <div class="card" id="cMan">
    <h2><span>Manual test drive</span><span class="muted">hold a button or arrow key</span></h2>
    <div id="pad">
      <span></span><button data-d="F">▲</button><span></span>
      <button data-d="L">⟲</button><button data-d="S">■</button><button data-d="R">⟳</button>
      <span></span><button data-d="B">▼</button><span></span>
    </div>
    <div class="muted" style="text-align:center;margin-top:8px">Test one side at a time (hold) – use this to check the wiring:</div>
    <div class="mt">
      <button data-d="a">LEFT wheels ▲ forward</button><button data-d="c">RIGHT wheels ▲ forward</button>
      <button data-d="b">LEFT wheels ▼ backward</button><button data-d="d">RIGHT wheels ▼ backward</button>
    </div>
    <div class="wsu">
      <h3>Wheel setup</h3>
      <div class="h">Lift the car. Hold <b>Spin</b> on each output and watch which wheel turns. Choose that wheel. If it turns <b>backward</b>, tick <b>Reverse</b>. Saved on the car.</div>
      <div id="wsRows"></div>
      <div id="wsWarn">⚠ Two outputs are set to the same wheel – each wheel must be chosen exactly once.</div>
    </div>
  </div>
  <div class="card" id="cSet">
    <h2>Settings <span class="muted">saved on the car automatically</span></h2>
    <div id="settings"></div>
    <div class="btns">
      <button id="cal">Calibrate (tongue off)</button>
      <button id="clr">Clear calibration</button>
      <button id="defs">Restore defaults</button>
      <button id="demoBtn">Demo mode</button>
    </div>
  </div>
</div>
<div class="card" id="cLog">
  <h2><span>Command history &amp; events</span><span class="muted" id="logCount"></span></h2>
  <div id="now"><span id="nowA">■</span><div><div id="nowT">STOP</div><div id="nowS">Waiting for data</div></div></div>
  <div class="lf">
    <button class="on" data-f="">All</button><button data-f="cmd">Commands</button><button data-f="safe">Safety &amp; engage</button><button data-f="set">Settings</button>
    <span class="sp"></span>
    <label class="chk" style="margin:0"><input type="checkbox" id="logAuto" checked>Auto-scroll</label>
    <button id="logDl">⬇ Download log</button><button id="logClr">Clear</button>
  </div>
  <div id="log"></div>
</div>
</main>
<script>
const $=id=>document.getElementById(id);
const DEF={mode:2,spdMode:0,level:1,spdLow:110,spdMed:170,spdHigh:240,act:40,thrMed:150,thrHigh:300,turnPwr:200,kickMs:0,rev:70,dzX:50,dzY:50,noise:5,sThld:20,hold:80,ramp:1000,minPwm:0,ctrSpd:1,ctrMs:1500,layout:0,flip1V:0,flip1H:1,flip2V:0,flip2H:1,swapS:0,invL:0,invR:0,swapLR:0,autoCal:0,armBoot:1,linkTo:800,mBat:0,vEn:0,vDiv:500,
 engReq:1,engThr:200,engMs:1500,broadPct:70,broadDis:1,maxPct:100,brake:1800,drift:1,smooth:20,diag:10,lowBat:3400,tMax:50,buzz:0,idleOff:0,carLow:0,
 mo0:0,mo1:1,mo2:3,mo3:2,mi0:0,mi1:0,mi2:0,mi3:0,linkOff:3000,resume:1,xIdle:20,xDozeMs:200};
let cfg=Object.assign({},DEF),ws=null,demo=false,lastRx=0,armed=false,lastCmd='',lastLv=-2;
const LAYOUTS=['Side by side – sensors upright (8×8 map)','One in front of the other – sensors flat (8×8 map)','Side by side – sensors flat (16×4 map)','One in front of the other – sensors upright (4×16 map)'];
const SCHEMA=[
 ['Engage & safety stops',[
  {k:'engReq',l:'Engage gesture required before the tongue can drive',chk:1,h:'Press HARD in the centre box and hold to engage; same again to disengage. The car always starts DISENGAGED, and after a link loss you must engage again.'},
  {k:'engMs',l:'Engage / disengage hold time',min:500,max:4000,step:100,u:' ms',h:'How hard you must press is the purple "ENGAGE press" line in the Speed card.'},
  {k:'broadPct',l:'Flat-tongue press = STOP when this many cells are touched',min:0,max:100,u:'%',h:'A whole-tongue press (or swallowing) is never a command. 0 = off.'},
  {k:'broadDis',l:'Flat-tongue press also DISENGAGES (hard-stop gesture)',chk:1},
  {k:'idleOff',l:'Auto-disengage after no driving for',min:0,max:600,step:10,u:' s',h:'0 = off.'},
  {k:'linkTo',l:'Link watchdog: stop if no valid packet for',min:100,max:2000,step:50,u:' ms',h:'The car stops if nothing arrives for this long. Packets normally arrive every 25–40 ms. Far from the car the radio drops packets, so raise this (800–1500 ms) if it stops while you hold the direction. Higher = the car keeps the last command a bit longer when the link breaks.'},
  {k:'resume',l:'Carry on after a short link gap',chk:1,h:'ON: when the link comes back within the time below and your tongue is still pressed, the car simply continues. OFF: you must lift your tongue first (stricter).'},
  {k:'linkOff',l:'Disengage if link is lost for',min:500,max:20000,step:500,u:' ms',h:'Longer than this you must do the engage gesture again. Raise it if the link keeps breaking at a distance.'},
  {k:'tMax',l:'Mouthpiece chip over-temperature stop',min:0,max:80,u:' °C',h:'0 = off. Reads the XIAO chip temperature.'},
  {k:'armBoot',l:'Armed automatically at power-on',chk:1,h:'ARM = caregiver permission (dashboard). ENGAGE = the user\'s own gesture. Both are needed to drive.'}]],
 ['Turning',[
  {k:'turnPwr',l:'Turn power',min:60,max:255,u:' PWM',h:'Power for spin turns. RIGHT = left wheels forward + right wheels backward. 4-wheel cars need a lot (180–255).'},
  {k:'kickMs',l:'Turn start kick',min:0,max:300,step:10,u:' ms',h:'0 = off (smoothest). If turns sometimes fail to start, try 50–100 ms: a short push at 25% above Turn power.'},
  {k:'swapLR',l:'Swap left and right motors',chk:1,h:'Tick if pressing RIGHT spins the car LEFT (motor sides wired the other way round).'},
  {k:'invL',l:'Reverse left motors',chk:1,h:'Tick if "LEFT wheels forward" test turns them backward.'},
  {k:'invR',l:'Reverse right motors',chk:1}]],
 ['Speed limiter & ramps',[
  {k:'maxPct',l:'Speed limiter (max power for everything)',min:10,max:100,u:'%',h:'Caps every motor output, including turns and manual drive. Use a low value for first trials.'},
  {k:'ramp',l:'Acceleration',min:50,max:3000,step:10,u:' PWM/s',h:'How fast the wheels speed up.'},
  {k:'brake',l:'Braking',min:100,max:5000,step:50,u:' PWM/s',h:'How fast the wheels slow down when you ease off. Safety stops are always instant.'},
  {k:'rev',l:'Reverse speed',min:10,max:100,u:'%'}]],
 ['Speed values',[
  {k:'spdLow',l:'LOW power',min:0,max:255,u:' PWM'},
  {k:'spdMed',l:'MEDIUM power',min:0,max:255,u:' PWM'},
  {k:'spdHigh',l:'HIGH power',min:0,max:255,u:' PWM'},
  {k:'minPwm',l:'Motor start boost',min:0,max:200,u:' PWM',h:'If LOW only hums, raise this (e.g. 60).'},
  {k:'ctrMs',l:'Centre hold time (MANUAL speed mode)',min:500,max:4000,step:100,u:' ms'}]],
 ['Steering',[
  {k:'mode',l:'Steering mode',sel:['Zones – 4 directions (centre box)','Proportional – smooth joystick','Zone map – wedges (Up/Down/Left/Right wedges, dead centre & corners)'],h:'Zone map: the zone with the most pressure wins. The centre-box sliders below are not used in Zone map mode.'},
  {k:'dzX',l:'Centre box width ("Nothing" area)',min:5,max:90,u:'%'},
  {k:'dzY',l:'Centre box height',min:5,max:90,u:'%'},
  {k:'hold',l:'Hold time before moving',min:0,max:1000,step:10,u:' ms',h:'A new direction must be held this long. Stopping is always instant.'},
  {k:'diag',l:'Ambiguous-diagonal band',min:0,max:40,u:'%',h:'Presses near a corner diagonal (half Up, half Left) don\'t start a new command; the current one continues. Zone map: another zone must be this much stronger to take over.'}]],
 ['Sensors',[
  {k:'noise',l:'Per-cell noise floor',min:0,max:200,h:'Cells below this count as 0.'},
  {k:'sThld',l:'Sensor chip threshold',min:0,max:500,h:'Sent to both sensors (factory 50). Lower = more sensitive.'},
  {k:'smooth',l:'Smoothing (moving average)',min:0,max:80,u:'%',h:'Steadies the centre dot. Releasing is never delayed.'},
  {k:'drift',l:'Drift tracking: re-zero the sensors slowly while the tongue is idle',chk:1},
  {k:'autoCal',l:'Auto-calibrate each time the mouthpiece connects',chk:1}]],
 ['Orientation',[
  {k:'layout',l:'How the two sensors are placed',sel:LAYOUTS},
  {k:'swapS',l:'Swap positions of sensor 1 and sensor 2',chk:1},
  {k:'flip1V',l:'Sensor 1: flip front ↔ back',chk:1},{k:'flip1H',l:'Sensor 1: flip left ↔ right',chk:1},
  {k:'flip2V',l:'Sensor 2: flip front ↔ back',chk:1},{k:'flip2H',l:'Sensor 2: flip left ↔ right',chk:1},
  {btn:'Rotate sensor 1 by 180°',f:()=>{sendSet('flip1V',cfg.flip1V?0:1);sendSet('flip1H',cfg.flip1H?0:1);}},
  {btn:'Rotate sensor 2 by 180°',f:()=>{sendSet('flip2V',cfg.flip2V?0:1);sendSet('flip2H',cfg.flip2H?0:1);}}]],
 ['Batteries',[
  {k:'mBat',l:'A LiPo is connected to the XIAO (show mouthpiece battery)',chk:1,h:'Leave OFF while the XIAO runs from USB – the reading is meaningless without a battery.'},
  {k:'lowBat',l:'Mouthpiece battery: stop and disengage below',min:3000,max:3900,step:50,u:' mV',h:'Only used when the box above is ticked.'},
  {k:'vEn',l:'Car battery voltage sensor connected to GPIO 34',chk:1,h:'Needs a voltage divider (e.g. 30 kΩ from battery + to GPIO 34, 7.5 kΩ from GPIO 34 to GND). Never connect the battery straight to the pin.'},
  {k:'vDiv',l:'Divider ratio × 100',min:100,max:2000,h:'30k/7.5k = 500 (ratio 5). Adjust until the dashboard matches your multimeter.'},
  {k:'carLow',l:'Car battery warning below',min:0,max:20000,step:100,u:' mV',h:'0 = off. Example: 6600 for a 2-cell LiPo.'}]],
 ['Mouthpiece battery saving & update',[
  {k:'xIdle',l:'Mouthpiece dozes after no touch for',min:0,max:600,step:5,u:' s',h:'0 = never. While dozing it checks the sensors 5× a second and sleeps in between. Any touch wakes it at once. Needs mouthpiece firmware v6.'},
  {k:'xDozeMs',l:'Doze check interval',min:100,max:500,step:50,u:' ms',h:'The very first touch after a doze can take up to this long to be noticed. Lower = quicker wake, higher = longer battery.'},
  {btn:'📡 Put mouthpiece in UPDATE mode (wireless)',f:()=>{if(confirm('The car goes to E-STOP and the mouthpiece restarts into Bluetooth update mode (shows up as "AdaDFU"). Then send MobiTongue_XIAO.ino.zip with the nRF Connect app - see README v9. Continue?'))send('xota');}}]],
 ['Feedback',[
  {k:'buzz',l:'Buzzer on GPIO 25',chk:1,h:'Active buzzer (3.3 V type, or 5 V type through a transistor). 2 short beeps = engaged, 1 long = disengaged, 3 short = link lost.'}]]
];
/* ---------- build UI ---------- */
let cells=[],curW=0,curH=0;
function buildMap(W,H){
  curW=W;curH=H;const g=$('grid');g.innerHTML='';cells=[];
  g.style.gridTemplateColumns=`repeat(${W},1fr)`;g.style.gridTemplateRows=`repeat(${H},1fr)`;
  for(let i=0;i<W*H;i++){const d=document.createElement('div');d.className='c';d.textContent='0';g.appendChild(d);cells.push(d);}
  const gw=$('gw');gw.style.aspectRatio=W+'/'+H;gw.style.maxWidth=`min(100%, calc(68vh * ${W/H}))`;
  layoutZones();
}
const rawCells=[[],[]];
for(let s=0;s<2;s++)for(let i=0;i<32;i++){const d=document.createElement('div');d.className='c';d.textContent='0';$('rg'+s).appendChild(d);rawCells[s].push(d);}
function buildSettings(){
  const box=$('settings');box.innerHTML='';
  SCHEMA.forEach(([title,items],gi)=>{
    const det=document.createElement('details');if(gi===0)det.open=true;
    det.innerHTML='<summary>'+title+'</summary>';
    items.forEach(s=>{
      const w=document.createElement('div');
      if(s.btn){w.style.display='inline-block';w.style.margin='4px 6px 4px 0';const b=document.createElement('button');b.textContent=s.btn;b.onclick=s.f;w.appendChild(b);}
      else if(s.chk){w.className='chk';w.innerHTML=`<input type="checkbox" id="s_${s.k}"><label for="s_${s.k}">${s.l}</label>`;}
      else if(s.sel){w.className='set';w.innerHTML=`<label>${s.l}</label><select id="s_${s.k}">${s.sel.map((o,i)=>`<option value="${i}">${o}</option>`).join('')}</select>`;}
      else{w.className='set';w.innerHTML=`<label><span>${s.l}</span><span id="o_${s.k}"></span></label><input type="range" id="s_${s.k}" min="${s.min}" max="${s.max}" step="${s.step||1}">`;}
      det.appendChild(w);
      if(s.h){const h=document.createElement('div');h.className='h';h.style.margin=s.chk?'-6px 0 8px 25px':'-6px 0 8px';h.textContent=s.h;det.appendChild(h);}
    });
    box.appendChild(det);
  });
  SCHEMA.forEach(([,items])=>items.forEach(s=>{
    if(s.btn)return;const el=$('s_'+s.k);
    if(s.chk)el.onchange=()=>sendSet(s.k,el.checked?1:0);
    else if(s.sel)el.onchange=()=>sendSet(s.k,+el.value);
    else{el.oninput=()=>{$('o_'+s.k).textContent=el.value+(s.u||'');};el.onchange=()=>sendSet(s.k,+el.value);}
  }));
  showCfg();
}
const TH=[['tAct','vAct','act'],['tMed','vMed','thrMed'],['tHigh','vHigh','thrHigh'],['tEng','vEng','engThr']];
function showCfg(){
  SCHEMA.forEach(([,items])=>items.forEach(s=>{
    if(s.btn)return;const el=$('s_'+s.k);if(!el||document.activeElement===el)return;
    if(s.chk)el.checked=!!cfg[s.k];else el.value=cfg[s.k];
    if($('o_'+s.k))$('o_'+s.k).textContent=cfg[s.k]+(s.u||'');
  }));
  document.querySelectorAll('#smode button').forEach(b=>b.classList.toggle('on',+b.dataset.m===cfg.spdMode));
  $('tiers').classList.toggle('manual',cfg.spdMode==1);
  ['spdLow','spdMed','spdHigh'].forEach((k,i)=>$('sl'+i).textContent=cfg[k]+' PWM');
  TH.forEach(([s,v,k])=>{if(document.activeElement!==$(s))$(s).value=cfg[k];$(v).textContent=cfg[k];});
  $('qCs').checked=!!cfg.ctrSpd;$('ctrRow').style.display=cfg.spdMode==1?'':'none';
  $('spdHint').textContent=cfg.spdMode==0?'speed follows how hard you press':'keys 1 / 2 / 3';
  const D=dims();if(D.W!==curW||D.H!==curH)buildMap(D.W,D.H);
  layoutZones();labels();
  if(typeof wheelCfg==='function'&&$('wmo0'))wheelCfg();
}
function sendSet(k,v){cfg[k]=v;send('set '+k+' '+v);showCfg();}
// keep LOW < MEDIUM < HIGH when one threshold is moved
function setThreshold(k,v){
  v=Math.max(0,Math.min(400,Math.round(v)));sendSet(k,v);if(k==='engThr')return;
  if(k==='act'){if(cfg.thrMed<=v)sendSet('thrMed',Math.min(399,v+20));if(cfg.thrHigh<=cfg.thrMed)sendSet('thrHigh',Math.min(400,cfg.thrMed+20));}
  if(k==='thrMed'){if(cfg.act>=v)sendSet('act',Math.max(0,v-20));if(cfg.thrHigh<=v)sendSet('thrHigh',Math.min(400,v+20));}
  if(k==='thrHigh'){if(cfg.thrMed>=v)sendSet('thrMed',Math.max(1,v-20));if(cfg.act>=cfg.thrMed)sendSet('act',Math.max(0,cfg.thrMed-20));}
}
function dims(){const up=cfg.layout==0||cfg.layout==3,sbs=cfg.layout==0||cfg.layout==2,sw=up?4:8,sh=up?8:4;return{up,sbs,sw,sh,W:sbs?2*sw:sw,H:sbs?sh:2*sh};}
function mapCell(s,r,c){const D=dims();const fV=s==0?cfg.flip1V:cfg.flip2V,fH=s==0?cfg.flip1H:cfg.flip2H;const side=cfg.swapS?1-s:s;let gr,gc;
  if(D.up){gr=fV?7-c:c;gc=fH?3-r:r;}else{gr=fV?3-r:r;gc=fH?7-c:c;}
  const ro=D.sbs?0:side*D.sh,co=D.sbs?side*D.sw:0;return(ro+gr)*D.W+co+gc;}
function labels(){
  const D=dims();const a=cfg.swapS?2:1,b=cfg.swapS?1:2;
  $('lblA').textContent=(D.sbs?'Left half: ':'Front (top) half: ')+'Sensor '+a;
  $('lblB').textContent=(D.sbs?'Right half: ':'Back (bottom) half: ')+'Sensor '+b;
  $('rt0').textContent='Sensor 1 (addr 1) → '+(D.sbs?(a==1?'LEFT':'RIGHT'):(a==1?'FRONT':'BACK'));
  $('rt1').textContent='Sensor 2 (addr 2) → '+(D.sbs?(b==2?'RIGHT':'LEFT'):(b==2?'BACK':'FRONT'));
  const sm=$('seam').style;if(D.sbs){sm.left='50%';sm.top='-6px';sm.bottom='-6px';sm.width='2px';sm.height='';sm.right='';sm.marginLeft='-1px';sm.marginTop='0';}
  else{sm.top='50%';sm.left='-6px';sm.right='-6px';sm.height='2px';sm.width='';sm.bottom='';sm.marginTop='-1px';sm.marginLeft='0';}
}
// ZONE MAP (steering mode 2) - same rule as the car: 0 up,1 down,2 left,3 right,-1 dead
function cellZone(c,r,W,H){const nx=((c+.5)/W)*2-1,ny=1-((r+.5)/H)*2,ax=Math.abs(nx),ay=Math.abs(ny);
  if(ax<2/W&&ay<2/H)return -1;if(ax>1-1.5/W&&ay>1-1.5/H)return -1;if(ay>=ax-1e-4)return ny>0?0:1;return nx<0?2:3;}
const ZCLS=['zU','zD','zL','zR'];
function layoutZones(){
  const zm=cfg.mode==2;$('zleg').style.display=zm?'flex':'none';
  ['zF','zB','zL','zR'].forEach(id=>$(id).style.display=zm?'none':'');
  cells.forEach((c,i)=>{c.classList.remove('zU','zD','zL','zR','zX','zon');if(zm){const z=cellZone(i%curW,Math.floor(i/curW),curW,curH);c.classList.add(z<0?'zX':ZCLS[z]);}});
  const dx=zm?2/curW:cfg.dzX/100,dy=zm?2/curH:cfg.dzY/100,a=50-dx*50,b=50+dx*50,ay=50-dy*50,by=50+dy*50;
  const put=(id,l,t,w,h)=>{const e=$(id).style;e.left=l+'%';e.top=t+'%';e.width=w+'%';e.height=h+'%';};
  put('zF',a,0,b-a,ay);put('zB',a,by,b-a,100-by);put('zL',0,ay,a,by-ay);put('zR',b,ay,100-b,by-ay);put('zc',a,ay,b-a,by-ay);
  ['zF','zB','zL','zR'].forEach(id=>$(id).classList.toggle('dash',cfg.mode==1));
}
/* ---------- render telemetry ---------- */
const ARW={F:'▲',B:'▼',L:'⟲',R:'⟳',S:'■',a:'◧',b:'◧',c:'◨',d:'◨','0':'⚙','1':'⚙','2':'⚙','3':'⚙'};
const TXT={F:'FORWARD',B:'REVERSE',L:'TURN LEFT',R:'TURN RIGHT',S:'STOP',a:'TEST L FWD',b:'TEST L BACK',c:'TEST R FWD',d:'TEST R BACK','0':'TEST OUTPUT 1','1':'TEST OUTPUT 2','2':'TEST OUTPUT 3','3':'TEST OUTPUT 4'};
const LEV=['LOW','MEDIUM','HIGH'];
function setBar(id,v,t){const b=$(id),f=b.querySelector('.f'),tk=b.querySelector('.t');const p=Math.min(1,Math.abs(v)/255)*50;
  f.style.left=(v>=0?50:50-p)+'%';f.style.width=p+'%';tk.style.left=(50+Math.max(-1,Math.min(1,t/255))*50)+'%';}
function wheel(id,v){const w=$(id),d=$(id+'d');w.classList.toggle('fwd',v>0);w.classList.toggle('back',v<0);
  d.textContent=v>0?'▲ FORWARD':v<0?'▼ BACKWARD':'■ STOP';$(id+'v').textContent='power '+Math.abs(v);}
function pill(id,txt,cls){const p=$(id);p.textContent=txt;p.className='pill '+(cls||'');p.style.display='';}
function heat(arr,vals){let mx=40;for(const v of vals)if(v>mx)mx=v;
  vals.forEach((v,i)=>{const c=arr[i];if(!c)return;c.textContent=v;
    if(v>0){const a=Math.min(1,v/mx);c.style.background=`hsl(${210-210*a},75%,${22+30*a}%)`;c.style.color='#fff';}
    else{c.style.background='';c.style.color='';}});}
let peaks=[];
function meter(p,tier){
  const now=Date.now();peaks.push([now,p]);while(peaks.length&&now-peaks[0][0]>3000)peaks.shift();
  const pk=Math.max(0,...peaks.map(x=>x[1]));
  const M=Math.max(cfg.thrHigh*1.35,cfg.engReq?cfg.engThr*1.1:0,pk*1.05,100);const pc=v=>Math.min(100,v/M*100);
  const b=[0,cfg.act,cfg.thrMed,cfg.thrHigh,M];
  for(let i=0;i<4;i++){const s=$('sg'+i);s.style.left=pc(b[i])+'%';s.style.width=(pc(b[i+1])-pc(b[i]))+'%';s.classList.toggle('cur',tier+1===i);}
  $('needle').style.left=pc(p)+'%';$('peakM').style.left=pc(pk)+'%';
  $('engM').style.left=pc(cfg.engThr)+'%';$('engM').style.display=cfg.engReq?'':'none';
  $('mlbl').innerHTML=[cfg.act,cfg.thrMed,cfg.thrHigh].map(v=>`<span style="left:${pc(v)}%">${v}</span>`).join('');
  $('pNow').textContent=p;$('pPeak').textContent=pk;meter.peak=pk;
}
function render(m){
  lastRx=Date.now();
  if(m.w!==curW||m.h!==curH)buildMap(m.w,m.h);
  if(!m.rw){m.rw=new Array(64);for(let s=0;s<2;s++)for(let r=0;r<4;r++)for(let c=0;c<8;c++)m.rw[s*32+r*8+c]=m.g[mapCell(s,r,c)]||0;}
  heat(cells,m.g);heat(rawCells[0],m.rw.slice(0,32));heat(rawCells[1],m.rw.slice(32));
  const dot=$('dot');
  if(m.p>0){dot.style.display='block';dot.style.left=(50+m.x*50)+'%';dot.style.top=(50-m.y*50)+'%';dot.classList.toggle('weak',!m.pr);}
  else dot.style.display='none';
  ['F','B','L','R'].forEach(k=>$('z'+k).classList.toggle('act',m.d===k));
  $('zc').classList.toggle('act',!!m.ic);
  if(cfg.mode==2){const zi={F:0,B:1,L:2,R:3}[m.d];cells.forEach((c,i)=>c.classList.toggle('zon',zi!==undefined&&cellZone(i%curW,Math.floor(i/curW),curW,curH)===zi));}
  $('zcp').style.width=(m.go?m.ep:0)+'%';
  $('zct').textContent=m.go?(m.en?'Disengaging ':'Engaging ')+m.ep+'%':'Nothing';
  $('sac').textContent=m.ac!=null?m.ac+(m.f==='broad'?' FLAT':''):'–';
  $('sx').textContent=m.p>0?m.x.toFixed(2):'–';$('sy').textContent=m.p>0?m.y.toFixed(2):'–';
  $('sp').textContent=m.p;$('sc').textContent=m.ic?'CENTRE':(TXT[m.c]||m.c);
  $('arrow').textContent=ARW[m.d]||'■';$('arrow').classList.toggle('go',m.d!=='S');
  $('dirTxt').textContent=TXT[m.d]||m.d;
  // speed tier display
  const ev=m.ev;const tb=$('tierBadge');tb.className='';
  const LIM=Math.round(255*cfg.maxPct/100),tpw=Math.min(cfg.turnPwr,LIM);
  const spdNow=ev>=0?Math.min(LIM,[cfg.spdLow,cfg.spdMed,cfg.spdHigh][ev]):0;
  if('LRabcd0123'.includes(m.d)&&m.d!=='S'){tb.textContent='TURN POWER · '+tpw+' PWM'+(tpw<cfg.turnPwr?' (limited)':'');}else if(ev>=0){tb.textContent=LEV[ev]+' SPEED · '+spdNow+' PWM';tb.classList.add('t'+ev);}else tb.textContent=m.p>0?'PRESS HARDER':'NO PRESS';
  document.querySelectorAll('#tiers button').forEach(b=>{const l=+b.dataset.l;b.className='';
    const lit=cfg.spdMode==0?l===m.ti:l===cfg.level;if(lit){b.classList.add('t'+l);if(ev===l)b.classList.add('cur');}});
  pill('pSpd','Speed: '+(cfg.spdMode==0?(m.ti>=0?'AUTO · '+LEV[m.ti]:'AUTO'):'MANUAL · '+LEV[cfg.level]),'info');
  meter(m.p,m.ti);
  let sub;
  if(m.m)sub='Manual test drive';else if(m.cal)sub='Calibrating – keep tongue off…';
  else if(m.f==='estop')sub='E-STOP active – press ARM to drive';else if(m.f==='link')sub='No data from mouthpiece – stopped';
  else if(m.f==='sensor')sub='Sensor read errors – stopped';
  else if(m.f==='broad')sub='Flat-tongue press – stopped (never a command)';
  else if(m.f==='battery')sub='Mouthpiece battery low – stopped';
  else if(m.f==='hot')sub='Mouthpiece too hot – stopped';
  else if(m.f==='oldfw')sub='Mouthpiece firmware too old – re-upload MobiTongue_XIAO.ino v3';
  else if(m.go)sub=(m.en?'Disengage':'Engage')+' gesture: keep pressing hard in the centre… '+m.ep+'%';
  else if(m.gt==='diseng')sub='DISENGAGED – press HARD in the centre and hold to engage';
  else if(m.gt==='release')sub='Engaged – release your tongue first, then steer';
  else if(m.ic)sub=cfg.spdMode==1&&cfg.ctrSpd?'Centre – keep holding to change speed':'Centre – nothing';
  else if(!m.pr)sub=m.p>0?`Press too light (${m.p} < ${cfg.act})`:'No press';
  else if(m.d==='S'&&m.c!=='S')sub='Hold it… ('+TXT[m.c]+')';
  else if(m.d==='L'||m.d==='R')sub='Spin turn · '+tpw+' PWM'+(m.k?' · KICK':'');
  else sub='Pressure '+m.p;
  $('subTxt').textContent=sub;
  $('cmdSrc').textContent=m.m?'from MANUAL buttons':(m.d!=='S'?'from TONGUE':'');
  wheel('whL',m.l);wheel('whR',m.r);
  setBar('bl',m.l,m.tl);setBar('br',m.r,m.tr);$('vl').textContent=m.l;$('vr').textContent=m.r;
  armed=!!m.a;const ab=$('arm');ab.textContent=armed?'ARMED':'ARM';ab.classList.toggle('armed',armed);
  pill('pBle',m.b?(xDoze?`Mouthpiece: dozing · ${m.fps} fps (touch to wake)`:`Mouthpiece: connected · ${m.fps} fps`):'Mouthpiece: searching…',m.b?(xDoze||m.fps>=20?'ok':m.fps>=12?'warn':'bad'):'bad');
  $('fps').textContent=m.fps+' fps';
  if(cfg.mBat&&m.bat>3000){const v=m.bat/1000;pill('pBat','Mouthpiece battery: '+v.toFixed(2)+' V',v>3.6?'ok':v>3.45?'warn':'bad');}else $('pBat').style.display='none';
  if(m.vc>500){pill('pCar','Car battery: '+(m.vc/1000).toFixed(2)+' V','info');}else $('pCar').style.display='none';
  const pf=$('pFail');if(m.f){pill('pFail',FAILS[m.f]||m.f,'bad');}else pf.style.display='none';
  engUI(m);
  if(cfg.maxPct<100)pill('pLim','Speed limit '+cfg.maxPct+'%','warn');else $('pLim').style.display='none';
  $('jx').textContent=m.jx!=null?m.jx:0;$('jy').textContent=m.jy!=null?m.jy:0;
  nowUI(m,ev,sub);
  if(demo){const lv=(m.d==='F'||m.d==='B')?ev:-1;if(m.d!==lastCmd||lv!==lastLv){
    log('Command: '+TXT[m.d]+(lv>=0?' - '+LEV[lv]+' speed':''));lastCmd=m.d;lastLv=lv;}}
  if(wiz)wizTick(m);
}
const FAILS={estop:'E-STOP',link:'NO VALID DATA – STOPPED',sensor:'SENSOR ERROR',broad:'FLAT-TONGUE STOP',battery:'MOUTHPIECE BATTERY LOW',hot:'MOUTHPIECE TOO HOT',oldfw:'XIAO FIRMWARE TOO OLD'};
function engUI(m){
  const box=$('engBox');box.className='';let ic,t,st;
  if(!cfg.engReq){ic='🔓';t='ENGAGE GESTURE OFF';st='Tongue always active while ARMED (Settings → Engage & safety stops)';}
  else if(m.go){box.className='ing';ic='⏳';t=(m.en?'DISENGAGING… ':'ENGAGING… ')+m.ep+'%';st='Keep pressing hard in the centre';}
  else if(m.en&&m.gt==='release'){box.className='rel';ic='✋';t='ENGAGED – RELEASE TONGUE';st='Let go completely, then steer';}
  else if(m.en){box.className='on';ic='✅';t='ENGAGED';st='Steer with your tongue. Hard centre hold again = disengage';}
  else{ic='🔒';t='DISENGAGED';st=m.a?'Press HARD in the centre and hold '+(cfg.engMs/1000).toFixed(1)+' s to engage':'E-STOP active – press ARM first';}
  $('engIc').textContent=ic;$('engT').textContent=t;$('engS').textContent=st;
  $('engBar').firstElementChild.style.width=(m.go?m.ep:(m.en?100:0))+'%';
  $('engBar').firstElementChild.style.background=m.go?'#a78bfa':'var(--ok)';
  pill('pEng',!cfg.engReq?'ENGAGE OFF':m.en?(m.gt==='release'?'ENGAGED · release':'ENGAGED'):'DISENGAGED',m.en?(m.gt==='release'?'warn':'ok'):'');
}
function nowUI(m,ev,sub){
  const lv=(m.d==='F'||m.d==='B')&&ev>=0?' · '+LEV[ev]:'';
  $('nowA').textContent=ARW[m.d]||'■';$('nowT').textContent=(TXT[m.d]||m.d)+lv+(m.m?' (manual)':'');
  $('nowT').style.color=m.f?'var(--bad)':m.d!=='S'?'#9cc9ff':'';$('nowS').textContent=sub;
}
/* ---------- log ---------- */
let logLines=[],lastCmdRow=null,lastCmdT=0;
function logCat(s){if(/^Command/.test(s))return'cmd';if(/ENGAGED|DISENGAGED|^Ready|^ARMED|cleared$/.test(s))return'eng';
  if(/STOP|safety|fail|error|old|WARNING|watchdog|BROWN|CRASH|lost|Can't/i.test(s))return'safe';
  if(/setting|threshold|Speed mode|limiter|level|Calibrat|Orientation|Defaults|counters|gesture/i.test(s))return'set';return'';}
function log(s){const l=$('log'),now=new Date(),z=n=>String(n).padStart(2,'0'),t=z(now.getHours())+':'+z(now.getMinutes())+':'+z(now.getSeconds())+'.'+Math.floor(now.getMilliseconds()/100);
  const c=logCat(s),d=document.createElement('div');
  if(c==='cmd'){if(lastCmdRow){const sec=(Date.now()-lastCmdT)/1000;lastCmdRow.querySelector('.dur').textContent='lasted '+sec.toFixed(1)+' s';}
    lastCmdRow=d;lastCmdT=Date.now();}
  d.className=c+(c==='cmd'&&!/STOP/.test(s)?' go':'');
  d.innerHTML='<span class="tm"></span><span class="tx"></span><span class="dur"></span>';
  d.querySelector('.tm').textContent=t;d.querySelector('.tx').textContent=s;
  l.appendChild(d);logLines.push(t+'  '+s);if(logLines.length>5000)logLines.shift();
  while(l.childNodes.length>600)l.removeChild(l.firstChild);
  $('logCount').textContent=logLines.length+' events';
  if($('logAuto').checked)l.scrollTop=1e9;}
document.querySelectorAll('.lf button[data-f]').forEach(b=>b.onclick=()=>{document.querySelectorAll('.lf button[data-f]').forEach(x=>x.classList.toggle('on',x===b));
  $('log').className=b.dataset.f?'f-'+b.dataset.f:'';$('log').scrollTop=1e9;});
$('logClr').onclick=()=>{$('log').innerHTML='';logLines=[];lastCmdRow=null;$('logCount').textContent='';};
$('logDl').onclick=()=>{const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([logLines.join('\r\n')],{type:'text/plain'}));
  a.download='mobitongue-log-'+new Date().toISOString().slice(0,19).replace(/[:T]/g,'-')+'.txt';a.click();};
/* ---------- link health ---------- */
function hs(id,v,cls){const e=$(id);e.className='stat '+(cls||'');e.querySelector('.v').textContent=v;}
let xDoze=0;
function health(k){
  xDoze=k.b&&k.dz?1:0;
  hs('hLoop',k.lp+' ms',k.lp>100?'bad':k.lp>30?'warn':'ok');
  const up=k.up||0,bo=k.bo||0;hs('hUp',(up>=3600?Math.floor(up/3600)+' h '+Math.floor(up%3600/60)+' min':Math.floor(up/60)+' min '+up%60+' s')+(bo?' · '+bo+' brown-out'+(bo>1?'s':''):''),bo?'bad':'');
  if(!k.b){['hHz','hLost','hCrc','hDup','hGap','hRssi','hTmp','hFw','hRead','hTxf'].forEach(i=>hs(i,'–'));if(k.old)hs('hFw','TOO OLD','bad');return;}
  if(k.xf>=4){const t=k.r1+k.r2;hs('hRead',k.r1+' + '+k.r2+' ms',t>60?'bad':t>30?'warn':'ok');hs('hTxf',k.txf,k.txf?'warn':'ok');}
  else{hs('hRead','needs XIAO v4','warn');hs('hTxf','needs XIAO v4','warn');}
  if(k.dz)hs('hHz',k.hz+' /s · dozing','ok');else hs('hHz',k.hz+' /s',k.hz>=20?'ok':k.hz>=12?'warn':'bad');
  hs('hLost',k.lost,k.lost>50?'warn':'');hs('hCrc',k.crc,k.crc?'warn':'');hs('hDup',k.dup+' / '+k.ooo,(k.dup||k.ooo)?'warn':'');
  hs('hGap',k.gap+' ms',k.gap>cfg.linkTo?'bad':k.gap>120?'warn':'ok');
  hs('hRssi',k.rssi+' dBm',k.rssi>-70?'ok':k.rssi>-85?'warn':'bad');
  hs('hTmp',k.xt+' °C'+(k.xw?' · WDT reset':''),cfg.tMax&&k.xt>=cfg.tMax-3?'bad':'');
  hs('hFw',k.old?'TOO OLD':'v'+k.xf+' · thr '+k.xth,k.old?'bad':'ok');
}
/* ---------- connection ---------- */
function connect(){
  if(!location.hostname||location.protocol==='file:'||/[?&]demo/.test(location.search)){startDemo();return;}
  try{ws=new WebSocket('ws://'+location.hostname+':81/');}catch(e){startDemo();return;}
  ws.onopen=()=>{pill('pLink','Dashboard: connected','ok');};
  ws.onmessage=e=>{let m;try{m=JSON.parse(e.data);}catch(_){return;}
    if(m.t==='s')render(m);else if(m.t==='lk')health(m);else if(m.t==='cfg'){delete m.t;if(!connect.got){log('Settings loaded from the car');connect.got=1;}Object.assign(cfg,m);showCfg();}else if(m.t==='log')log(m.m);};
  ws.onclose=()=>{connect.got=0;pill('pLink','Dashboard: disconnected','bad');if(!demo)setTimeout(connect,1500);};
}
function send(s){if(demo)demoCmd(s);else if(ws&&ws.readyState===1)ws.send(s);}
setInterval(()=>{if(!demo&&ws&&ws.readyState===1&&Date.now()-lastRx>1500)pill('pLink','Dashboard: connected, no data','warn');},500);
/* ---------- controls ---------- */
$('estop').onclick=()=>send('estop');
$('engOn').onclick=()=>send('engage');$('engOff').onclick=()=>send('disengage');
$('rstStats').onclick=()=>send('resetstats');
$('arm').onclick=()=>send(armed?'estop':'arm');
$('cal').onclick=()=>send('cal');
$('clr').onclick=()=>send('clearcal');
$('defs').onclick=()=>{if(confirm('Restore all settings to defaults?'))send('defaults');};
$('demoBtn').onclick=()=>{if(!demo){if(ws){ws.onclose=null;ws.close();}startDemo();}};
document.querySelectorAll('#smode button').forEach(b=>b.onclick=()=>sendSet('spdMode',+b.dataset.m));
document.querySelectorAll('#tiers button').forEach(b=>b.onclick=()=>{if(cfg.spdMode==1)sendSet('level',+b.dataset.l);});
TH.forEach(([s,v,k])=>{$(s).oninput=()=>{$(v).textContent=$(s).value;};$(s).onchange=()=>setThreshold(k,+$(s).value);});
document.querySelectorAll('.thr button').forEach(b=>b.onclick=()=>{if(meter.peak>0)setThreshold(b.dataset.u,meter.peak);});
$('qCs').onchange=()=>sendSet('ctrSpd',$('qCs').checked?1:0);
let manDir=null,manTimer=null;
const OUTS=['Output 1 · Driver 1 OUT1/OUT2','Output 2 · Driver 1 OUT3/OUT4','Output 3 · Driver 2 OUT1/OUT2','Output 4 · Driver 2 OUT3/OUT4'];
const OPINS=['GPIO 13/14, EN 32','GPIO 26/27, EN 33','GPIO 18/19, EN 23','GPIO 21/22, EN 4'];
const WPOS=['Front Left','Front Right','Rear Left','Rear Right'];
$('wsRows').innerHTML=OUTS.map((o,k)=>`<div class="wrow"><div>${o}<small>${OPINS[k]}</small></div>
  <button data-d="${k}">Spin ▲ (hold)</button><select id="wmo${k}">${WPOS.map((w,i)=>`<option value="${i}">${w}</option>`).join('')}</select>
  <label><input type="checkbox" id="wmi${k}">Reverse</label></div>`).join('');
for(let k=0;k<4;k++){$('wmo'+k).onchange=()=>sendSet('mo'+k,+$('wmo'+k).value);$('wmi'+k).onchange=()=>sendSet('mi'+k,$('wmi'+k).checked?1:0);}
function wheelCfg(){const used=[];for(let k=0;k<4;k++){if(document.activeElement!==$('wmo'+k))$('wmo'+k).value=cfg['mo'+k];$('wmi'+k).checked=!!cfg['mi'+k];used.push(+cfg['mo'+k]);}
  $('wsWarn').style.display=new Set(used).size<4?'block':'none';}
const manBtns=()=>document.querySelectorAll('#pad button,.mt button,.wrow button[data-d]');
function manStart(d){manDir=d;send('man '+d);clearInterval(manTimer);manTimer=setInterval(()=>send('man '+manDir),150);
  manBtns().forEach(b=>b.classList.toggle('held',b.dataset.d===d));}
function manStop(){if(!manDir)return;manDir=null;clearInterval(manTimer);send('man X');manBtns().forEach(b=>b.classList.remove('held'));}
manBtns().forEach(b=>{b.onpointerdown=e=>{e.preventDefault();b.setPointerCapture(e.pointerId);manStart(b.dataset.d);};
  b.onpointerup=b.onpointercancel=manStop;});
const KEYS={ArrowUp:'F',ArrowDown:'B',ArrowLeft:'L',ArrowRight:'R'};
document.addEventListener('keydown',e=>{if(/INPUT|SELECT/.test(e.target.tagName))return;
  if(e.code==='Space'){e.preventDefault();send('estop');return;}
  if(e.key>='1'&&e.key<='3'){sendSet('spdMode',1);sendSet('level',+e.key-1);return;}
  const d=KEYS[e.key];if(d&&!e.repeat){e.preventDefault();manStart(d);}});
document.addEventListener('keyup',e=>{if(KEYS[e.key])manStop();});
window.addEventListener('blur',manStop);
/* ---------- orientation wizard ---------- */
let wiz=null;
const WZ={sbs:['TOP-LEFT corner of the LEFT sensor','TOP-RIGHT corner of the LEFT sensor','TOP-LEFT corner of the RIGHT sensor','TOP-RIGHT corner of the RIGHT sensor'],
          stk:['TOP-LEFT corner of the FRONT sensor','TOP-RIGHT corner of the FRONT sensor','TOP-LEFT corner of the BACK sensor','TOP-RIGHT corner of the BACK sensor']};
$('wizBtn').onclick=()=>{send('estop');wiz={stage:'layout'};wizShow();};
function wizCancel(){wiz=null;$('wiz').style.display='none';}
function wizLayout(sbs){wiz={stage:'press',sbs:!!sbs,i:0,pts:[],holdS:-1,holdT:0,release:false,adv:false,relT:0,msg:''};wizShow();}
function wizShow(){
  const b=$('wiz');b.style.display='block';
  if(wiz.stage==='layout'){
    b.innerHTML=`<p><b>Orientation wizard</b> – the car is on E-STOP while you do this.</p>
<p>Hold the mouthpiece the way it sits in the mouth. <b>TOP</b> = towards the front teeth (forward). <b>LEFT</b> = the user's left. Press with a fingertip.</p>
<p>How are the two sensors placed?</p>
<div class="btns"><button class="on" id="wzA">Side by side (left + right)</button><button class="on" id="wzB">One in front of the other</button><button id="wzC">Cancel</button></div>`;
    $('wzA').onclick=()=>wizLayout(1);$('wzB').onclick=()=>wizLayout(0);$('wzC').onclick=wizCancel;return;}
  if(wiz.stage==='done'){b.innerHTML=wiz.html;$('wzC').onclick=wizCancel;$('wzArm').onclick=()=>{send('arm');wizCancel();};return;}
  const L=wiz.sbs?WZ.sbs:WZ.stk;
  b.innerHTML=`<p class="muted">Step ${wiz.i+1} of 4</p><p class="big2">Press and hold the <b>${L[wiz.i]}</b></p>
<p id="wizSt" class="muted">${wiz.msg||'Waiting for a press…'}</p><div class="btns"><button id="wzC">Cancel</button></div>`;
  $('wzC').onclick=wizCancel;
}
function wizTick(m){
  if(wiz.stage!=='press')return;
  const thr=Math.max(10,cfg.noise*2);const T=[0,0];m.rw.forEach((v,i)=>T[i<32?0:1]+=v);
  const now=Date.now(),st=$('wizSt');
  if(wiz.release){
    if(T[0]<thr&&T[1]<thr){if(!wiz.relT)wiz.relT=now;
      if(now-wiz.relT>300){wiz.release=false;wiz.relT=0;if(wiz.adv){wiz.i++;wiz.msg='';}if(wiz.i>=4)wizFinish();else wizShow();}}
    else wiz.relT=0;
    return;}
  const s=T[0]>=T[1]?0:1;
  if(T[s]<thr){wiz.holdS=-1;if(st)st.textContent=wiz.msg||'Waiting for a press…';return;}
  if(s!==wiz.holdS){wiz.holdS=s;wiz.holdT=now;}
  const held=now-wiz.holdT;
  if(st)st.textContent=`Felt on Sensor ${s+1} – keep holding… ${Math.min(100,Math.round(held/8))}%`;
  if(held<800)return;
  let sr=0,sc=0,t=0;for(let k=0;k<32;k++){const v=m.rw[s*32+k];t+=v;sr+=v*Math.floor(k/8);sc+=v*(k%8);}
  const p={s,r:sr/t,c:sc/t},i=wiz.i;
  const fail=msg=>{wiz.msg='⚠ '+msg+' Release and try again.';wiz.release=true;wiz.adv=false;wiz.holdS=-1;if(st)st.textContent=wiz.msg;};
  if(i===1||i===3){const a=wiz.pts[i-1];
    if(s!==a.s)return fail(`That was Sensor ${s+1}, but the last step was Sensor ${a.s+1}. Press the SAME sensor.`);
    if(Math.max(Math.abs(p.r-a.r)/3,Math.abs(p.c-a.c)/7)<0.25)return fail('That spot is too close to the last one – press right at the other corner.');}
  if(i===2&&s===wiz.pts[0].s)return fail(`That is the same sensor as before (Sensor ${s+1}). Press the OTHER sensor.`);
  wiz.pts[i]=p;wiz.msg='';wiz.release=true;wiz.adv=true;wiz.holdS=-1;
  if(st)st.textContent='✓ Got it – now let go';
}
function wizFinish(){
  const res=[];
  for(const k of [0,2]){const a=wiz.pts[k],b=wiz.pts[k+1];const nr=(b.r-a.r)/3,nc=(b.c-a.c)/7;const up=Math.abs(nr)>=Math.abs(nc);
    res.push({s:a.s,up,fH:up?nr<0:nc<0,fV:up?a.c>3.5:a.r>1.5});}
  const up=res[0].up,layout=wiz.sbs?(up?0:2):(up?3:1);
  const set={layout,swapS:res[0].s===1?1:0};
  res.forEach(o=>{set['flip'+(o.s+1)+'V']=o.fV?1:0;set['flip'+(o.s+1)+'H']=o.fH?1:0;});
  for(const k in set)sendSet(k,set[k]);
  const warn=res[0].up!==res[1].up?'<p style="color:#ffd58a">⚠ The two sensors seem to point different ways. I used the first one\'s direction – check the map and adjust under Settings → Orientation if needed.</p>':'';
  log('Orientation set by wizard: '+LAYOUTS[layout]);
  wiz.stage='done';
  wiz.html=`<p><b>✓ Orientation saved</b></p><p>Layout: ${LAYOUTS[layout]}<br>Left/front sensor: Sensor ${res[0].s+1}</p>${warn}
<p>Test it: press the middle → the centre box lights blue. Press near the front → <b>Up</b> lights. Press left → <b>Left</b> lights.</p>
<div class="btns"><button id="wzArm" class="on">ARM and close</button><button id="wzC">Close (stay stopped)</button></div>`;
  wizShow();
}
/* ---------- demo mode: same algorithm as the ESP32 ---------- */
let sim=null;
function startDemo(){
  demo=true;$('banner').style.display='block';pill('pLink','Dashboard: DEMO','warn');log('Demo mode started');
  sim={down:false,wide:false,px:.5,py:.5,amp:120,downT:0,cand:'S',candT:0,act:'S',prev:'S',kick:0,ol:0,or:0,armed:!!cfg.armBoot,manDir:'S',manT:0,t:performance.now(),cal:0,cs:0,cf:false,tier:-1,
       en:!cfg.engReq,nr:true,engT:0,engLock:false,relT:0,brT:0,lastMove:Date.now(),fail:'',seq:0};
  const gw=$('gw');
  const pos=e=>{const r=gw.getBoundingClientRect();sim.px=Math.max(0,Math.min(1,(e.clientX-r.left)/r.width));sim.py=Math.max(0,Math.min(1,(e.clientY-r.top)/r.height));};
  gw.onpointerdown=e=>{gw.setPointerCapture(e.pointerId);sim.down=true;sim.wide=e.shiftKey;sim.downT=Date.now();sim.amp=60;pos(e);};
  gw.onpointermove=e=>{if(sim.down)pos(e);};
  gw.onpointerup=gw.onpointercancel=()=>sim.down=false;
  gw.onwheel=e=>{e.preventDefault();sim.amp=Math.max(10,Math.min(260,sim.amp-e.deltaY*0.15));sim.downT=0;};
  setInterval(simStep,40);
  setInterval(()=>health({b:1,hz:25,lost:0,crc:0,dup:0,ooo:0,gap:40+Math.round(Math.random()*12),rssi:-55-Math.round(Math.random()*6),xt:31,xf:4,xth:cfg.sThld,xw:0,old:0,r1:9+Math.round(Math.random()*3),r2:9+Math.round(Math.random()*3),txf:0,lp:2,up:Math.round(performance.now()/1000)}),1000);
}
function simEngage(on,why){
  if(!cfg.engReq){sim.nr=true;sim.relT=0;return;}
  if(sim.en===on)return;sim.en=on;sim.nr=true;sim.relT=0;sim.lastMove=Date.now();
  log(on?'ENGAGED - '+why+'. Release your tongue, then steer.':'DISENGAGED - '+why);
}
function demoCmd(s){
  const p=s.split(' ');
  if(p[0]==='set'){cfg[p[1]]=+p[2];showCfg();if(p[1]==='engReq')sim.en=!cfg.engReq;}
  else if(p[0]==='arm'){sim.armed=true;sim.nr=true;log('ARMED - caregiver permission given. User must engage with the gesture.');}
  else if(p[0]==='estop'){sim.armed=false;sim.ol=sim.or=0;simEngage(false,'E-STOP pressed');log('E-STOP - motors off');}
  else if(p[0]==='engage'){if(!sim.armed)log("Can't engage: E-STOP is active - press ARM first");else simEngage(true,'from the dashboard');}
  else if(p[0]==='disengage')simEngage(false,'from the dashboard');
  else if(p[0]==='cal'){sim.cal=Date.now()+1200;log('Calibrating (demo)');}
  else if(p[0]==='clearcal'){log('Calibration cleared (demo)');}
  else if(p[0]==='resetstats'){log('Link counters reset');}
  else if(p[0]==='xota'){sim.armed=false;simEngage(false,'mouthpiece update');log('Mouthpiece is restarting into UPDATE MODE (demo: nothing happens)');}
  else if(p[0]==='defaults'){Object.assign(cfg,DEF);showCfg();log('Defaults restored');}
  else if(p[0]==='man'){if(p[1]==='X')sim.manT=0;else{if(/^[0-3]$/.test(p[1])&&sim.manDir!==p[1])log('Spinning '+OUTS[+p[1]]+' → set as '+WPOS[cfg['mo'+p[1]]]+' (demo: no motors)');sim.manDir=p[1];sim.manT=Date.now()+400;}}
}
function simTier(p,cur){const tl=cfg.act,tm=Math.max(cfg.thrMed,tl+1),th=Math.max(cfg.thrHigh,tm+1);if(p<=0)return -1;
  let t=p>=th?2:p>=tm?1:p>=tl?0:-1;if(cur>t){const tc=cur==2?th:cur==1?tm:tl;if(p>=tc*.9)t=cur;}return t;}
function simStep(){
  const now=performance.now(),dt=Math.min(.1,(now-sim.t)/1000);sim.t=now;
  if(sim.down&&sim.downT)sim.amp=Math.min(260,60+(Date.now()-sim.downT)*0.08); // pressing longer = pressing harder
  const D=dims(),W=D.W,H=D.H,g=new Array(64).fill(0),sig=sim.wide?3.2:.8,amp=sim.wide?sim.amp*.35:sim.amp;
  if(sim.down)for(let r=0;r<H;r++)for(let c=0;c<W;c++){const dx=(c+.5)-sim.px*W,dy=(r+.5)-sim.py*H;
    let v=amp*Math.exp(-(dx*dx+dy*dy)/(2*sig*sig))+Math.random()*4;v-=cfg.noise;g[r*W+c]=v>0?Math.round(v):0;}
  const rw=new Array(64);for(let s=0;s<2;s++)for(let r=0;r<4;r++)for(let c=0;c<8;c++)rw[s*32+r*8+c]=g[mapCell(s,r,c)];
  const calib=Date.now()<sim.cal;
  let tot=0,sx=0,sy=0,ac=0;g.forEach((w,i)=>{if(w>0)ac++;tot+=w;sx+=w*((i%W)+.5);sy+=w*(Math.floor(i/W)+.5);});
  let x=0,y=0;if(tot>0){x=(sx/tot-W/2)/(W/2);y=(H/2-sy/tot)/(H/2);}
  sim.tier=calib?-1:simTier(tot,sim.tier);const pr=sim.tier>=0;
  const broad=cfg.broadPct>0&&tot>=cfg.act&&ac*100>=cfg.broadPct*64;
  const C=control(x,y,tot,pr,Date.now(),W,H,broad,calib,g);
  const turning=C.d==='L'||C.d==='R',ms=Date.now();
  if(C.d!==sim.prev){sim.kick=turning&&cfg.kickMs>0?ms+cfg.kickMs:0;sim.prev=C.d;}
  const lim=255*cfg.maxPct/100,kp=Math.min(lim,cfg.turnPwr*1.25),sg=v=>v>0?kp:v<0?-kp:0;
  const ap=(o,t)=>{const s=(Math.abs(t)<Math.abs(o)||t*o<0)?cfg.brake*dt:cfg.ramp*dt;return o<t?Math.min(t,o+s):Math.max(t,o-s);};
  if(C.hard){sim.ol=sim.or=0;sim.kick=0;}else if(turning&&ms<sim.kick){sim.ol=sg(C.tl);sim.or=sg(C.tr);}else{sim.ol=ap(sim.ol,C.tl);sim.or=ap(sim.or,C.tr);}
  if(C.f!==sim.fail){if(C.f&&C.f!=='estop')log({broad:'STOPPED by safety: flat-tongue press (whole tongue touching)'}[C.f]||('STOPPED by safety: '+C.f));
    else if(sim.fail&&sim.fail!=='estop'&&!C.f)log('Safety stop cleared');sim.fail=C.f;}
  if(sim.nrPrev&&!sim.nr&&sim.en&&sim.armed)log('Ready - tongue released, you can steer now');sim.nrPrev=sim.nr;
  render({t:'s',w:W,h:H,g,rw,x,y,p:Math.round(tot),pr:pr?1:0,ti:sim.tier,ev:C.ev,ic:C.ic?1:0,d:C.d,c:sim.cand,tl:Math.round(C.tl),tr:Math.round(C.tr),
    l:Math.round(sim.ol),r:Math.round(sim.or),k:turning&&ms<sim.kick?1:0,a:sim.armed?1:0,b:1,mtu:247,fps:40,bat:0,m:C.man?1:0,f:C.f,cal:calib?1:0,
    en:sim.en?1:0,ep:C.ep||0,go:C.go?1:0,gt:C.gt||'',ac,jx:Math.round((sim.ol-sim.or)/2/2.55),jy:Math.round((sim.ol+sim.or)/2/2.55)});
}
function control(x,y,tot,pr,now,W,H,broad,calib,g){
  const spd=l=>l==0?cfg.spdLow:l==1?cfg.spdMed:l==2?cfg.spdHigh:0;
  const dzx=cfg.dzX/100,dzy=cfg.dzY/100,rev=cfg.rev/100,tp=cfg.turnPwr,ex=1-1/W,ey=1-1/H,lim=255*cfg.maxPct/100;
  const clamp=v=>Math.max(-lim,Math.min(lim,v));
  const cmdT=(d,b)=>({F:[b,b],B:[-b*rev,-b*rev],R:[tp,-tp],L:[-tp,tp],a:[tp,0],b:[-tp,0],c:[0,tp],d:[0,-tp]}[d]||[0,0]);
  if(!cfg.engReq)sim.en=true;
  if(!sim.armed){sim.act='S';sim.cand='S';sim.engT=0;return{d:'S',tl:0,tr:0,hard:1,f:'estop',ev:-1};}
  if(now<sim.manT){const ev=cfg.spdMode==0&&sim.tier>=0?sim.tier:cfg.level;const[l,r]=cmdT(sim.manDir,spd(ev));return{d:sim.manDir,tl:clamp(l),tr:clamp(r),man:1,f:'',ev};}
  if(broad){if(!sim.brT)sim.brT=now;if(sim.act!=='S'||Math.abs(sim.ol)>1||Math.abs(sim.or)>1){sim.nr=true;sim.relT=0;}sim.act='S';sim.cand='S';sim.engT=0;
    if(cfg.broadDis&&cfg.engReq&&now-sim.brT>=300)simEngage(false,'flat-tongue stop gesture');
    return{d:'S',tl:0,tr:0,hard:1,f:'broad',ev:-1};}
  sim.brT=0;
  const zm=cfg.mode==2,cbx=zm?2.4/W:dzx,cby=zm?2.4/H:dzy;
  const ax=Math.abs(x),ay=Math.abs(y),box=tot>0&&ax<cbx&&ay<cby,ic=pr&&box;
  // engage gesture
  const go=cfg.engReq&&!calib&&box&&tot>=cfg.engThr;let ep=0;
  if(go&&!sim.engLock){if(!sim.engT)sim.engT=now;ep=Math.min(100,Math.round((now-sim.engT)*100/cfg.engMs));
    if(now-sim.engT>=cfg.engMs){simEngage(!sim.en,'centre hold gesture');sim.engLock=true;}}
  else if(!go){sim.engT=0;sim.engLock=false;}
  const gon=go&&!sim.engLock;if(!gon)ep=0;
  // release-first latch
  if(sim.nr){if(!pr&&tot<cfg.act){if(!sim.relT)sim.relT=now;if(now-sim.relT>=200)sim.nr=false;}else sim.relT=0;}
  const amt=(v,dz,e)=>{let a=Math.abs(v)-dz;if(a<=0)return 0;a/=Math.max(.05,e-dz);a=Math.min(1,a);return v<0?-a:a;};
  let dir='S',px=0,py=0;
  if(pr&&!ic){
    if(cfg.mode==0){if(ax<dzx)dir=y>0?'F':'B';else if(ay<dzy)dir=x<0?'L':'R';
      else{const nx=ax/ex,ny=ay/ey,vd=y>0?'F':'B',hd=x<0?'L':'R';
        if(Math.abs(ny-nx)<cfg.diag/100)dir=(sim.act===vd||sim.act===hd)?sim.act:'S';else dir=ny>=nx?vd:hd;}}
    else if(zm){const zs=[0,0,0,0];(g||[]).forEach((w,i)=>{if(w>0){const z=cellZone(i%W,Math.floor(i/W),W,H);if(z>=0)zs[z]+=w;}});
      let best=0;for(let k=1;k<4;k++)if(zs[k]>zs[best])best=k;const ZD='FBLR';
      if(zs[best]>0){dir=ZD[best];const cur=ZD.indexOf(sim.act);if(sim.act!=='S'&&cur>=0&&cur!==best&&zs[cur]>=zs[best]*(1-cfg.diag/100))dir=sim.act;}}
    else{px=amt(x,dzx,ex);py=amt(y,dzy,ey);if(px||py)dir=Math.abs(py)>=Math.abs(px)?(py>0?'F':'B'):(px<0?'L':'R');}
  }
  const light=ic&&(!cfg.engReq||tot<cfg.engThr*.8);
  if(cfg.spdMode==1&&cfg.ctrSpd&&sim.en&&light){if(!sim.cs)sim.cs=now;if(!sim.cf&&now-sim.cs>=cfg.ctrMs){sendSet('level',(cfg.level+1)%3);log('Manual speed level: '+LEV[cfg.level]);sim.cf=true;}}else{sim.cs=0;sim.cf=false;}
  if(dir!==sim.cand){sim.cand=dir;sim.candT=now;}
  const gt=!sim.en?'diseng':sim.nr?'release':'';
  if(gt){sim.act='S';return{d:'S',tl:0,tr:0,ic,f:'',ev:-1,ep,go:gon,gt};}
  if(dir==='S')sim.act='S';else if(now-sim.candT>=cfg.hold)sim.act=dir;
  const ev=pr?(cfg.spdMode==0?sim.tier:cfg.level):-1,b=spd(ev);let tl=0,tr=0;
  if(sim.act!=='S'){sim.lastMove=now;
    if(cfg.mode!=1)[tl,tr]=cmdT(sim.act,b);
    else{const th=py*b*(py<0?rev:1),tn=px*tp;let L=th+tn,R=th-tn;const m=Math.max(Math.abs(L),Math.abs(R));if(m>255){L=L*255/m;R=R*255/m;}tl=L;tr=R;}
  }
  if(cfg.engReq&&cfg.idleOff>0&&sim.en&&now-sim.lastMove>cfg.idleOff*1000&&!gon)simEngage(false,'no driving for '+cfg.idleOff+' s');
  return{d:sim.act,tl:clamp(tl),tr:clamp(tr),ic,f:'',ev,ep,go:gon,gt:''};
}
buildSettings();connect();
</script>
</body>
</html>
)rawliteral";
