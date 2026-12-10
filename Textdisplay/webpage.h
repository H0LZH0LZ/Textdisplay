// Weboberflaeche (wird vom Controller ausgeliefert)
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Textdisplay</title>
<style>
body{font-family:system-ui,sans-serif;background:#16181d;color:#e8e8e8;margin:0;padding:16px}
main{max-width:520px;margin:auto}
h1{font-size:1.4em;margin:.2em 0 .8em}
h2{font-size:1.05em;margin:1.4em 0 .6em;color:#ff7a5c}
label{display:block;margin:.7em 0 .25em;font-size:.92em;color:#bbb}
input[type=text],input[type=password]{width:100%;box-sizing:border-box;padding:10px;font-size:1.1em;
 border-radius:8px;border:1px solid #444;background:#0e0f12;color:#fff}
input[type=range]{width:100%}
.row{display:flex;gap:12px;flex-wrap:wrap}.row>div{flex:1;min-width:120px}
input[type=color]{width:100%;height:40px;border:none;background:none}
button{margin-top:16px;width:100%;padding:12px;font-size:1.1em;border:0;border-radius:8px;
 background:#ff5a36;color:#fff;cursor:pointer}
button.sec{background:#3a3f4b}
.val{float:right;color:#fff}
.chk{display:flex;align-items:center;gap:8px;margin-top:.8em}
#msg{margin-top:10px;min-height:1.2em;color:#8f8}
small{color:#888}
</style></head><body><main>
<h1>Textdisplay</h1>
<form id="f">
<label for="text">Angezeigter Text</label>
<input type="text" id="text" name="text" maxlength="200">
<small>Zu lange Texte laufen automatisch als Lauftext durch.</small>

<h2>Aussehen</h2>
<div class="row">
 <div><label>Leuchtfarbe</label><input type="color" name="on" id="on"></div>
 <div><label>Unbeleuchtete Segmente</label><input type="color" name="off" id="off"></div>
 <div><label>Hintergrund</label><input type="color" name="bg" id="bg"></div>
</div>
<div class="chk"><input type="checkbox" id="ghost" name="ghost"><label for="ghost" style="margin:0">Unbeleuchtete Segmente anzeigen</label></div>
<label>Zeichenhöhe <span class="val" id="v_height"></span></label>
<input type="range" name="height" id="height" min="20" max="80">
<label>Zeichenbreite (% der Höhe) <span class="val" id="v_width"></span></label>
<input type="range" name="width" id="width" min="30" max="90">
<label>Strichstärke (% der Höhe) <span class="val" id="v_thick"></span></label>
<input type="range" name="thick" id="thick" min="5" max="20">
<label>Schrägstellung (%) <span class="val" id="v_slant"></span></label>
<input type="range" name="slant" id="slant" min="0" max="30">
<label>Helligkeit (%) <span class="val" id="v_bright"></span></label>
<input type="range" name="bright" id="bright" min="5" max="100">

<h2>Lauftext</h2>
<label>Geschwindigkeit (Pixel/s) <span class="val" id="v_speed"></span></label>
<input type="range" name="speed" id="speed" min="5" max="200">
<label>Abstand bis zum Neustart (Pixel) <span class="val" id="v_gap"></span></label>
<input type="range" name="gap" id="gap" min="0" max="160">
<div class="chk"><input type="checkbox" id="flip" name="flip"><label for="flip" style="margin:0">Anzeige um 180° drehen</label></div>
<button type="submit">Speichern</button>
<div id="msg"></div>
</form>

<h2>WLAN</h2>
<form id="w">
<small>Optional: Heimnetz, mit dem sich das Display zusätzlich verbindet. Danach ist es unter <b>http://textdisplay.local</b> erreichbar.</small>
<label>Heimnetz SSID</label><input type="text" name="ssid" id="ssid">
<label>Heimnetz Passwort</label><input type="password" name="pass" placeholder="(unverändert)">
<label>Eigener Hotspot: Name</label><input type="text" name="apssid" id="apssid">
<div class="chk"><input type="checkbox" id="apopen" name="apopen" value="1"><label for="apopen" style="margin:0">Hotspot ohne Passwort (offen)</label></div>
<div id="appw"><label>Eigener Hotspot: Passwort (min. 8 Zeichen)</label><input type="password" name="appass" placeholder="(unverändert)"></div>
<button type="submit" class="sec">WLAN speichern &amp; neu starten</button>
<div id="wmsg"></div>
</form>
<p><small id="info"></small></p>
</main>
<script>
const f=document.getElementById('f'),w=document.getElementById('w');
const ranges=['height','width','thick','slant','bright','speed','gap'];
function hex(n){return '#'+n.toString(16).padStart(6,'0')}
function upd(){ranges.forEach(k=>document.getElementById('v_'+k).textContent=f[k].value)}
let timer=null;
function pwVis(){document.getElementById('appw').style.display=w.apopen.checked?'none':''}
w.apopen.addEventListener('change',pwVis);
async function send(live){
 const d=new URLSearchParams(new FormData(f));
 d.set('ghost',f.ghost.checked?1:0);d.set('flip',f.flip.checked?1:0);
 if(live)d.set('live',1);
 const r=await fetch('/api/config',{method:'POST',body:d});
 if(!live)document.getElementById('msg').textContent=r.ok?'Gespeichert ✓':'Fehler beim Speichern';
}
f.addEventListener('input',()=>{upd();clearTimeout(timer);timer=setTimeout(()=>send(true),250)});
f.addEventListener('submit',e=>{e.preventDefault();send(false)});
w.addEventListener('submit',async e=>{e.preventDefault();
 const r=await fetch('/api/wifi',{method:'POST',body:new URLSearchParams(new FormData(w))});
 document.getElementById('wmsg').textContent=r.ok?'Gespeichert – Display startet neu …':'Fehler: '+await r.text();});
fetch('/api/config').then(r=>r.json()).then(c=>{
 f.text.value=c.text;ranges.forEach(k=>f[k].value=c[k]);
 f.on.value=hex(c.on);f.off.value=hex(c.off);f.bg.value=hex(c.bg);
 f.ghost.checked=c.ghost;f.flip.checked=c.flip;
 w.ssid.value=c.ssid;w.apssid.value=c.apssid;w.apopen.checked=c.apopen;pwVis();
 document.getElementById('info').textContent='Hotspot: '+c.apssid+' ('+c.apip+')'+(c.staip?' · Heimnetz-IP: '+c.staip:'');
 upd();});
</script></body></html>)HTML";
