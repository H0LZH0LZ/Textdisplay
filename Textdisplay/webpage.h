// Weboberflaeche (wird vom Controller ausgeliefert)
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Textdisplay</title>
<script>/* Hell/Dunkel: wie die Demo-/Projektseite, sonst nach Systemeinstellung */
function thm(t){var d=document.documentElement;t==="light"||t==="dark"?d.setAttribute("data-theme",t):d.removeAttribute("data-theme")}
try{thm(localStorage.getItem("textdisplay.theme"));if(localStorage.getItem("textdisplay.navoff")==="1")document.documentElement.classList.add("navoff")}catch(e){}</script>
<style>
@font-face{font-family:'Textdisplay Sans';src:url(font.woff2) format('woff2');font-weight:300 500;font-display:swap}
@font-face{font-family:'Textdisplay Sans';src:url(font-600.woff2) format('woff2');font-weight:600 900;font-display:swap}
/* Gestaltung wie Projektseite und Demo (Siemens-iX-Stil): Farben nur ueber Variablen, 4 px Radius, flache Karten */
:root{color-scheme:light dark;--rad:4px;--bg:#f2f2f5;--card:#fff;--card2:#f2f2f5;--fg:#000;--mute:#38383d;--line:#e3e3e8;--hov:#e9e9ee;--acc:#b23a26;--accfg:#fff;--ok:#1e7e34;--err:#c62828}
:root[data-theme=light]{color-scheme:light}
:root[data-theme=dark]{color-scheme:dark;--bg:#000;--card:#1c1c1e;--card2:#000;--fg:#fff;--mute:#d0d0d6;--line:#2c2c2e;--hov:#2c2c2e;--acc:#f0604a;--accfg:#0b0b0d;--ok:#30d158;--err:#ff6b6b}
@media(prefers-color-scheme:dark){:root:not([data-theme=light]){--bg:#000;--card:#1c1c1e;--card2:#000;--fg:#fff;--mute:#d0d0d6;--line:#2c2c2e;--hov:#2c2c2e;--acc:#f0604a;--accfg:#0b0b0d;--ok:#30d158;--err:#ff6b6b}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font:300 16px/1.45 'Textdisplay Sans',system-ui,sans-serif;letter-spacing:.01em;
 font-variant-numeric:lining-nums;-webkit-font-smoothing:antialiased;-webkit-text-size-adjust:100%;
 padding:env(safe-area-inset-top,0) env(safe-area-inset-right,0) env(safe-area-inset-bottom,0) env(safe-area-inset-left,0)}
input,button{font-family:inherit;letter-spacing:inherit;color:inherit}
b,strong{font-weight:600}
:focus-visible{outline:2px solid var(--acc);outline-offset:1px}
h1{position:sticky;top:0;z-index:40;display:flex;align-items:center;gap:12px;height:64px;margin:0;padding:0 16px 0 10px;
 background:var(--card);border-bottom:1px solid var(--line);font-size:17px;font-weight:600}
main{max-width:640px;margin:0 auto;padding:8px 16px 16px}
h2{font-size:18px;font-weight:700;margin:24px 0 8px;scroll-margin-top:calc(72px + var(--stick,0px))}
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--rad);padding:2px 16px 16px}
label{display:block;margin:14px 0 6px;font-size:14px;color:var(--mute)}
input[type=text],input[type=password]{width:100%;min-height:44px;padding:10px 12px;font-size:17px;font-weight:400;
 border:1px solid var(--line);border-bottom-color:var(--mute);border-radius:var(--rad);background:var(--card2)}
input[type=text]:focus,input[type=password]:focus{outline:2px solid var(--acc);outline-offset:-1px}
#text,#text2{text-transform:uppercase}
input[type=range]{width:100%;height:28px;margin:0;accent-color:var(--acc)}
input[type=checkbox]{accent-color:var(--acc);width:20px;height:20px;margin:0;flex:none}
input[type=color]{width:100%;height:44px;padding:4px;border:1px solid var(--line);border-radius:var(--rad);background:var(--card2)}
.row{display:flex;gap:12px;flex-wrap:wrap;align-items:flex-end}.row>div{flex:1;min-width:120px}
button{display:block;width:100%;min-height:44px;margin-top:16px;padding:10px 16px;font-size:16px;font-weight:600;
 border:1px solid transparent;border-radius:var(--rad);background:var(--acc);color:var(--accfg);cursor:pointer}
button:hover{filter:brightness(1.08)}
button.sec{background:var(--card2);color:var(--fg);border-color:var(--line)}button.sec:hover{background:var(--hov);filter:none}
.seg{display:flex;border:1px solid var(--line);border-radius:var(--rad);overflow:hidden;background:var(--card2)}
.seg input{position:absolute;opacity:0;pointer-events:none}
.seg label{flex:1;display:flex;align-items:center;justify-content:center;min-height:44px;margin:0;font-size:16px;color:var(--fg);cursor:pointer}
.seg label+input+label{border-left:1px solid var(--line)}.seg input:checked+label{background:var(--acc);color:var(--accfg);font-weight:600}
.seg input:focus-visible+label{outline:2px solid var(--acc);outline-offset:-2px}
.rl{display:flex;align-items:baseline;justify-content:space-between;gap:12px}
.val{flex:none;min-width:2.2em;text-align:right;color:var(--fg);font-weight:600;font-variant-numeric:tabular-nums}
.chk{display:flex;align-items:center;gap:10px;min-height:44px;margin-top:8px}.chk label{margin:0;font-size:16px;color:var(--fg)}
small{display:block;margin-top:8px;font-size:14px;line-height:1.4;color:var(--mute)}
#msg,#wmsg{margin-top:8px;min-height:1.4em;color:var(--ok);font-weight:400}#msg.err,#wmsg.err{color:var(--err)}
.tinfo{margin:12px 0 0}.tinfo b{font-variant-numeric:lining-nums tabular-nums}
.act{margin-top:8px}#info{margin-top:16px}
footer{text-align:center;font-size:12px;color:var(--mute);opacity:.7;padding:8px 16px 24px}
#prog{position:fixed;top:0;left:0;right:0;z-index:50;height:3px;background:var(--acc);transform:scaleX(0);transform-origin:left;pointer-events:none}
#menuBtn{width:44px;min-height:44px;height:44px;margin:0;padding:0;border:0;background:transparent;color:var(--fg);font-size:22px;font-weight:400;flex:none}
#menuBtn:hover{background:var(--hov);filter:none}#menuBtn .x{display:none}
#nav{position:fixed;top:0;bottom:0;left:0;z-index:34;width:min(78vw,280px);padding:76px 12px 24px;background:var(--card);
 border-right:1px solid var(--line);overflow-y:auto;overscroll-behavior:contain;transform:translateX(-105%);visibility:hidden;transition:transform .25s,visibility .25s}
