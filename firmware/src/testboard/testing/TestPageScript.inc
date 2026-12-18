// EnvNode: see repository LICENSE.
static const char TestPageScript[] PROGMEM = R"SCRIPT(
(()=>{'use strict';
const $=id=>document.getElementById(id), app=$('test-app'), de=app.dataset.language==='de';
const tr=(a,b)=>de?a:b, ns='http://www.w3.org/2000/svg';
let seenProfilesRevision=-1;
let board, state, catalog=[], busy=false, shown=-1, cells=[], socketLeds=[], contactLeds=[], portItems=[], activeMarker;
const colors=['#94a3b8','#5fbea6','#35dc73','#ff4747','#ff4747','#ff4747','#ffbf42','#35dc73','#5fbea6'];
const verdicts=[tr('ungeprüft','pending'),tr('bestanden','passed'),tr('Fehler','failed'),tr('unvollständig','incomplete')];
const verdictColors=['#94a3b8','#35dc73','#ff4747','#ffbf42'];
const kind={reset:'Reset / JST-PH',gpio:'GPIO / JST-PH',i2c:'I²C / JST-SH',module:tr('Modul / 2×7','Module / 2×7')};
const svg=(name,attrs,parent)=>{const el=document.createElementNS(ns,name);for(const[k,v]of Object.entries(attrs))el.setAttribute(k,v);parent.appendChild(el);return el;};
function contactLabel(connector, pin){
 if(connector.pigtail!=='module')return pin.net.replace(/^\/ADC\//i,'');
 const net=pin.net.replace(/^\/ESP32Core\//i,'');
 // On these Mini revisions, J2 pin 14 is the slot B chip select by board definition.
 const mini=['mini-0.8-pcb0.8.1','mini-0.9-pcb0.9.0','mini-0.10-pcb0.10.0','flex-duo-0.11-pcb0.11.0'].includes(board.id);
 return mini&&connector.id==='J2'&&pin.number===14&&net==='GPIO27'?'CS1 (GPIO27)':net;
}
function drawing(){
 shown=-1;cells=[];socketLeds=[];contactLeds=[];portItems=[];
 $('test-drawing').replaceChildren();$('test-connectors').replaceChildren();
 const root=svg('svg',{viewBox:board.bounds.join(' '),'aria-label':board.name},$('test-drawing'));
 const image=svg('image',{x:board.bounds[0],y:board.bounds[1],width:board.bounds[2],height:board.bounds[3],href:board.imageUrl||'/test/board.svg?board='+encodeURIComponent(board.id)},root);
 if(board.imageUrl)image.onerror=()=>{image.onerror=()=>{$('test-error').textContent=tr('Board-Bild nicht verfügbar.','Board image unavailable.');};image.setAttribute('href','/test/board.svg?board='+encodeURIComponent(board.id));};
 board.socket.forEach(p=>{const el=svg('circle',{cx:p.x,cy:p.y,r:1,fill:colors[0],stroke:'#fff','stroke-width':.25},root);svg('title',{},el).textContent=`${p.label||p.number}: ${p.net}`;socketLeds.push(el);});
 board.connectors.forEach((c,i)=>{contactLeds[i]=c.pins.map(p=>{const el=svg('rect',{x:p.x-.65,y:p.y-.65,width:1.3,height:1.3,fill:p.covered?colors[0]:'#ffbf42',stroke:'#fff','stroke-width':.2},root);svg('title',{},el).textContent=`${c.id} / ${p.number}: ${contactLabel(c,p)}`;return el;});const li=document.createElement('li'), button=document.createElement('button');button.type='button';button.onclick=()=>command('select',{connector:i});li.appendChild(button);$('test-connectors').appendChild(li);portItems.push(button);});
 activeMarker=svg('rect',{fill:'none',stroke:'#57baff','stroke-width':.7,'stroke-dasharray':'1 0.5',visibility:'hidden'},root);
}
function matrix(c){
 shown=state.step;cells=[];$('test-matrix').replaceChildren();if(!c)return;
 const head=document.createElement('tr'), label=document.createElement('th');label.textContent=tr('Kontakt / Netz','Contact / net');head.appendChild(label);
 for(let p=1;p<=board.socket.length;p++){const th=document.createElement('th');th.textContent=board.socket[p-1].label||p;head.appendChild(th);}$('test-matrix').appendChild(head);
 c.pins.forEach(p=>{const row=document.createElement('tr'),th=document.createElement('th');const name=contactLabel(c,p);th.textContent=`${p.number} · ${name}${p.covered?'':' ⚠'}`;if(name!==p.net)th.title=p.net;row.appendChild(th);for(let n=1;n<=board.socket.length;n++){const td=document.createElement('td');td.textContent='·';td.title=`${c.id}/${p.number} → ${n}: ${p.expected.includes(n)?tr('Durchgang erwartet','continuity expected'):tr('Trennung erwartet','isolation expected')}`;row.appendChild(td);cells.push(td);}$('test-matrix').appendChild(row);});
}
function paint(){
 const c=board.connectors[state.step], phase=state.phase, pendingBoard=$('test-board').value!==board.id;
 $('fixture-current').textContent=tr('Aktiv: ','Active: ')+state.fixture+tr(' · Hardwareauswahl wird gespeichert.',' · Hardware selection is saved.');
 for(const id of ['fixture-controller','fixture-adapter','fixture-confirm','fixture-apply'])$(id).disabled=busy||phase===2||!state.fixtureSelectable;
 if(!$('fixture-controller').dataset.edited){$('fixture-controller').value=state.controllerProfile;$('fixture-adapter').value=state.adapterProfile;}
 const s3Option=$('fixture-adapter').querySelector('option[value="esp32-s3-devkitc-0.1"]');
 const legacyController=$('fixture-controller').value==='controller-0.1';
 s3Option.disabled=legacyController;
 if(legacyController && s3Option.selected){
  $('fixture-apply').disabled=true;
  $('fixture-current').textContent+=tr(' Der S3-Adapter benötigt Controller 0.2.',' The S3 adapter requires controller 0.2.');
 }
 const pendingFixture=$('fixture-controller').value!==state.controllerProfile||$('fixture-adapter').value!==state.adapterProfile;
 $('test-mode').value=state.simulation?'simulation':'physical';$('test-mode').disabled=busy||phase===2||!state.physicalAvailable;
 $('test-mode-label').textContent=state.simulation?'SIMULATION':tr('REALE MESSUNG','PHYSICAL MEASUREMENT');
 $('test-mode-note').textContent=state.simulation?tr('Keine elektrische Messung; Ergebnisse werden simuliert.','No electrical measurement; results are simulated.'):tr('Hardware gemäß bestätigter Auswahl. Vorläufige ADC-Grenzen: LOW/Trennung ≤ 200, Durchgang 800–3800; Zwischenwerte oder instabiles Signal = Messfehler.','Hardware according to confirmed selection. Provisional ADC limits: LOW/isolation ≤ 200, continuity 800–3800; ambiguous/unstable readings = measurement error.');
 $('test-fault-wrap').hidden=!state.simulation;$('test-confirm-wrap').hidden=state.simulation||pendingFixture||!state.adapterCompatible;$('test-confirm').disabled=busy||phase===2;
 if(shown!==state.step)matrix(c);
 $('test-board').disabled=busy||phase===2;$('test-load').disabled=busy||phase===2;$('test-start').disabled=busy||pendingBoard||pendingFixture||!state.adapterCompatible||![1,3].includes(phase);$('test-start').textContent=phase===3?tr('Verbunden – erneut prüfen','Connected – test again'):tr('Verbunden – Prüfung starten','Connected – start test');$('test-next').disabled=busy||pendingBoard||phase!==3;$('test-abort').disabled=busy||![1,2,3].includes(phase);$('test-fault').disabled=busy||pendingBoard||![1,3].includes(phase);
 const active=state.adapterCompatible && !pendingFixture && [1,2,3].includes(phase)&&c;
 if(active){const xs=c.pins.map(p=>p.x),ys=c.pins.map(p=>p.y);for(const[k,v]of Object.entries({x:Math.min(...xs)-2,y:Math.min(...ys)-2,width:Math.max(...xs)-Math.min(...xs)+4,height:Math.max(...ys)-Math.min(...ys)+4,visibility:'visible'}))activeMarker.setAttribute(k,v);}else activeMarker.setAttribute('visibility','hidden');
 $('test-instruction').textContent=!state.adapterCompatible||pendingFixture?tr('Prüfling getrennt lassen.','Keep the target disconnected.'):phase===3&&c?c.id+tr(' – Prüfung abgeschlossen',' – test complete'):active?tr(`Verbinde den ${kind[c.pigtail]}-Pigtail mit ${c.label||c.id} von ${board.name}.`,`Connect the ${kind[c.pigtail]} pigtail to ${c.label||c.id} on ${board.name}.`):phase===4?tr('Testlauf abgeschlossen','Session complete'):phase===5?tr('Testlauf abgebrochen','Session aborted'):tr('Board laden, um zu beginnen','Load a board to begin');
 $('test-refresh').disabled=busy||phase===2;
 $('test-export').disabled=busy||phase===2||!state.runId;
 const uuid=state.boardIdentity?.uuid;
 const identity=$('test-identity'), identityWrap=$('test-identity-wrap');
 identityWrap.hidden=!state.runId;
 identityWrap.dataset.bound=String(!!uuid);
 const identityText=uuid
  ?tr('✓ Platine bestätigt · JSON-Export mit EEPROM-UUID','✓ Board confirmed · JSON export includes EEPROM UUID')
  :tr('○ Keine Platine zugeordnet · JSON-Export ohne EEPROM-UUID','○ No board linked · JSON export without EEPROM UUID');
 if(identity.textContent!==identityText)identity.textContent=identityText;
 $('test-run-id').textContent=tr('Prüflauf-ID: ','Run ID: ')+state.runId;
 $('test-board-uuid').hidden=!uuid;
 $('test-board-uuid').textContent=uuid?'EEPROM-UUID: '+uuid:'';
 $('test-bind').hidden=!state.adapterCompatible||pendingFixture||state.simulation||!!uuid;
 $('test-bind').disabled=busy||phase===2;
 const diodeFault=$('test-fault').querySelector('option[value="diode-short"]');
 diodeFault.disabled=!state.measurementPolicy;if(diodeFault.disabled&&$('test-fault').value==='diode-short')$('test-fault').value='none';
 $('test-directed').textContent=state.measurementPolicy?(tr('Gerichtete Board-Pfade: ','Directed board paths: ')+(state.directionChecks||[]).map(x=>x.from+' → '+(x.reverseSource||x.to)+': '+(x.reverse===1?tr('Sperrrichtung bestätigt','reverse blocking verified'):x.reverse===2?tr('FEHLER: Rückrichtung leitet','ERROR: reverse direction conducts'):tr('gültige Gegenprüfung fehlt','valid reverse check missing'))).join(' · ')):tr('Keine ergänzenden gerichteten Messregeln für dieses Profil.','No additional directed measurement rules for this profile.');
 const profileStatus={ready:tr('Remote-Katalog verfügbar.','Remote catalog available.'),waiting:tr('Eingebaute Profile; Remote-Abfrage wartet auf Netzwerk und Zeit.','Embedded profiles; remote lookup waits for network and time.'),unavailable:tr('Remote-Katalog nicht erreichbar oder ungültig; eingebaute Profile verfügbar.','Remote catalog unavailable or invalid; embedded profiles available.'),'profile-fallback':tr('Remote-Profil nicht verfügbar. Die bisherige Auswahl bleibt aktiv.','Remote profile unavailable. The current selection remains active.'),'revision-conflict':tr('Geändertes Profil mit gleicher Revisions-ID abgelehnt.','Changed profile with the same revision ID rejected.'),embedded:tr('Eingebaute Profile.','Embedded profiles.')};
 $('test-profile-status').textContent=profileStatus[state.profilesStatus]||state.profilesStatus||'';
 $('test-reference').textContent=state.adapterCompatible&&!pendingFixture&&board.socket.length===40?tr('Referenzkabel an TP1 anschließen: Pin 1 GND, Pin 2 3V3_SYS. Prüfling ohne ESP32 und ohne Versorgung prüfen. Diodenpfade werden in Vorwärtsrichtung geprüft; Grenzwerte am ersten Board validieren.','Connect reference cable to TP1: pin 1 GND, pin 2 3V3_SYS. Test unpowered target without its ESP32. Diode paths are measured forward; validate thresholds on the first board.'):'';
 $('test-summary').textContent=pendingFixture?tr('Bitte die geänderte Hardwareauswahl übernehmen oder zurückstellen.','Apply or revert the changed hardware selection.'):!state.adapterCompatible?tr('Adapter und Board passen nicht zusammen. Für den S3-Adapter ist der Hardware-Selbsttest verfügbar.','Adapter and board do not match. The S3 adapter supports the hardware self-test.'):pendingBoard?tr('Bitte das ausgewählte Board laden.','Load the selected board.'):phase===2?tr(`Prüfung läuft: ${state.completed} / ${c.pins.length*board.socket.length}`,`Test running: ${state.completed} / ${c.pins.length*board.socket.length}`):phase===3?tr(`Anschluss: ${verdicts[state.verdicts[state.step]]}. Für den nächsten Schritt den Pigtail umstecken.`,`Connector: ${verdicts[state.verdicts[state.step]]}. Move the pigtail for the next step.`):phase===4?tr(`Gesamtergebnis: ${verdicts[state.overall]} – ${state.simulation?'Simulation':'reale Messung'}.`,`Overall result: ${verdicts[state.overall]} – ${state.simulation?'simulation':'physical measurement'}.`):tr('Jeder Anschluss muss vor seinem Test ausdrücklich bestätigt werden.','Confirm the connection before each connector test.');
 $('test-progress').max=c?c.pins.length*board.socket.length:1;$('test-progress').value=phase===4?$('test-progress').max:state.completed;
 portItems.forEach((li,i)=>{li.textContent=`${board.connectors[i].label||board.connectors[i].id} · ${verdicts[state.verdicts[i]||0]}`;li.disabled=busy||pendingBoard||phase===0||phase===2;li.setAttribute('aria-pressed',String(!!active&&i===state.step));li.parentElement.classList.toggle('current',!!active&&i===state.step);});
 board.connectors.forEach((port,i)=>contactLeds[i].forEach((led,p)=>{let color=verdictColors[Number((state.contacts||'')[i*14+p])||0];if(!port.pins[p].covered&&color!==verdictColors[2])color='#ffbf42';led.setAttribute('fill',color);}));
 socketLeds.forEach(el=>el.setAttribute('fill',colors[0]));
 if(!c)return;
 const values=Array.from(state.results,Number), symbols=['·','○','●','!','×','E','D?','D','S'];
 values.forEach((v,i)=>{if(cells[i]){cells[i].textContent=symbols[v];cells[i].style.color=[3,4,5].includes(v)?'#a32828':v===6?'#9c7100':v?'#177245':'#777';cells[i].title=v<6?`${c.id}/${c.pins[Math.floor(i/board.socket.length)].number} → ${board.socket[i%board.socket.length].label||i%board.socket.length+1}: ${[tr('ungeprüft','pending'),tr('getrennt','isolated'),tr('Durchgang','continuity'),tr('unerwarteter Durchgang','unexpected continuity'),tr('Durchgang fehlt','missing continuity'),tr('Messfehler','measurement error')][v]}`:v===6?tr('Gerichteter Pfad beobachtet; positiver Anschlussnachweis oder gültige Sperr-Gegenprüfung fehlt noch.','Directed conduction observed; positive connection or valid reverse check still missing.'):v===7?tr('Vorwärts leitend, Gegenrichtung mit positivem Anschlussnachweis gesperrt.','Forward conduction; reverse blocking and positive connection verified.'):tr('Vorgeschriebene Sperrrichtung ist getrennt.','Required reverse direction is isolated.');}});
 c.pins.forEach((p,i)=>{const row=values.slice(i*board.socket.length,(i+1)*board.socket.length),done=row.every(v=>v>0),fail=row.some(v=>[3,4,5].includes(v)),waiting=row.some(v=>v===6);contactLeds[state.step][i].setAttribute('fill',fail?'#ff4747':!p.covered||waiting?'#ffbf42':done?'#35dc73':colors[0]);});
 const currentRow=Math.min(c.pins.length-1,Math.floor(Math.max(0,state.completed-(phase===2?0:1))/board.socket.length));
 for(let i=0;i<board.socket.length;i++)socketLeds[i].setAttribute('fill',colors[values[currentRow*board.socket.length+i]||0]);
 if(phase===2&&state.completed<c.pins.length*board.socket.length){socketLeds[state.completed%board.socket.length].setAttribute('fill','#57baff');contactLeds[state.step][Math.floor(state.completed/board.socket.length)].setAttribute('fill','#57baff');}
}
async function command(action, extra={}){
 if(busy||!state)return;if(action==='fixture'&&!$('fixture-confirm').checked){$('test-error').textContent=tr('Hardwareauswahl und getrennten Prüfling bestätigen.','Confirm hardware selection and disconnected target.');return;}if(action==='start'&&!state.simulation&&!$('test-confirm').checked){$('test-error').textContent=tr('Bitte den spannungslosen Aufbau und die Verbindung bestätigen.','Please confirm the unpowered target and connection.');return;}busy=true;paint();$('test-error').textContent='';
 try{const response=await fetch('/test/action',{method:'POST',body:new URLSearchParams({action,generation:state.generation,board:action==='load'?$('test-board').value:board.id,confirm:$('test-confirm').checked?'yes':'no',fault:$('test-fault').value,...extra})});const body=await response.json();if(!response.ok)throw Error(body.error||response.status);if(action==='fixture'){$('fixture-controller').dataset.edited='';$('fixture-confirm').checked=false;}$('fixture-confirm').checked=false;if(['load','select','next','mode','abort','fixture'].includes(action))$('test-confirm').checked=false;if(action==='load')displayBoard(await definition(body.board));await acceptState(body);shown=-1;paint();}catch(e){$('test-error').textContent=e.message;}finally{busy=false;paint();}
}
async function bindBoard(){
 if(busy||!state||!state.runId||state.simulation||state.phase===2||state.boardIdentity)return;
 if(!window.confirm(tr('Dieselbe physische Platine wie im Prüflauf anschließen. Pigtail und Referenzkabel trennen. EEPROM mit dem Provisioning-Kabel verbinden.','Connect the same physical board as in the test run. Disconnect the pigtail and reference cable. Connect the EEPROM with the provisioning cable.')))return;
 const {generation,runId}=state;
 busy=true;paint();$('test-error').textContent='';
 try{
  const request=async(action,uuid='')=>{
   const response=await fetch('/test/action',{method:'POST',body:new URLSearchParams({action,generation,runId,uuid,confirm:'yes'})});
   const body=await response.json();if(!response.ok)throw Error(body.error||response.status);return body;
  };
  const candidate=await request('read-identity');
  if(window.confirm([candidate.name,candidate.serial,candidate.uuid,tr('Diese physische Platine diesem Prüflauf zuordnen?','Link this physical board to this run?')].filter(Boolean).join('\n')))
   await acceptState(await request('confirm-identity',candidate.uuid));
 }catch(e){$('test-error').textContent=e.message;}finally{busy=false;paint();}
}
async function downloadReport(){
 if(busy||!state||!state.runId||state.phase===2)return;
 const snapshot=JSON.parse(JSON.stringify(state)),model=JSON.parse(JSON.stringify(board));
 const {runId,boardIdentity,...reportState}=snapshot;
 busy=true;paint();$('test-error').textContent='';
 try{
  const report={schema:1,kind:'envnode-board-test',capturedAtBrowser:new Date().toISOString(),
   runId,boardIdentity,board:model,state:reportState,resultCodes:['pending','isolated','connected','unexpected','open','measurement-error','directed-pending','directed-connected','directed-blocked'],
   reasonCodes:['none','unavailable','selection-failed','timeout','low-not-low','high-ambiguous'],
   verdictCodes:['untested','passed','failed','incomplete'],thresholds:{lowMaximum:200,connectedMinimum:800,highMaximum:3800,settleMs:100,samplesPerPhase:8,sampleIntervalMinimumMs:2},connectors:[]};
  for(let c=0;c<model.connectors.length;c++){
   const source=model.connectors[c];let row,offset=0,history=[];
   do{
    const response=await fetch('/test/report?'+new URLSearchParams({generation:snapshot.generation,runId:snapshot.runId,connector:c,offset}),{cache:'no-store'});
    const page=await response.json();if(!response.ok)throw Error(page.error||response.status);
    if(page.generation!==snapshot.generation||page.boardId!==model.id)throw Error('Session changed during export');
    if(!row)row=page;history.push(...page.diagnostics);offset=page.nextOffset;
   }while(offset!==null);
   report.firmware=row.firmware;report.gitCommit=row.gitCommit;report.buildNumber=row.buildNumber;
   report.diagnostics={capacity:row.diagnosticCapacity,dropped:row.diagnosticsDropped,scope:'latest 128 unexpected/open/error observations; includes previous attempts in this session'};
   const entry={id:source.id,pigtail:source.pigtail,verdict:row.verdict,completed:row.completed,contacts:[]};
   source.pins.forEach((pin,p)=>{const from=p*model.socket.length,to=from+model.socket.length;
    entry.contacts.push({contact:pin.number,verdict:Number(row.contactVerdicts[p]),completed:Math.max(0,Math.min(model.socket.length,row.completed-from)),results:row.results.slice(from,to),rawResults:row.rawResults.slice(from,to),diagnostics:history.filter(d=>d.contact===pin.number)});
   });
   report.connectors.push(entry);$('test-export').textContent=tr('Protokoll laden: ','Loading report: ')+(c+1)+'/'+model.connectors.length;
  }
  const last=await fetch('/test/state',{cache:'no-store'});if(!last.ok)throw Error(last.status);
  const finalState=await last.json();if(finalState.runId!==snapshot.runId||finalState.fixture!==snapshot.fixture||finalState.generation!==snapshot.generation||finalState.board!==model.id||finalState.simulation!==snapshot.simulation)throw Error('Session changed during export');
  const url=URL.createObjectURL(new Blob([JSON.stringify(report,null,2)],{type:'application/json'})),a=document.createElement('a');
  a.href=url;a.download='envnode-pruefergebnis-'+snapshot.runId+'.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
 }catch(e){$('test-error').textContent=e.message;}finally{busy=false;$('test-export').textContent=tr('Prüfprotokoll herunterladen (JSON)','Download test report (JSON)');paint();}
}
async function poll(){
 try{if(!busy){const response=await fetch('/test/state',{cache:'no-store'});if(!response.ok)throw Error(response.status);const next=await response.json();await acceptState(next);}}catch(e){$('test-error').textContent=tr('Statusverbindung unterbrochen: ','Status connection interrupted: ')+e.message;}finally{setTimeout(poll,180);}
}
async function definition(id){
 const response=await fetch('/test/definition?board='+encodeURIComponent(id),{cache:'no-store'});
 if(!response.ok)throw Error(response.status);return response.json();
}
function displayBoard(value){
 board=value;drawing();
 if(!Array.from($('test-board').options).some(o=>o.value===board.id)){const option=document.createElement('option');option.value=board.id;option.textContent=`${board.name} · ${board.identityRevision} · ${tr('aktive Sitzung','active session')}`;$('test-board').appendChild(option);}
 $('test-board').value=board.id;
 $('test-source').textContent=`${board.profileOrigin==='remote'?'Remote':tr('Eingebaut','Embedded')} · PCB ${board.pcbRevision} · SHA-256 ${board.sha256}`;
}
async function refreshCatalog(){
 const selected=$('test-board').value;
 const response=await fetch('/test/catalog',{cache:'no-store'});if(!response.ok)throw Error(response.status);
 catalog=await response.json();$('test-board').replaceChildren();
 for(const item of catalog){const option=document.createElement('option');option.value=item.id;option.textContent=`${item.name} · ${item.identityRevision} · PCB ${item.pcbRevision} · ${item.origin==='remote'?'Remote':tr('eingebaut','embedded')}`;$('test-board').appendChild(option);}
 if(catalog.some(b=>b.id===selected))$('test-board').value=selected;
 else if(board&&board.id===selected){const option=document.createElement('option');option.value=board.id;option.textContent=`${board.name} · ${board.identityRevision} · ${tr('aktive Sitzung','active session')}`;$('test-board').appendChild(option);$('test-board').value=selected;}
}
async function acceptState(next){
 if(next.profilesRevision!==seenProfilesRevision){await refreshCatalog();seenProfilesRevision=next.profilesRevision;}
 if(state&&next.runId===state.runId&&next.generation<state.generation)return;
 const wanted=next.board||board.id;
 const model=wanted===board.id?board:await definition(wanted);
 if(state&&next.runId===state.runId&&next.generation<state.generation)return;
 if(model.id!==board.id)displayBoard(model);
 if(state&&(next.step!==state.step||next.board!==state.board||next.simulation!==state.simulation))$('test-confirm').checked=false;
 state=next;paint();
}
(async()=>{try{
 await refreshCatalog();
 displayBoard(await definition(catalog[0].id));
 $('fixture-controller').onchange=$('fixture-adapter').onchange=()=>{$('fixture-controller').dataset.edited='yes';$('fixture-confirm').checked=false;paint();};
 $('fixture-apply').onclick=()=>command('fixture',{controller:$('fixture-controller').value,adapter:$('fixture-adapter').value,confirm:$('fixture-confirm').checked?'yes':'no'});
 $('test-export').onclick=downloadReport;
 $('test-bind').onclick=bindBoard;
 $('test-mode').onchange=()=>command('mode',{mode:$('test-mode').value});
 $('test-board').onchange=()=>{if(state)paint();};
 for(const [id,action]of [['test-refresh','refresh'],['test-load','load'],['test-start','start'],['test-next','next'],['test-abort','abort']])$(id).onclick=()=>command(action);
 await poll();
}catch(e){$('test-error').textContent=e.message;}})();
addEventListener('pagehide',()=>{if(state&&state.phase===2)navigator.sendBeacon('/test/action',new URLSearchParams({action:'abort',generation:state.generation}));});
})();
)SCRIPT";
