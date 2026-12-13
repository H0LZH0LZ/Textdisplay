// Weboberflaeche (wird vom Controller ausgeliefert)
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Textdisplay</title>
<style>
@font-face{font-family:'Textdisplay Sans';src:url(font.woff2) format('woff2');font-weight:300 500;font-display:swap}
@font-face{font-family:'Textdisplay Sans';src:url(font-600.woff2) format('woff2');font-weight:600 900;font-display:swap}
body{font-family:'Textdisplay Sans',system-ui,sans-serif;font-weight:300;letter-spacing:.01em;font-variant-numeric:lining-nums;background:#f5f6f8;color:#1a1a1a;margin:0;padding:16px}
input,button{font-family:inherit;letter-spacing:inherit}
h1,h2,b,strong,button{font-weight:600}
main{max-width:520px;margin:auto}
h1{font-size:1.4em;margin:.2em 0 .8em;padding-bottom:.4em;border-bottom:2px solid #b23a26}
h2{font-size:1.05em;margin:1.6em 0 .6em;color:#b23a26}
label{display:block;margin:.7em 0 .25em;font-size:.92em;color:#555}
input[type=text],input[type=password]{width:100%;box-sizing:border-box;padding:10px;font-size:1.1em;
 border-radius:8px;border:1px solid #c9ccd1;background:#fff;color:#1a1a1a}
input[type=text]:focus,input[type=password]:focus{outline:2px solid #b23a26;outline-offset:-1px}
#text,#text2{text-transform:uppercase}
input[type=range]{width:100%;accent-color:#b23a26}
input[type=checkbox]{accent-color:#b23a26;width:18px;height:18px}
.row{display:flex;gap:12px;flex-wrap:wrap;align-items:flex-end}.row>div{flex:1;min-width:120px}
input[type=color]{width:100%;height:40px;border:1px solid #c9ccd1;border-radius:8px;background:#fff;padding:3px}
button{margin-top:16px;width:100%;padding:12px;font-size:1.1em;border:0;border-radius:8px;
 background:#b23a26;color:#fff;cursor:pointer}
button.sec{background:#e3e5e9;color:#1a1a1a}
.seg{display:flex;border:1px solid #c9ccd1;border-radius:8px;overflow:hidden;background:#fff}
.seg input{display:none}.seg label{flex:1;margin:0;padding:10px 0;text-align:center;font-size:1.05em;color:#1a1a1a;cursor:pointer}
.seg label+input+label{border-left:1px solid #c9ccd1}.seg input:checked+label{background:#b23a26;color:#fff}
.val{float:right;color:#1a1a1a;font-weight:600}
.chk{display:flex;align-items:center;gap:8px;margin-top:.8em}
#msg,#wmsg{margin-top:10px;min-height:1.2em;color:#2a7a2a}
small{color:#666}
.tinfo{margin:.6em 0 0;font-size:1.05em}.tinfo b{font-variant-numeric:lining-nums tabular-nums}
</style></head><body><main>
<h1>Textdisplay</h1>
<form id="f">
<label for="text" id="l_text">Angezeigter Text</label>
<input type="text" id="text" name="text" maxlength="200" placeholder="z. B. Hallo Welt">
<div id="row2"><label for="text2">Zeile 2</label>
<input type="text" id="text2" name="text2" maxlength="200"></div>
<small>Zu lange Texte laufen automatisch als Lauftext durch, bei zwei Zeilen jede Zeile für sich.
Zwei Zeilen stellst du unten bei <b>Aussehen → Zeilen</b> ein.</small>

<h2>Uhrzeit</h2>
<div class="chk"><input type="checkbox" id="clock" name="clock"><label for="clock" style="margin:0">Uhrzeit statt Text anzeigen</label></div>
<p id="tinfo" class="tinfo"></p>
<button type="button" class="sec" id="tsync">Uhrzeit vom Handy übernehmen</button>
<small>Mit eingetragenem Heimnetz (unten) holt sich das Display die Uhrzeit automatisch aus dem Internet.
Sonst wird sie beim Öffnen dieser Seite vom Handy übernommen und läuft danach selbst weiter.</small>

<h2>Aussehen</h2>
<div class="row">
 <div><label>Leuchtfarbe</label><input type="color" name="on" id="on"></div>
 <div><label>Hintergrund</label><input type="color" name="bg" id="bg"></div>
</div>
<label>Helligkeit unbeleuchteter Segmente (%, 0 = aus) <span class="val" id="v_ghost"></span></label>
<input type="range" name="ghost" id="ghost" min="0" max="30">
<label>Zeilen (bei der Uhrzeit: darunter das Datum)</label>
<div class="seg"><input type="radio" name="rows" id="r1" value="1"><label for="r1">1 Zeile</label><input type="radio" name="rows" id="r2" value="2"><label for="r2">2 Zeilen</label></div>
<label>Zeichen je Zeile (Größe der Schrift)</label>
<div class="seg" id="charsSeg"><input type="radio" name="chars" id="c3" value="3"><label for="c3">3</label><input type="radio" name="chars" id="c4" value="4"><label for="c4">4</label><input type="radio" name="chars" id="c5" value="5"><label for="c5">5</label><input type="radio" name="chars" id="c6" value="6"><label for="c6">6</label><input type="radio" name="chars" id="c7" value="7"><label for="c7">7</label><input type="radio" name="chars" id="c8" value="8"><label for="c8">8</label></div>
<small id="chHint" style="display:none">Bei der Uhrzeit: ab 6 Zeichen mit Sekunden und Jahr (TT.MM.JJ), bei 8 mit vierstelligem Jahr.</small>
<label>Zeichenbreite (% der Höhe) <span class="val" id="v_width"></span></label>
<input type="range" name="width" id="width" min="30" max="90">
<label>Strichstärke (% der Höhe) <span class="val" id="v_thick"></span></label>
<input type="range" name="thick" id="thick" min="5" max="20">
<label>Schrägstellung (%) <span class="val" id="v_slant"></span></label>
<input type="range" name="slant" id="slant" min="0" max="30">
<label>Helligkeit (%) <span class="val" id="v_bright"></span></label>
<input type="range" name="bright" id="bright" min="5" max="100">

<h2>Lauftext</h2>
<label>Geschwindigkeit (Zeichen pro Sekunde) <span class="val" id="v_speed"></span></label>
<input type="range" name="speed" id="speed" min="1" max="10">
<label>Leerstellen bis zum Neustart <span class="val" id="v_gap"></span></label>
<input type="range" name="gap" id="gap" min="0" max="10">
<label>Überblendung je Schritt (ms, 0 = aus) <span class="val" id="v_fade"></span></label>
<input type="range" name="fade" id="fade" min="0" max="500" step="10">
<div class="chk"><input type="checkbox" id="flip" name="flip"><label for="flip" style="margin:0">Anzeige um 180° drehen</label></div>
<button type="submit">Speichern</button>
<div id="msg"></div>
<button type="button" class="sec" id="defaults">Standardeinstellungen wiederherstellen</button>
<small>Setzt Farben, Schrift, Helligkeit, Lauftext und Drehung zurück. Text und WLAN bleiben erhalten.</small>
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
const ranges=['ghost','width','thick','slant','bright','speed','gap','fade'];
function hex(n){return '#'+n.toString(16).padStart(6,'0')}
function upd(){ranges.forEach(k=>document.getElementById('v_'+k).textContent=f[k].value)}
// zweite Textzeile nur bei zweizeiliger Anzeige zeigen
function rowsVis(){const two=f.rows.value==='2';document.getElementById('row2').style.display=two?'':'none';
 document.getElementById('l_text').textContent=two?'Zeile 1':'Angezeigter Text';}
let timer=null;
function pwVis(){document.getElementById('appw').style.display=w.apopen.checked?'none':''}
w.apopen.addEventListener('change',pwVis);
async function send(live){
 const d=new URLSearchParams(new FormData(f));
 d.set('flip',f.flip.checked?1:0);d.set('clock',f.clock.checked?1:0);
 if(live)d.set('live',1);
 const r=await fetch('/api/config',{method:'POST',body:d});
 if(!live)document.getElementById('msg').textContent=r.ok?'Gespeichert ✓':'Fehler beim Speichern';
}
f.addEventListener('input',()=>{upd();rowsVis();clearTimeout(timer);timer=setTimeout(()=>send(true),250)});
f.addEventListener('submit',e=>{e.preventDefault();send(false)});
w.addEventListener('submit',async e=>{e.preventDefault();
 const r=await fetch('/api/wifi',{method:'POST',body:new URLSearchParams(new FormData(w))});
 document.getElementById('wmsg').textContent=r.ok?'Gespeichert – Display startet neu …':'Fehler: '+await r.text();});
document.getElementById('defaults').addEventListener('click',async()=>{
 if(!confirm('Alle Darstellungs-Einstellungen auf Standard zurücksetzen?'))return;
 const r=await fetch('/api/defaults',{method:'POST'});
 document.getElementById('msg').textContent=r.ok?'Standardeinstellungen wiederhergestellt ✓':'Fehler beim Zurücksetzen';
 load();});
// Uhrzeit: Anzeige der Display-Zeit und Uebernahme vom Handy
let dev=null,devAt=0,src='none',synced=false;
const SRC={ntp:'automatisch aus dem Internet',manual:'vom Handy übernommen',none:'noch nicht gestellt'};
function tshow(){const el=document.getElementById('tinfo');
 if(!dev){el.textContent='Uhrzeit auf dem Display: '+SRC.none;return;}
 const t=new Date((dev+(Date.now()-devAt)/1000)*1000);
 el.innerHTML='Uhrzeit auf dem Display: <b>'+t.toLocaleTimeString('de-DE',{timeZone:'Europe/Berlin'})+'</b> ('+SRC[src]+')';}
async function tsync(){const r=await fetch('/api/time',{method:'POST',body:new URLSearchParams({t:Date.now()})});
 if(r.ok){dev=Date.now()/1000;devAt=Date.now();src='manual';tshow();}}
document.getElementById('tsync').addEventListener('click',tsync);
setInterval(tshow,1000);
function load(){fetch('/api/config').then(r=>r.json()).then(c=>{
 f.text.value=c.text;f.text2.value=c.text2||'';f.rows.value=c.rows;rowsVis();
 // nur so viele Zeichen anbieten, wie das Board kann (kleines Display: 5, T-Display-S3: 8)
 for(let n=3;n<=8;n++){const on=n<=(c.charsmax||5);document.getElementById('c'+n).disabled=!on;
  document.querySelector('label[for=c'+n+']').style.display=on?'':'none';}
 document.getElementById('chHint').style.display=(c.charsmax||5)>=6?'':'none';
 f.chars.value=c.chars;ranges.forEach(k=>f[k].value=c[k]);
 f.on.value=hex(c.on);f.bg.value=hex(c.bg);
 f.flip.checked=c.flip;f.clock.checked=c.clock;
 dev=c.tsrc==='none'?null:c.now;devAt=Date.now();src=c.tsrc;tshow();
 if(c.tsrc!=='ntp'&&!synced){synced=true;tsync();}
 w.ssid.value=c.ssid;w.apssid.value=c.apssid;w.apopen.checked=c.apopen;pwVis();
 document.getElementById('info').textContent=c.board+' · Hotspot: '+c.apssid+' ('+c.apip+')'+(c.staip?' · Heimnetz-IP: '+c.staip:'');
 upd();});}
load();
</script></body></html>)HTML";