html.navopen #nav{transform:none;visibility:visible}html.navopen #menuBtn .m{display:none}html.navopen #menuBtn .x{display:inline}
#shade{position:fixed;inset:0;z-index:33;background:rgba(0,0,0,.35);opacity:0;visibility:hidden;transition:opacity .25s,visibility .25s}
html.navopen #shade{opacity:1;visibility:visible}
#nav label{margin:0 0 12px;font-size:13px}
#nav select{display:block;width:100%;min-height:44px;margin-top:4px;padding:0 10px;font:inherit;font-size:16px;color:var(--fg);
 background:var(--card2);border:1px solid var(--line);border-radius:var(--rad)}
#nav h3{margin:18px 0 6px;padding-top:14px;border-top:1px solid var(--line);font-size:13px;font-weight:600;letter-spacing:.06em;text-transform:uppercase;color:var(--mute)}
#nav a{display:flex;align-items:center;min-height:44px;padding:6px 10px;border-radius:var(--rad);color:var(--fg);text-decoration:none}
#nav a:hover{background:var(--hov)}#nav a.cur{background:var(--hov);color:var(--acc);font-weight:600}
@media(min-width:1100px){#nav{top:64px;width:280px;padding-top:16px;z-index:20;transform:none;visibility:visible}
 .navoff #nav{transform:translateX(-105%);visibility:hidden}#shade{display:none}
 main{margin-left:calc(280px + max(0px,(100vw - 920px) / 2))}footer{margin-left:280px}main,footer{transition:margin-left .25s}
 .navoff main{margin-left:calc((100vw - 640px) / 2)}.navoff footer{margin-left:0}}
