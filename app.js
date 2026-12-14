const API = "";
let locations = [];
const $ = id => document.getElementById(id);
async function api(path, options={}) {
  try {
    const r = await fetch(API + path, {headers:{"Content-Type":"application/json"}, ...options});
    const data = await r.json();
    if (!r.ok && data.message) throw new Error(data.message);
    return data;
  } catch (e) { toast(e.message || "Cannot connect to C++ backend. Start server.exe first."); throw e; }
}
function post(path, body={}) { return api(path,{method:"POST",body:JSON.stringify(body)}); }
function toast(message){const t=$("toast");t.textContent=message;t.classList.add("show");setTimeout(()=>t.classList.remove("show"),2600);}
function fillSelect(id, items, includeId=false){$(id).innerHTML=items.map((x,i)=>`<option value="${includeId?x.id:i}">${includeId?x.id+" · "+x.name:x.name||x}</option>`).join("");}
function esc(s){return String(s).replace(/[&<>"']/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));}
function showPage(name){document.querySelectorAll(".page").forEach(p=>p.classList.remove("active"));$("page-"+name).classList.add("active");document.querySelectorAll(".nav").forEach(n=>n.classList.toggle("active",n.dataset.page===name));const titles={overview:"City overview",routes:"Route finder",traffic:"Traffic control",emergency:"Emergency services",reports:"Road reports",history:"Navigation history",search:"Location search"};$("pageTitle").textContent=titles[name];$("crumb").textContent=name.toUpperCase();if(name==="reports")loadReports();if(name==="history")loadHistory();if(name==="traffic")loadTraffic();if(name==="emergency")loadEmergency();}
document.querySelectorAll(".nav").forEach(b=>b.addEventListener("click",()=>showPage(b.dataset.page)));
document.querySelectorAll("[data-go]").forEach(b=>b.addEventListener("click",()=>showPage(b.dataset.go)));
function drawMap(roads){
 const pos=[[50,48],[30,23],[22,67],[68,40],[87,18],[78,76],[12,87],[91,88]];
 let lines=roads.map(r=>`<line x1="${pos[r.from][0]}%" y1="${pos[r.from][1]}%" x2="${pos[r.to][0]}%" y2="${pos[r.to][1]}%" stroke="#9bb0d3" stroke-width="3" stroke-linecap="round"/>`).join("");
 let nodes=locations.map((l,i)=>`<g><circle cx="${pos[i][0]}%" cy="${pos[i][1]}%" r="7" fill="#4e7de3" stroke="white" stroke-width="3"/><text x="${pos[i][0]}%" y="${pos[i][1]}%" dx="11" dy="-10" font-size="10" font-weight="600" fill="#43536b">${esc(l.name)}</text></g>`).join("");
 $("cityMap").innerHTML=`<svg viewBox="0 0 100 100" preserveAspectRatio="none">${lines}${nodes}</svg>`;
}
async function init(){
 const map=await api("/api/map");locations=map.locations;drawMap(map.roads);
 ["routeStart","routeEnd","traverseStart"].forEach(id=>fillSelect(id,locations,true));
 fillSelect("bstId",locations,true);fillSelect("hashName",locations);
 await refreshStats();await loadSignal();
}
$("routeForm").addEventListener("submit",async e=>{e.preventDefault();const d=await post("/api/route",{start:+$("routeStart").value,destination:+$("routeEnd").value});if(!d.ok){$("routeResult").textContent=d.message;return;}const steps=d.path.map(x=>`<span>${esc(x.name)}</span>`).join("<b>→</b>");$("routeResult").innerHTML=`<b>Shortest route · ${d.distance} km</b><div class="route-steps" style="margin-top:10px">${steps}</div><small>Calculated by Dijkstra's shortest-path algorithm in C++.</small>`;toast("Shortest route calculated.");});
async function traverse(type){const d=await post("/api/traverse",{start:+$("traverseStart").value,type});$("traverseResult").innerHTML=`<b>${type.toUpperCase()} traversal order</b><div class="route-steps" style="margin-top:10px">${d.order.map(x=>`<span>${esc(x)}</span>`).join("<b>→</b>")}</div>`;}
$("bfsBtn").onclick=()=>traverse("bfs");$("dfsBtn").onclick=()=>traverse("dfs");
$("vehicleForm").addEventListener("submit",async e=>{e.preventDefault();await post("/api/traffic/add",{number:$("vehicleNumber").value,type:$("vehicleType").value});$("vehicleNumber").value="";await loadTraffic();toast("Vehicle added.");});
$("serveVehicle").onclick=async()=>{const d=await post("/api/traffic/serve");toast(d.message);loadTraffic();};
async function loadTraffic(){const a=await api("/api/traffic");$("vehicleList").innerHTML=a.length?a.map((v,i)=>`<div class="list-row"><div><b>${i+1}. ${esc(v.number)}</b><small>${esc(v.type)}</small></div><span class="pill">WAITING</span></div>`).join(""):'<div class="result empty">No vehicles waiting in the queue.</div>';}
async function loadSignal(){const d=await api("/api/signals");$("signalName").textContent=d.current;}
$("nextSignal").onclick=async()=>{const d=await post("/api/signals/next");$("signalName").textContent=d.current;toast("Signal rotation updated.");};
$("emergencyForm").addEventListener("submit",async e=>{e.preventDefault();const d=await post("/api/emergency/add",{number:$("emNumber").value,type:$("emType").value,priority:+$("emPriority").value});toast(d.message);$("emNumber").value="";await loadEmergency();});
$("serveEmergency").onclick=async()=>{const d=await post("/api/emergency/serve");toast(d.message);loadEmergency();};
async function loadEmergency(){const a=await api("/api/emergency");$("emergencyCount").textContent=a.length;$("emergencyList").innerHTML=a.length?a.map(v=>`<div class="list-row"><div><b>${esc(v.number)} · ${esc(v.type)}</b><small>Priority level ${v.priority}</small></div><span class="pill ${v.priority===3?"high":v.priority===2?"medium":""}">${v.priority===3?"HIGH":v.priority===2?"MEDIUM":"NORMAL"}</span></div>`).join(""):'<div class="result empty">No emergency units waiting.</div>';}
$("reportForm").addEventListener("submit",async e=>{e.preventDefault();const d=await post("/api/reports",{location:$("reportLocation").value,type:$("reportType").value,details:$("reportDetails").value});toast(d.message);$("reportForm").reset();await loadReports();await refreshStats();});
async function loadReports(){const a=await api("/api/reports");$("reportCount").textContent=a.length;$("reportList").innerHTML=a.length?a.slice().reverse().map(r=>`<div class="list-row"><div><b>#${r.id} · ${esc(r.type)}</b><small>${esc(r.location)} · ${esc(r.details)}</small></div><span class="pill">RECORDED</span></div>`).join(""):'<div class="result empty">No road reports submitted yet.</div>';}
async function loadHistory(){const a=await api("/api/history");$("historyList").innerHTML=a.length?a.slice().reverse().map((h,i)=>`<div class="list-row"><div><b>Route ${a.length-i}</b><small>${esc(h)}</small></div><span class="pill">SAVED</span></div>`).join(""):'<div class="result empty">No navigation history in this session.</div>';}
$("undoHistory").onclick=async()=>{const d=await post("/api/history/undo");toast(d.message);loadHistory();};
$("bstForm").addEventListener("submit",async e=>{e.preventDefault();const d=await post("/api/bst/search",{id:+$("bstId").value});$("bstResult").textContent=d.ok?`Found location: ${d.name} (ID ${d.id})`:d.message;});
$("hashForm").addEventListener("submit",async e=>{e.preventDefault();const d=await post("/api/hash/search",{name:$("hashName").value});$("hashResult").textContent=d.ok?`Found location: ${d.name} (ID ${d.id})`:d.message;});
$("sortBtn").onclick=async()=>{const a=await api("/api/sort");$("sortedList").innerHTML=a.map((x,i)=>`<span>${i+1}. ${esc(x)}</span>`).join("");};
async function refreshStats(){await loadReports();await loadEmergency();}
init().catch(()=>{});

$("binaryForm").addEventListener("submit",async e=>{e.preventDefault();const d=await post("/api/binary-search",{name:$("binaryName").value});$("binaryResult").textContent=d.ok?`Found ${d.name} at sorted array position ${d.position}.` : d.message;});
