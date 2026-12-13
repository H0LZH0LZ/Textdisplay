// Weboberflaeche (wird vom Controller ausgeliefert)
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Textdisplay</title>
<script>/* Hell/Dunkel: wie die Demo-/Projektseite, sonst nach Systemeinstellung */
function thm(t){var d=document.documentElement;t==="light"||t==="dark"?d.setAttribute("data-theme",t):d.removeAttribute("data-theme")}
try{thm(localStorage.getItem("textdisplay.theme"));addEventListener("storage",function(e){if(e.key==="textdisplay.theme")thm(e.newValue)})}catch(e){}</script>
<style>
@font-face{font-family:'Textdisplay Sans';src:url(font.woff2) format('woff2');font-weight:300 500;font-display:swap}
@font-face{font-family:'Textdisplay Sans';src:url(font-600.woff2) format('woff2');font-weight:600 900;font-display:swap}
:root{color-scheme:light dark;--bg:#f5f6f8;--card:#fff;--fg:#1a1a1a;--ac:#b23a26;--acfg:#fff;--mu:#555;--mu2:#666;--bd:#c9ccd1;--sec:#e3e5e9;--ok:#2a7a2a}
:root[data-theme=light]{color-scheme:light}
:root[data-theme=dark]{color-scheme:dark;--bg:#000;--card:#1c1c1e;--fg:#f2f2f4;--ac:#f0604a;--acfg:#0b0b0d;--mu:#b8b8be;--mu2:#a0a0a6;--bd:#3a3a3c;--sec:#2c2c2e;--ok:#5ccf6e}
@media(prefers-color-scheme:dark){:root:not([data-theme=light]){--bg:#000;--card:#1c1c1e;--fg:#f2f2f4;--ac:#f0604a;--acfg:#0b0b0d;--mu:#b8b8be;--mu2:#a0a0a6;--bd:#3a3a3c;--sec:#2c2c2e;--ok:#5ccf6e}}
body{font-family:'Textdisplay Sans',system-ui,sans-serif;font-weight:300;letter-spacing:.01em;font-variant-numeric:lining-nums;background:var(--bg);color:var(--fg);margin:0;padding:16px}
input,button{font-family:inherit;letter-spacing:inherit}
h1,h2,b,strong,button{font-weight:600}
main{max-width:520px;margin:auto}
h1{font-size:1.4em;margin:.2em 0 .8em;padding-bottom:.4em;border-bottom:2px solid var(--ac)}
h2{font-size:1.05em;margin:1.6em 0 .6em;color:var(--ac)}
label{display:block;margin:.7em 0 .25em;font-size:.92em;color:var(--mu)}
input[type=text],input[type=password]{width:100%;box-sizing:border-box;padding:10px;font-size:1.1em;
 border-radius:8px;border:1px solid var(--bd);background:var(--card);color:var(--fg)}
input[type=text]:focus,input[type=password]:focus{outline:2px solid var(--ac);outline-offset:-1px}
#text,#text2{text-transform:uppercase}
input[type=range]{width:100%;accent-color:var(--ac)}
input[type=checkbox]{accent-color:var(--ac);width:18px;height:18px}
.row{display:flex;gap:12px;flex-wrap:wrap;align-items:flex-end}.row>div{flex:1;min-width:120px}
input[type=color]{width:100%;height:40px;border:1px solid var(--bd);border-radius:8px;background:var(--card);padding:3px}
button{margin-top:16px;width:100%;padding:12px;font-size:1.1em;border:0;border-radius:8px;
 background:var(--ac);color:var(--acfg);cursor:pointer}
button.sec{background:var(--sec);color:var(--fg)}
.seg{display:flex;border:1px solid var(--bd);border-radius:8px;overflow:hidden;background:var(--card)}
.seg input{display:none}.seg label{flex:1;margin:0;padding:10px 0;text-align:center;font-size:1.05em;color:var(--fg);cursor:pointer}
.seg label+input+label{border-left:1px solid var(--bd)}.seg input:checked+label{background:var(--ac);color:var(--acfg)}
.val{float:right;color:var(--fg);font-weight:600}
.chk{display:flex;align-items:center;gap:8px;margin-top:.8em}
#msg,#wmsg{margin-top:10px;min-height:1.2em;color:var(--ok)}
small{color:var(--mu2)}
h1{display:flex;align-items:center;gap:10px}
.lang{margin-left:auto;display:flex;border:1px solid var(--bd);border-radius:8px;overflow:hidden;background:var(--card);font-size:.55em}
.lang button{margin:0;width:auto;min-width:44px;min-height:36px;padding:0 10px;border-radius:0;background:transparent;color:var(--fg);font-weight:600}
.lang button+button{border-left:1px solid var(--bd)}.lang button[aria-pressed=true]{background:var(--ac);color:var(--acfg)}
.tinfo{margin:.6em 0 0;font-size:1.05em}.tinfo b{font-variant-numeric:lining-nums tabular-nums}
</style></head><body><main>
<h1>Textdisplay<span class="lang" role="group" aria-label="Sprache / Language"><button type="button" data-lang="de">DE</button><button type="button" data-lang="en">EN</button></span></h1>
<form id="f">
<label for="text" id="l_text">Angezeigter Text</label>
<input type="text" id="text" name="text" maxlength="200" placeholder="z. B. Hallo Welt" data-p="ex">
<div id="row2"><label for="text2" data-i="row2">Zeile 2</label>
<input type="text" id="text2" name="text2" maxlength="200"></div>
<small data-i="h_text">Zu lange Texte laufen automatisch als Lauftext durch, bei zwei Zeilen jede Zeile für sich.
Zwei Zeilen stellst du unten bei <b>Aussehen → Zeilen</b> ein.</small>

<h2 data-i="clock">Uhrzeit</h2>
<div class="chk"><input type="checkbox" id="clock" name="clock"><label for="clock" style="margin:0" data-i="clockon">Uhrzeit statt Text anzeigen</label></div>
<p id="tinfo" class="tinfo"></p>
<button type="button" class="sec" id="tsync" data-i="tsync">Uhrzeit vom Handy übernehmen</button>
<small data-i="h_time">Mit eingetragenem Heimnetz (unten) holt sich das Display die Uhrzeit automatisch aus dem Internet.
Sonst wird sie beim Öffnen dieser Seite vom Handy übernommen und läuft danach selbst weiter.</small>

<h2 data-i="look">Aussehen</h2>
<div class="row">
 <div><label data-i="on">Leuchtfarbe</label><input type="color" name="on" id="on"></div>
 <div><label data-i="bg">Hintergrund</label><input type="color" name="bg" id="bg"></div>
</div>
<label><span data-i="ghost">Helligkeit unbeleuchteter Segmente (%, 0 = aus)</span> <span class="val" id="v_ghost"></span></label>
<input type="range" name="ghost" id="ghost" min="0" max="30">
<label data-i="rows">Zeilen (bei der Uhrzeit: darunter das Datum)</label>
<div class="seg"><input type="radio" name="rows" id="r1" value="1"><label for="r1" data-i="r1">1 Zeile</label><input type="radio" name="rows" id="r2" value="2"><label for="r2" data-i="r2">2 Zeilen</label></div>
<label data-i="chars">Zeichen je Zeile (Größe der Schrift)</label>
<div class="seg" id="charsSeg"><input type="radio" name="chars" id="c3" value="3"><label for="c3">3</label><input type="radio" name="chars" id="c4" value="4"><label for="c4">4</label><input type="radio" name="chars" id="c5" value="5"><label for="c5">5</label><input type="radio" name="chars" id="c6" value="6"><label for="c6">6</label><input type="radio" name="chars" id="c7" value="7"><label for="c7">7</label><input type="radio" name="chars" id="c8" value="8"><label for="c8">8</label></div>
<small id="chHint" style="display:none" data-i="h_chars">Bei der Uhrzeit: ab 6 Zeichen mit Sekunden und Jahr (TT.MM.JJ), bei 8 mit vierstelligem Jahr.</small>
<label><span data-i="width">Zeichenbreite (% der Höhe)</span> <span class="val" id="v_width"></span></label>
<input type="range" name="width" id="width" min="30" max="90">
<label><span data-i="thick">Strichstärke (% der Höhe)</span> <span class="val" id="v_thick"></span></label>
<input type="range" name="thick" id="thick" min="5" max="20">
<label><span data-i="slant">Schrägstellung (%)</span> <span class="val" id="v_slant"></span></label>
<input type="range" name="slant" id="slant" min="0" max="30">
<label><span data-i="bright">Helligkeit (%)</span> <span class="val" id="v_bright"></span></label>
<input type="range" name="bright" id="bright" min="5" max="100">

<h2 data-i="scroll">Lauftext</h2>
<label><span data-i="speed">Geschwindigkeit (Zeichen pro Sekunde)</span> <span class="val" id="v_speed"></span></label>
<input type="range" name="speed" id="speed" min="1" max="10">
<label><span data-i="gap">Leerstellen bis zum Neustart</span> <span class="val" id="v_gap"></span></label>
<input type="range" name="gap" id="gap" min="0" max="10">
<label><span data-i="fade">Überblendung je Schritt (ms, 0 = aus)</span> <span class="val" id="v_fade"></span></label>
<input type="range" name="fade" id="fade" min="0" max="500" step="10">
<div class="chk"><input type="checkbox" id="flip" name="flip"><label for="flip" style="margin:0" data-i="flip">Anzeige um 180° drehen</label></div>
<button type="submit" data-i="save">Speichern</button>
<div id="msg"></div>
<button type="button" class="sec" id="defaults" data-i="defaults">Standardeinstellungen wiederherstellen</button>
<small data-i="h_defaults">Setzt Farben, Schrift, Helligkeit, Lauftext und Drehung zurück. Text und WLAN bleiben erhalten.</small>
</form>

<h2 data-i="wifi">WLAN</h2>
<form id="w">
<small data-i="h_wifi">Optional: Heimnetz, mit dem sich das Display zusätzlich verbindet. Danach ist es unter <b>http://textdisplay.local</b> erreichbar.</small>
<label data-i="ssid">Heimnetz SSID</label><input type="text" name="ssid" id="ssid">
<label data-i="pass">Heimnetz Passwort</label><input type="password" name="pass" placeholder="(unverändert)" data-p="unch">
<label data-i="apssid">Eigener Hotspot: Name</label><input type="text" name="apssid" id="apssid">
<div class="chk"><input type="checkbox" id="apopen" name="apopen" value="1"><label for="apopen" style="margin:0" data-i="apopen">Hotspot ohne Passwort (offen)</label></div>
<div id="appw"><label data-i="appass">Eigener Hotspot: Passwort (min. 8 Zeichen)</label><input type="password" name="appass" placeholder="(unverändert)" data-p="unch"></div>
<button type="submit" class="sec" data-i="wsave">WLAN speichern &amp; neu starten</button>
<div id="wmsg"></div>
</form>
<p><small id="info"></small></p>
</main>
<script>
// Sprache: Deutsch steht im HTML, Englisch kommt aus EN. Gewaehlte Sprache bleibt im Browser.
const EN={ex:'e.g. Hello world',unch:'(unchanged)',row2:'Row 2',
h_text:'Texts that are too long scroll automatically, with two rows each row on its own. Two rows are set below under <b>Look → Rows</b>.',
clock:'Clock',clockon:'Show the time instead of text',tsync:'Take the time from your phone',
h_time:'With a home network entered (below) the display gets the time from the internet automatically. Otherwise it is taken from your phone when this page is opened and then keeps running on its own.',
look:'Look',on:'Segment color',bg:'Background',ghost:'Brightness of unlit segments (%, 0 = off)',
rows:'Rows (with the clock: the date below)',r1:'1 row',r2:'2 rows',chars:'Characters per row (font size)',
h_chars:'With the clock: from 6 characters with seconds and year (DD.MM.YY), at 8 with a four-digit year.',
width:'Character width (% of height)',thick:'Stroke thickness (% of height)',slant:'Slant (%)',bright:'Brightness (%)',
scroll:'Scrolling text',speed:'Speed (characters per second)',gap:'Blanks before restarting',fade:'Cross-fade per step (ms, 0 = off)',
flip:'Rotate the display by 180°',save:'Save',defaults:'Restore default settings',
h_defaults:'Resets colors, font, brightness, scrolling and rotation. Text and Wi-Fi are kept.',
wifi:'Wi-Fi',h_wifi:'Optional: home network the display also connects to. It is then reachable at <b>http://textdisplay.local</b>.',
ssid:'Home network SSID',pass:'Home network password',apssid:'Own hotspot: name',apopen:'Hotspot without password (open)',
appass:'Own hotspot: password (min. 8 characters)',wsave:'Save Wi-Fi &amp; restart'};
const ERR={pw_short:['Hotspot-Passwort muss mindestens 8 Zeichen haben.','The hotspot password must have at least 8 characters.'],
pw_missing:['Bitte ein Hotspot-Passwort eingeben oder „ohne Passwort“ anhaken.','Please enter a hotspot password or tick “without password”.'],
time:['Ungültige Zeit','Invalid time']};
const LK='textdisplay.lang';
let lang='de';
try{lang=localStorage.getItem(LK)||''}catch(e){}
let chosen=lang==='de'||lang==='en';   // im Browser schon gewaehlt?
if(!chosen)lang=/^de/i.test(navigator.language||'')?'de':'en';
// Display-Meldungen und Konsole des Geraets in derselben Sprache
function devLang(){fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang})}).catch(()=>{})}
const T=(de,en)=>lang==='en'?en:de;
function setLang(l,keep){lang=l==='en'?'en':'de';document.documentElement.lang=lang;
 if(!keep)try{localStorage.setItem(LK,lang)}catch(e){}
 document.querySelectorAll('[data-i]').forEach(e=>{if(e._de===undefined)e._de=e.innerHTML;e.innerHTML=lang==='en'?EN[e.dataset.i]:e._de});
 document.querySelectorAll('[data-p]').forEach(e=>{if(e._de===undefined)e._de=e.placeholder;e.placeholder=lang==='en'?EN[e.dataset.p]:e._de});
 document.querySelectorAll('[data-lang]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.lang===lang));
 if(typeof f!=='undefined'){rowsVis();tshow();info();}}
document.querySelectorAll('[data-lang]').forEach(b=>b.addEventListener('click',()=>{chosen=true;setLang(b.dataset.lang);devLang()}));
// andere Fenster derselben Seite (z. B. die Demo) wechseln mit
addEventListener('storage',e=>{if(e.key===LK&&e.newValue&&e.newValue!==lang){chosen=true;setLang(e.newValue,true);devLang()}});
const f=document.getElementById('f'),w=document.getElementById('w');
const ranges=['ghost','width','thick','slant','bright','speed','gap','fade'];
function hex(n){return '#'+n.toString(16).padStart(6,'0')}
function upd(){ranges.forEach(k=>document.getElementById('v_'+k).textContent=f[k].value)}
// zweite Textzeile nur bei zweizeiliger Anzeige zeigen
function rowsVis(){const two=f.rows.value==='2';document.getElementById('row2').style.display=two?'':'none';
 document.getElementById('l_text').textContent=two?T('Zeile 1','Row 1'):T('Angezeigter Text','Displayed text');}
let timer=null;
function pwVis(){document.getElementById('appw').style.display=w.apopen.checked?'none':''}
w.apopen.addEventListener('change',pwVis);
async function send(live){
 const d=new URLSearchParams(new FormData(f));
 d.set('flip',f.flip.checked?1:0);d.set('clock',f.clock.checked?1:0);
 if(live)d.set('live',1);
 const r=await fetch('/api/config',{method:'POST',body:d});
 if(!live)document.getElementById('msg').textContent=r.ok?T('Gespeichert ✓','Saved ✓'):T('Fehler beim Speichern','Error while saving');
}
f.addEventListener('input',()=>{upd();rowsVis();clearTimeout(timer);timer=setTimeout(()=>send(true),250)});
f.addEventListener('submit',e=>{e.preventDefault();send(false)});
w.addEventListener('submit',async e=>{e.preventDefault();
 const r=await fetch('/api/wifi',{method:'POST',body:new URLSearchParams(new FormData(w))});
 document.getElementById('wmsg').textContent=r.ok?T('Gespeichert – Display startet neu …','Saved – the display restarts …'):T('Fehler: ','Error: ')+errText(await r.text());});
function errText(c){const m=ERR[c.trim()];return m?T(m[0],m[1]):c}
document.getElementById('defaults').addEventListener('click',async()=>{
 if(!confirm(T('Alle Darstellungs-Einstellungen auf Standard zurücksetzen?','Reset all display settings to defaults?')))return;
 const r=await fetch('/api/defaults',{method:'POST'});
 document.getElementById('msg').textContent=r.ok?T('Standardeinstellungen wiederhergestellt ✓','Default settings restored ✓'):T('Fehler beim Zurücksetzen','Error while resetting');
 load();});
// Uhrzeit: Anzeige der Display-Zeit und Uebernahme vom Handy
let dev=null,devAt=0,src='none',synced=false;
const SRC={ntp:['automatisch aus dem Internet','automatically from the internet'],manual:['vom Handy übernommen','taken from your phone'],none:['noch nicht gestellt','not set yet']};
const srcT=k=>T(SRC[k][0],SRC[k][1]);
function tshow(){const el=document.getElementById('tinfo');
 if(!dev){el.textContent=T('Uhrzeit auf dem Display: ','Time on the display: ')+srcT('none');return;}
 const t=new Date((dev+(Date.now()-devAt)/1000)*1000);
 el.innerHTML=T('Uhrzeit auf dem Display: ','Time on the display: ')+'<b>'+t.toLocaleTimeString(T('de-DE','en-GB'),{timeZone:'Europe/Berlin'})+'</b> ('+srcT(src)+')';}
async function tsync(){const r=await fetch('/api/time',{method:'POST',body:new URLSearchParams({t:Date.now()})});
 if(r.ok){dev=Date.now()/1000;devAt=Date.now();src='manual';tshow();}}
document.getElementById('tsync').addEventListener('click',tsync);
setInterval(tshow,1000);
function load(){fetch('/api/config').then(r=>r.json()).then(c=>{
 f.text.value=c.text;f.text2.value=c.text2||'';f.rows.value=c.rows;rowsVis();
 // nur so viele Zeichen anbieten, wie das Board kann (kleines Display: 6, T-Display-S3: 8)
 for(let n=3;n<=8;n++){const on=n<=(c.charsmax||6);document.getElementById('c'+n).disabled=!on;
  document.querySelector('label[for=c'+n+']').style.display=on?'':'none';}
 document.getElementById('chHint').style.display=(c.charsmax||6)>=6?'':'none';
 f.chars.value=c.chars;ranges.forEach(k=>f[k].value=c[k]);
 f.on.value=hex(c.on);f.bg.value=hex(c.bg);
 f.flip.checked=c.flip;f.clock.checked=c.clock;
 dev=c.tsrc==='none'?null:c.now;devAt=Date.now();src=c.tsrc;tshow();
 if(c.tsrc!=='ntp'&&!synced){synced=true;tsync();}
 w.ssid.value=c.ssid;w.apssid.value=c.apssid;w.apopen.checked=c.apopen;pwVis();
  cfgc=c;info();
 // Geraet ohne Sprache: Sprache dieser Seite uebernehmen; sonst ohne eigene Wahl die des Geraets zeigen
 if(!c.lang)devLang();else if(!chosen&&c.lang!==lang)setLang(c.lang,true);
 upd();});}
let cfgc=null;
function info(){const c=cfgc;if(!c)return;
 document.getElementById('info').textContent=c.board+' · Hotspot: '+c.apssid+' ('+c.apip+')'+(c.staip?T(' · Heimnetz-IP: ',' · Home network IP: ')+c.staip:'');}
setLang(lang,true);
load();
</script></body></html>)HTML";