/* Abschnitte auf- und zuklappen */
h2.coll{display:flex;align-items:center;gap:10px;min-height:52px;margin:12px 0 4px;border-radius:var(--rad);cursor:pointer;-webkit-user-select:none;user-select:none}
h2.coll::after{content:'';flex:none;margin:0 6px 4px auto;width:9px;height:9px;border:solid var(--acc);border-width:0 2px 2px 0;transform:rotate(45deg);transition:transform .2s}
h2.coll[aria-expanded=false]::after{transform:rotate(-45deg);margin-bottom:0}
h2.coll[aria-expanded=false]+*{display:none}
#allBtn{display:flex;align-items:center;gap:6px;width:auto;min-height:34px;margin:12px 0 0 auto;padding:0 10px;font-size:13px;font-weight:400;
 border:1px solid var(--line);background:var(--card);color:var(--fg)}
#allBtn:hover{background:var(--hov);filter:none}
#allBtn svg{width:16px;height:16px;fill:none;stroke:var(--acc);stroke-width:1.6}
</style></head><body>
<div id="prog"></div>
<h1><button type="button" id="menuBtn" aria-controls="nav" aria-expanded="false" aria-label="Menü / Menu"><span class="m">☰</span><span class="x">✕</span></button><span>Textdisplay</span></h1>
<nav id="nav" aria-hidden="true" aria-label="Menü / Menu">
<label>Sprache / Language<select id="langSel"><option value="de">Deutsch</option><option value="en">English</option></select></label>
<label>Darstellung / Appearance<select id="themeSel"><option value="auto">Automatisch</option><option value="light">Hell</option><option value="dark">Dunkel</option></select></label>
<h3 data-i="secs">Abschnitte</h3>
<a href="#s_text" data-i="txt">Text</a><a href="#s_clock" data-i="clock">Uhrzeit</a><a href="#s_look" data-i="look">Aussehen</a><a href="#s_scroll" data-i="scroll">Lauftext</a><a href="#s_wifi" data-i="wifi">WLAN</a>
</nav>
<div id="shade"></div>
<main>
<button type="button" class="sec" id="allBtn"></button>
<form id="f">
<h2 id="s_text" data-i="txt">Text</h2>
<section class="card">
<label for="text" id="l_text">Angezeigter Text</label>
<input type="text" id="text" name="text" maxlength="200" placeholder="z. B. Hallo Welt" data-p="ex">
<div id="row2"><label for="text2" data-i="row2">Zeile 2</label>
<input type="text" id="text2" name="text2" maxlength="200"></div>
<small data-i="h_text">Zu lange Texte laufen automatisch als Lauftext durch, bei zwei Zeilen jede Zeile für sich.
Zwei Zeilen stellst du unten bei <b>Aussehen → Zeilen</b> ein.</small>
</section>

<h2 id="s_clock" data-i="clock">Uhrzeit</h2>
<section class="card">
<div class="chk"><input type="checkbox" id="clock" name="clock"><label for="clock" data-i="clockon">Uhrzeit statt Text anzeigen</label></div>
<p id="tinfo" class="tinfo"></p>
<button type="button" class="sec" id="tsync" data-i="tsync">Uhrzeit vom Handy übernehmen</button>
<small data-i="h_time">Mit eingetragenem Heimnetz (unten) holt sich das Display die Uhrzeit automatisch aus dem Internet.
Sonst wird sie beim Öffnen dieser Seite vom Handy übernommen und läuft danach selbst weiter.</small>
</section>

<h2 id="s_look" data-i="look">Aussehen</h2>
<section class="card">
<div class="row">
 <div><label data-i="on">Leuchtfarbe</label><input type="color" name="on" id="on"></div>
 <div><label data-i="bg">Hintergrund</label><input type="color" name="bg" id="bg"></div>
