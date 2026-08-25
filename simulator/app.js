
const I={
 home:`<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M3 11.5 12 4l9 7.5"/><path d="M5.5 10v9h13v-9"/></svg>`,
 music:`<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M9 18V5l10-2v13"/><circle cx="6" cy="18" r="3"/><circle cx="16" cy="16" r="3"/></svg>`,
 mic:`<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><rect x="9" y="3" width="6" height="12" rx="3"/><path d="M5.5 11.5a6.5 6.5 0 0 0 13 0M12 18v3"/></svg>`,
 studio:`<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M4 19V8M9 19V4M14 19v-7M19 19V6"/><path d="M2 19h20"/></svg>`,
 play:`<svg viewBox="0 0 24 24" fill="currentColor"><path d="m8 5 11 7-11 7z"/></svg>`,
 pause:`<svg viewBox="0 0 24 24" fill="currentColor"><path d="M7 5h4v14H7zM13 5h4v14h-4z"/></svg>`,
 prev:`<svg viewBox="0 0 24 24" fill="currentColor"><path d="M6 5h2v14H6zM18 6v12L9 12z"/></svg>`,
 next:`<svg viewBox="0 0 24 24" fill="currentColor"><path d="M16 5h2v14h-2zM6 6v12l9-6z"/></svg>`,
 heart:`<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M20.8 4.6a5.4 5.4 0 0 0-7.6 0L12 5.8l-1.2-1.2a5.4 5.4 0 0 0-7.6 7.6L12 21l8.8-8.8a5.4 5.4 0 0 0 0-7.6z"/></svg>`,
}
let state={page:"home",playing:false,recording:false,seconds:0, timer:null};
const tracks=[
 ["Clair de lune","Claude Debussy"],["Gymnopédie No. 1","Erik Satie"],["Idea in E minor","Tus proyectos"],["Nocturne No. 2","Frédéric Chopin"]
];
function nav(){
 document.querySelector("#dock").innerHTML=[
 ["home","Inicio",I.home],["music","Música",I.music],["notes","Notas",I.mic],["studio","Studio",I.studio]
 ].map(x=>`<button class="navbtn ${state.page===x[0]?"active":""}" onclick="go('${x[0]}')">${x[2]}<span>${x[1]}</span></button>`).join("");
}
function head(title,sub="MusicOS"){
 return `<div class="page-head"><div><div class="eyebrow">${sub}</div><h2>${title}</h2></div><small>Beta 1.0</small></div>`
}
function home(){
 return head("Buenos días")+
 `<div class="hero"><div class="eyebrow">Idea rápida</div><h3>Que ninguna melodía se pierda.</h3><p>Graba una idea o conviértela después en un proyecto musical.</p><button class="primary" onclick="go('notes')">Capturar idea</button></div>
 <div class="grid">
 <button class="card" onclick="go('music')"><div class="ico">${I.music}</div><b>Escuchar</b><span>Biblioteca musical</span></button>
 <button class="card" onclick="go('notes')"><div class="ico">${I.mic}</div><b>Capturar</b><span>Notas de voz</span></button>
 <button class="card" onclick="go('studio')"><div class="ico">${I.studio}</div><b>Crear</b><span>Bocetos MIDI</span></button>
 <button class="card"><div class="ico">${I.heart}</div><b>Favoritos</b><span>Ideas y música</span></button></div>`;
}
function music(){
 return head("Música","Biblioteca")+`<div class="pillbar"><span class="pill">Canciones</span><span class="pill">Álbumes</span><span class="pill">Artistas</span><span class="pill">Playlists</span></div>
 <div class="list">${tracks.map((t,i)=>`<button class="row" onclick="openTrack(${i})"><span class="cover">${I.music}</span><span class="meta"><b>${t[0]}</b><span>${t[1]}</span></span><span style="color:#7c8799">›</span></button>`).join("")}</div>`;
}
function player(i=0){
 let t=tracks[i]; return `<div class="now"><div class="album-lg">${I.music}</div><h3>${t[0]}</h3><p>${t[1]}</p>
 <div class="progress"><i></i></div><div class="times"><span>1:24</span><span>3:58</span></div>
 <div class="controls"><button class="ctl">${I.prev}</button><button class="play" onclick="togglePlay()">${state.playing?I.pause:I.play}</button><button class="ctl">${I.next}</button></div></div>`;
}
function notes(){
 return head("Notas de voz","Capturar")+`<div class="recbox"><button id="rec" class="recbtn ${state.recording?'recording':''}" onclick="toggleRec()"></button></div>
 <div class="rec-time" id="recTime">${fmt(state.seconds)}</div><div class="center-note">${state.recording?"Grabando idea… toca para detener":"Toca para grabar una idea"}</div>
 <h3 class="section-title">Recientes</h3><div class="list"><div class="row"><span class="cover">${I.mic}</span><span class="meta"><b>Idea 003</b><span>00:18 · Hoy</span></span></div><div class="row"><span class="cover">${I.mic}</span><span class="meta"><b>Melodía puente</b><span>00:31 · Ayer</span></span></div></div>`;
}
function studio(){
 return head("Studio","Crear")+`<div class="studio-top"><span class="pill">♩ 120 BPM</span><span class="pill">4/4</span><span class="pill">C Mayor</span></div>
 <h3 class="section-title">Piano · Boceto 01</h3><p style="font-size:8px;color:#8e97aa">Toca notas para construir una idea. En hardware se guardarán como eventos MIDI.</p>
 <div class="keys">${["C","D","E","F","G","A","B"].map((n,i)=>`<button class="key" onpointerdown="keyOn(this,'${n}${i<3?4:5}')" onpointerup="this.classList.remove('on')" onpointerleave="this.classList.remove('on')">${n}</button>`).join("")}</div>
 <div id="sequence" style="font-size:8px;color:#8e97aa;margin-top:7px">Secuencia: —</div>`;
}
function render(){
 const a=document.querySelector("#app");
 if(state.page==="home")a.innerHTML=home();
 if(state.page==="music")a.innerHTML=music();
 if(state.page==="notes")a.innerHTML=notes();
 if(state.page==="studio")a.innerHTML=studio();
 if(state.page.startsWith("player"))a.innerHTML=player(Number(state.page.split(":")[1]||0));
 nav();
}
function go(p){state.page=p; render()}
function openTrack(i){state.page="player:"+i; render()}
function togglePlay(){state.playing=!state.playing;render()}
function fmt(s){return `${String(Math.floor(s/60)).padStart(2,"0")}:${String(s%60).padStart(2,"0")}`}
function toggleRec(){
 state.recording=!state.recording;
 if(state.recording){state.seconds=0; state.timer=setInterval(()=>{state.seconds++; let e=document.querySelector("#recTime"); if(e)e.textContent=fmt(state.seconds)},1000)}
 else {clearInterval(state.timer)}
 render()
}
let seq=[];
function keyOn(el,n){el.classList.add("on");seq.push(n);document.querySelector("#sequence").textContent="Secuencia: "+seq.join(" · ")}
document.querySelector("#resetBtn").onclick=()=>{clearInterval(state.timer);state={page:"home",playing:false,recording:false,seconds:0,timer:null};seq=[];render()}
render();
