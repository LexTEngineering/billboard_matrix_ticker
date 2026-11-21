#pragma once
#include <Arduino.h>

static const char WEB_CONFIG_PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Billboard Setup</title>
<style>
:root{color-scheme:dark;font-family:system-ui,sans-serif;background:#10151c;color:#eef3f8}
body{max-width:560px;margin:0 auto;padding:22px 16px 40px}
h1{font-size:1.55rem;margin-bottom:4px}.sub{color:#aab6c4;margin-top:0}
label{display:block;font-weight:600;margin:17px 0 6px}
input,select{box-sizing:border-box;width:100%;padding:12px;border:1px solid #465363;border-radius:9px;background:#1b2531;color:#fff;font:inherit}
input[type=range]{padding:0} .rangeRow{display:flex;align-items:center;gap:12px}.rangeRow input{flex:1}.rangeRow output{min-width:2em;text-align:right}
.colorControls{display:grid;grid-template-columns:64px minmax(0,1fr);gap:12px;align-items:center}
#customColor{width:64px;height:48px;padding:4px;cursor:pointer;touch-action:manipulation}
#customHex{min-width:0;font-family:ui-monospace,SFMono-Regular,Menlo,monospace;letter-spacing:.04em;text-transform:uppercase}
.colorHint{font-size:.8rem;color:#9eacba;margin:7px 0 0}
@media(max-width:360px){.colorControls{grid-template-columns:56px minmax(0,1fr);gap:9px}#customColor{width:56px}}
button{border:0;border-radius:10px;padding:13px 16px;font:inherit;font-weight:700;cursor:pointer}
.primary{width:100%;margin-top:22px;background:#36c879;color:#092315}.exit{width:100%;margin-top:12px;background:#354252;color:#fff}
#status{min-height:1.5em;margin:14px 0;color:#b7c6d5}.ok{color:#62e69b!important}.bad{color:#ff8989!important}
.note{font-size:.85rem;color:#9eacba;line-height:1.45;margin-top:20px}
</style></head><body>
<h1>Billboard Setup</h1><p class="sub">Connected to your billboard. Changes apply immediately.</p>
<form id="settings">
<label for="message">Message</label><input id="message" name="message" maxlength="512" required>
<label for="color">Color</label><select id="color" name="color"><option>RAINBOW</option><option>RANDOM</option><option>REDS</option><option>GREENS</option><option>BLUES</option><option value="CUSTOM">Custom color…</option></select>
<div id="customWrap" hidden>
<label for="customColor">Custom color</label>
<div class="colorControls">
<input id="customColor" type="color" value="#84ff84" aria-label="Open color picker">
<input id="customHex" type="text" value="#84FF84" maxlength="7" inputmode="text" autocapitalize="characters" spellcheck="false" autocomplete="off" aria-label="Hex color value" placeholder="#84FF84">
</div>
<p class="colorHint">Tap the swatch to choose a color, or enter a #RRGGBB value.</p>
</div>
<label for="speed">Scroll speed</label><div class="rangeRow"><input id="speed" name="speed" type="range" min="1" max="10"><output id="speedValue"></output></div>
<label for="brightness">Brightness</label><div class="rangeRow"><input id="brightness" name="brightness" type="range" min="0" max="100"><output id="brightnessValue"></output></div>
<label for="fontId">Font</label><select id="fontId" name="fontId"><option value="1">1 — Lex Digital</option><option value="2">2 — Org 01</option><option value="3">3 — Lex Digital (alternate)</option><option value="4">4 — Picopixel</option></select>
<button class="primary" type="submit">Apply changes</button>
</form>
<div id="status" role="status" aria-live="polite">Loading current settings…</div>
<button class="exit" id="exit">Exit configuration mode</button>
<p class="note">Applying saves your settings to the device. You can make several adjustments before exiting. The billboard keeps scrolling while you configure it.</p>
<script>
const $=id=>document.getElementById(id), form=$('settings'), status=$('status');
function message(text,kind=''){status.textContent=text;status.className=kind;}
const isHexColor=value=>/^#[0-9a-fA-F]{6}$/.test(value);
function setCustomColor(value){
  const normalized=value.toUpperCase();
  $('customHex').value=normalized;
  if(isHexColor(value))$('customColor').value=value;
}
function setColor(value){
  if(value.startsWith('#')){
    $('color').value='CUSTOM';
    $('customWrap').hidden=false;
    setCustomColor(value);
  }else{
    $('color').value=value;
    $('customWrap').hidden=true;
  }
}
$('color').addEventListener('change',()=>{
  $('customWrap').hidden=$('color').value!=='CUSTOM';
});
$('customColor').addEventListener('input',()=>{
  $('customHex').value=$('customColor').value.toUpperCase();
});
$('customHex').addEventListener('input',()=>{
  const value=$('customHex').value.trim();
  if(isHexColor(value))$('customColor').value=value;
});
['speed','brightness'].forEach(id=>$(id).addEventListener('input',()=>$(id+'Value').value=$(id).value));
async function loadSettings(){try{const r=await fetch('/api/settings',{cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);const s=await r.json();$('message').value=s.message;setColor(s.color);$('speed').value=s.speed;$('brightness').value=s.brightness;$('fontId').value=s.fontId;$('speedValue').value=s.speed;$('brightnessValue').value=s.brightness;message('Current settings loaded.','ok');}catch(e){message('Could not load settings: '+e.message,'bad');}}
form.addEventListener('submit',async e=>{
  e.preventDefault();
  let color=$('color').value;
  if(color==='CUSTOM'){
    color=$('customHex').value.trim();
    if(!isHexColor(color)){
      message('Enter a valid hex color in #RRGGBB format.','bad');
      $('customHex').focus();
      return;
    }
    color=color.toUpperCase();
  }
  const data=new URLSearchParams({message:$('message').value,color,speed:$('speed').value,brightness:$('brightness').value,fontId:$('fontId').value});
  message('Applying settings…');
  try{
    const r=await fetch('/api/apply',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:data});
    const j=await r.json();
    if(!r.ok)throw Error(j.message||('HTTP '+r.status));
    message('Applied and saved. Keep adjusting or exit when finished.','ok');
  }catch(err){message('Apply failed: '+err.message,'bad');}
});
$('exit').addEventListener('click',async()=>{if(!confirm('Disconnect from the billboard setup network?'))return;$('exit').disabled=true;message('Disconnecting…');try{const r=await fetch('/api/exit',{method:'POST'});if(!r.ok)throw Error('HTTP '+r.status);message('Exit accepted. You can close this page now.','ok');}catch(e){message('Could not request exit: '+e.message,'bad');$('exit').disabled=false;}});
const heartbeat=setInterval(async()=>{try{await fetch('/api/heartbeat',{cache:'no-store'});}catch(e){clearInterval(heartbeat);message('Connection lost. The billboard will leave setup mode automatically.','bad');}},10000);
loadSettings();
</script></body></html>
)HTML";