</div>
<label class="rl"><span data-i="ghost">Helligkeit unbeleuchteter Segmente (%, 0 = aus)</span> <span class="val" id="v_ghost"></span></label>
<input type="range" name="ghost" id="ghost" min="0" max="30">
<label data-i="rows">Zeilen (bei der Uhrzeit: darunter das Datum)</label>
<div class="seg"><input type="radio" name="rows" id="r1" value="1"><label for="r1" data-i="r1">1 Zeile</label><input type="radio" name="rows" id="r2" value="2"><label for="r2" data-i="r2">2 Zeilen</label></div>
<label data-i="chars">Zeichen je Zeile (Größe der Schrift)</label>
<div class="seg" id="charsSeg"><input type="radio" name="chars" id="c3" value="3"><label for="c3">3</label><input type="radio" name="chars" id="c4" value="4"><label for="c4">4</label><input type="radio" name="chars" id="c5" value="5"><label for="c5">5</label><input type="radio" name="chars" id="c6" value="6"><label for="c6">6</label><input type="radio" name="chars" id="c7" value="7"><label for="c7">7</label><input type="radio" name="chars" id="c8" value="8"><label for="c8">8</label></div>
<small id="chHint" style="display:none" data-i="h_chars">Bei der Uhrzeit: ab 6 Zeichen mit Sekunden und Jahr (TT.MM.JJ), bei 8 mit vierstelligem Jahr.</small>
<label class="rl"><span data-i="width">Zeichenbreite (% der Höhe)</span> <span class="val" id="v_width"></span></label>
<input type="range" name="width" id="width" min="30" max="90">
<label class="rl"><span data-i="thick">Strichstärke (% der Höhe)</span> <span class="val" id="v_thick"></span></label>
<input type="range" name="thick" id="thick" min="5" max="20">
<label class="rl"><span data-i="slant">Schrägstellung (%)</span> <span class="val" id="v_slant"></span></label>
<input type="range" name="slant" id="slant" min="0" max="30">
<label class="rl"><span data-i="bright">Helligkeit (%)</span> <span class="val" id="v_bright"></span></label>
<input type="range" name="bright" id="bright" min="5" max="100">
</section>

<h2 id="s_scroll" data-i="scroll">Lauftext</h2>
<section class="card">
<label class="rl"><span data-i="speed">Geschwindigkeit (Zeichen pro Sekunde)</span> <span class="val" id="v_speed"></span></label>
<input type="range" name="speed" id="speed" min="1" max="10">
<label class="rl"><span data-i="gap">Leerstellen bis zum Neustart</span> <span class="val" id="v_gap"></span></label>
<input type="range" name="gap" id="gap" min="0" max="10">
<label class="rl"><span data-i="fade">Überblendung je Schritt (ms, 0 = aus)</span> <span class="val" id="v_fade"></span></label>
<input type="range" name="fade" id="fade" min="0" max="500" step="10">
<div class="chk"><input type="checkbox" id="flip" name="flip"><label for="flip" data-i="flip">Anzeige um 180° drehen</label></div>
</section>
<div class="act">
<button type="submit" data-i="save">Speichern</button>
<div id="msg"></div>
<button type="button" class="sec" id="defaults" data-i="defaults">Standardeinstellungen wiederherstellen</button>
<small data-i="h_defaults">Setzt Farben, Schrift, Helligkeit, Lauftext und Drehung zurück. Text und WLAN bleiben erhalten.</small>
</div>
</form>

<h2 id="s_wifi" data-i="wifi">WLAN</h2>
<form id="w" class="card">
<small data-i="h_wifi">Optional: Heimnetz, mit dem sich das Display zusätzlich verbindet. Danach ist es unter <b>http://textdisplay.local</b> erreichbar.</small>
<label data-i="ssid">Heimnetz SSID</label><input type="text" name="ssid" id="ssid">
<label data-i="pass">Heimnetz Passwort</label><input type="password" name="pass" placeholder="(unverändert)" data-p="unch">
<label data-i="apssid">Eigener Hotspot: Name</label><input type="text" name="apssid" id="apssid">
<div class="chk"><input type="checkbox" id="apopen" name="apopen" value="1"><label for="apopen" data-i="apopen">Hotspot ohne Passwort (offen)</label></div>
<div id="appw"><label data-i="appass">Eigener Hotspot: Passwort (min. 8 Zeichen)</label><input type="password" name="appass" placeholder="(unverändert)" data-p="unch"></div>
<button type="submit" class="sec" data-i="wsave">WLAN speichern &amp; neu starten</button>
<div id="wmsg"></div>
</form>
<small id="info"></small>
</main>
<footer>© Christian Holz</footer>
<script>
// Sprache: Deutsch steht im HTML, Englisch kommt aus EN. Gewaehlte Sprache bleibt im Browser.
const EN={txt:'Text',secs:'Sections',ex:'e.g. Hello world',unch:'(unchanged)',row2:'Row 2',
h_text:'Texts that are too long scroll automatically, with two rows each row on its own. Two rows are set below under <b>Look → Rows</b>.',
clock:'Clock',clockon:'Show the time instead of text',tsync:'Take the time from your phone',
h_time:'With a home network entered (below) the display gets the time from the internet automatically. Otherwise it is taken from your phone when this page is opened and then keeps running on its own.',
look:'Look',on:'Segment color',bg:'Background',ghost:'Brightness of unlit segments (%, 0 = off)',
rows:'Rows (with the clock: the date below)',r1:'1 row',r2:'2 rows',chars:'Characters per row (font size)',
h_chars:'With the clock: from 6 characters with seconds and year (MM/DD/YY), at 8 with a four-digit year and AM/PM.',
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
const LK='textdisplay.lang',$=id=>document.getElementById(id),doc=document.documentElement;
const langSel=$('langSel'),themeSel=$('themeSel'),nav=$('nav'),menuBtn=$('menuBtn');
// Menue: schmal als Schublade, ab 1100 px fest links (einklappbar, gespeichert)
const wide=matchMedia('(min-width:1100px)'),isWide=()=>wide.matches;
function navState(){const o=isWide()?!doc.classList.contains('navoff'):doc.classList.contains('navopen');
 menuBtn.setAttribute('aria-expanded',o);nav.setAttribute('aria-hidden',!o)}
function closeNav(back){doc.classList.remove('navopen');navState();if(back)menuBtn.focus()}
menuBtn.addEventListener('click',()=>{if(isWide()){const off=doc.classList.toggle('navoff');try{localStorage.setItem('textdisplay.navoff',off?'1':'0')}catch(e){}navState()}
 else if(doc.classList.contains('navopen'))closeNav(false);else{doc.classList.add('navopen');navState();setTimeout(()=>langSel.focus(),50)}});
$('shade').addEventListener('click',()=>closeNav(true));
addEventListener('keydown',e=>{if(e.key==='Escape'&&doc.classList.contains('navopen'))closeNav(true)});
wide.addEventListener('change',()=>{doc.classList.remove('navopen');navState()});
// Abschnitte auf-/zuklappen (Klick, Enter, Leertaste) und alle auf einmal
const hs=[...document.querySelectorAll('main h2')],allBtn=$('allBtn');
function tog(h,o){h.setAttribute('aria-expanded',o===undefined?h.getAttribute('aria-expanded')!=='true':o);allLbl()}
function allLbl(){const any=hs.some(h=>h.getAttribute('aria-expanded')==='true');
 allBtn.innerHTML='<svg viewBox="0 0 16 16"><path d="'+(any?'M4 7l4-4 4 4M4 13l4-4 4 4':'M4 3l4 4 4-4M4 9l4 4 4-4')+'"/></svg>'+(any?T('Alle einklappen','Collapse all'):T('Alle aufklappen','Expand all'))}
hs.forEach(h=>{h.classList.add('coll');h.tabIndex=0;h.setAttribute('role','button');h.setAttribute('aria-expanded','true');
 h.addEventListener('click',()=>tog(h));h.addEventListener('keydown',e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();tog(h)}})});
allBtn.addEventListener('click',()=>{const any=hs.some(h=>h.getAttribute('aria-expanded')==='true');hs.forEach(h=>tog(h,!any))});
if(location.hash){const h=document.getElementById(location.hash.slice(1));if(h&&hs.includes(h))tog(h,true)}
// Abschnitt anspringen (klappt ihn auf)
let hold=null;
nav.addEventListener('click',e=>{const a=e.target.closest('a[href^="#"]');if(!a)return;e.preventDefault();
 const t=$(a.getAttribute('href').slice(1));
 tog(t,true);
 t.scrollIntoView({behavior:'smooth',block:'start'});
 if(!isWide())closeNav(false);hold=a;mark(a);setTimeout(()=>{hold=null;spy()},800)});
function mark(a){nav.querySelectorAll('a[href^="#"]').forEach(x=>x.classList.toggle('cur',x===a))}
// Fortschrittsbalken und Menue-Markierung beim Scrollen
function spy(){let line=164,end;
 const se=document.scrollingElement,m=se.scrollHeight-se.clientHeight;end=se.scrollTop>=m-2;
 line+=parseFloat(getComputedStyle(doc).getPropertyValue('--stick'))||0;
 $('prog').style.transform='scaleX('+(m>0?Math.min(1,se.scrollTop/m):0)+')';
 if(hold)return;const as=[...nav.querySelectorAll('a[href^="#"]')];let cur=as[0];
 as.forEach(a=>{if($(a.getAttribute('href').slice(1)).getBoundingClientRect().top<=line)cur=a});
 if(end)cur=as[as.length-1];mark(cur)}
addEventListener('scroll',spy,{capture:true,passive:true});addEventListener('resize',spy);
addEventListener('click',()=>setTimeout(spy,350));
navState();
function msgCls(id,ok){$(id).classList.toggle('err',!ok)}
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
 langSel.value=lang;const o=themeSel.options;o[0].text=T('Automatisch','Automatic');o[1].text=T('Hell','Light');o[2].text=T('Dunkel','Dark');
 allLbl();if(typeof f!=='undefined'){rowsVis();tshow();info();}}
langSel.addEventListener('change',()=>{chosen=true;setLang(langSel.value);devLang()});
// Darstellung: Automatisch / Hell / Dunkel (gleicher Speicher wie Demo und Projektseite)
function thmSel(){let t='auto';try{t=localStorage.getItem('textdisplay.theme')||'auto'}catch(e){}themeSel.value=t==='light'||t==='dark'?t:'auto'}
themeSel.addEventListener('change',()=>{thm(themeSel.value);try{localStorage.setItem('textdisplay.theme',themeSel.value)}catch(e){}});
thmSel();
// andere Fenster derselben Seite (z. B. die Demo) wechseln mit
addEventListener('storage',e=>{if(e.key===LK&&e.newValue&&e.newValue!==lang){chosen=true;setLang(e.newValue,true);devLang()}
 if(e.key==='textdisplay.theme'){thm(e.newValue);thmSel()}});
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
 if(!live)msgCls('msg',r.ok),document.getElementById('msg').textContent=r.ok?T('Gespeichert ✓','Saved ✓'):T('Fehler beim Speichern','Error while saving');
}
f.addEventListener('input',()=>{upd();rowsVis();clearTimeout(timer);timer=setTimeout(()=>send(true),250)});
f.addEventListener('submit',e=>{e.preventDefault();send(false)});
w.addEventListener('submit',async e=>{e.preventDefault();
 const r=await fetch('/api/wifi',{method:'POST',body:new URLSearchParams(new FormData(w))});
 msgCls('wmsg',r.ok);document.getElementById('wmsg').textContent=r.ok?T('Gespeichert – Display startet neu …','Saved – the display restarts …'):T('Fehler: ','Error: ')+errText(await r.text());});
function errText(c){const m=ERR[c.trim()];return m?T(m[0],m[1]):c}
document.getElementById('defaults').addEventListener('click',async()=>{
 if(!confirm(T('Alle Darstellungs-Einstellungen auf Standard zurücksetzen?','Reset all display settings to defaults?')))return;
 const r=await fetch('/api/defaults',{method:'POST'});
 msgCls('msg',r.ok);document.getElementById('msg').textContent=r.ok?T('Standardeinstellungen wiederhergestellt ✓','Default settings restored ✓'):T('Fehler beim Zurücksetzen','Error while resetting');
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
load();spy();
</script></body></html>)HTML";
