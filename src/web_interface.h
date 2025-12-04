#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="tr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
    <title>HUD OS ULTIMATE</title>
    <style>
        :root { --primary: #00e5ff; --bg: #0a0a0a; --panel: #141414; --border: #333; --text: #eee; --danger: #ff3b30; --success: #0f0; }
        body { background-color: var(--bg); color: var(--text); font-family: 'Segoe UI', monospace; margin: 0; padding: 10px; font-size:13px; }
        .container { width: 100%; max-width: 500px; margin: 0 auto; }
        .header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 15px; border-bottom: 1px solid var(--border); padding-bottom: 10px; }
        h2 { margin: 0; color: var(--primary); letter-spacing: 1px; font-size:18px; }
        .badge { background: #333; color: #fff; padding: 2px 6px; border-radius: 4px; font-size: 10px; }
        .screen-wrap { background: #000; padding: 15px; border: 1px solid var(--border); border-radius: 8px; margin-bottom: 15px; text-align:center; }
        canvas { background: #000; border: 2px solid #222; image-rendering: pixelated; width: 288px; height: 160px; margin-bottom:10px; box-shadow: 0 0 15px rgba(0, 229, 255, 0.1); }
        .mirror-box { background:#1a1a1a; padding:10px; border-radius:6px; display:inline-block; border:1px solid #333; margin-top:10px; }
        .mirror-box input { width:auto; vertical-align:middle; cursor:pointer; }
        .mirror-box label { display:inline; color:#fff; cursor:pointer; vertical-align:middle; font-weight:bold; font-size:12px; }
        .tabs { display: flex; gap: 5px; margin-bottom: 15px; flex-wrap:wrap; }
        .tab { flex: 1; background: var(--panel); border: 1px solid var(--border); padding: 10px; text-align: center; cursor: pointer; border-radius: 6px; font-weight: bold; color: #888; transition: 0.2s; min-width:60px; }
        .tab.active { background: var(--primary); color: #000; border-color: var(--primary); }
        .tab-tools { background: #222; color: #ffeb3b; }
        .tab-tools.active { background: #ffeb3b; color: #000; border-color: #ffeb3b; }
        .tab-add { background: #222; color: #0f0; font-size:16px; flex:0 0 40px; }
        .card { background: var(--panel); border: 1px solid var(--border); padding: 15px; border-radius: 8px; margin-bottom: 15px; }
        .row { display: flex; gap: 10px; margin-bottom: 10px; align-items: center; }
        .col { flex: 1; }
        label { display: block; font-size: 10px; color: #aaa; margin-bottom: 3px; text-transform: uppercase; letter-spacing:0.5px; }
        select, input[type=text], input[type=number] { width: 100%; background: #222; border: 1px solid #444; color: #fff; padding: 8px; border-radius: 4px; box-sizing: border-box; font-family:monospace; }
        select:focus, input:focus { border-color: var(--primary); outline: none; }
        button { width: 100%; padding: 12px; border: none; border-radius: 4px; font-weight: bold; cursor: pointer; transition: 0.2s; text-transform:uppercase; font-size:12px; }
        .btn-primary { background: var(--primary); color: #000; }
        .btn-primary:hover { background: #00b8cc; }
        .btn-sec { background: #333; color: #fff; width:auto; padding: 8px 20px; }
        .btn-sec:hover { background: #444; }
        .btn-danger { background: var(--danger); color: #fff; padding: 5px 10px; font-size:10px; width:auto; }
        .btn-action { background: #444; color: #fff; width: auto; padding: 8px 15px; font-size:11px; }
        .btn-action:hover { background: #666; }
        input[type=range] { width: 100%; -webkit-appearance: none; background: transparent; }
        input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; height: 14px; width: 14px; border-radius: 50%; background: var(--primary); margin-top: -5px; cursor: pointer; }
        input[type=range]::-webkit-slider-runnable-track { width: 100%; height: 4px; background: #444; border-radius: 2px; }
        .slot-editor { border-left: 3px solid var(--primary); padding-left: 10px; margin-bottom: 15px; background: #1a1a1a; padding: 10px; border-radius: 0 6px 6px 0; }
        .slot-title { font-size: 12px; font-weight: bold; color: #fff; margin-bottom: 5px; display: flex; justify-content: space-between; align-items:center; }
        .adv-toggle { color: var(--primary); cursor: pointer; font-size: 10px; text-decoration: underline; background:#111; padding:3px 6px; border-radius:3px; }
        .adv-panel { display: none; padding-top: 10px; border-top: 1px solid #333; margin-top: 8px; }
        #terminal { width: 100%; height: 150px; background: #111; color: #0f0; border: 1px solid #444; font-family: 'Courier New', monospace; font-size: 11px; padding: 5px; resize: none; margin-bottom: 10px; }
        .log-entry { margin-bottom: 2px; border-bottom: 1px solid #222; padding-bottom: 2px; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <div><h2>HUD OS ULTIMATE</h2><span class="badge">v20</span></div>
            <div style="font-size:10px; color:#aaa">BAĞLANTI: <span style="color:#0f0">WIFI</span></div>
        </div>

        <div class="screen-wrap">
            <canvas id="cvs" width="288" height="160"></canvas>
            <div class="row" style="justify-content:center; gap:10px;">
                <button class="btn-sec" onclick="toggleSim()" id="simBtn">SİMÜLASYONU BAŞLAT</button>
            </div>
            <div class="mirror-box">
                <label><input type="checkbox" id="mirrorCheck" onchange="toggleMirror()"> CANLI YANSIT (OBD/SIM)</label>
            </div>
        </div>

        <div class="tabs" id="tab-container"></div>

        <div id="page-editor" style="display:block;">
            <div class="card">
                <div class="row">
                   <div class="col"><label>SAYFA ADI</label><input type="text" id="pageName" oninput="updatePageName()"></div>
                   <div class="col" style="flex:0"><button class="btn-danger" onclick="deletePage()">SIL</button></div>
                </div>
                <hr style="border:0; border-top:1px solid #333; margin:10px 0;">
                <label>EKRAN DİZİLİMİ</label>
                <select id="layout" onchange="renderSlots()">
                    <option value="0">1. TEK (DEV EKRAN)</option>
                    <option value="1">2. İKİLİ (DİKEY AYRIK)</option>
                    <option value="2">3. İKİLİ (YATAY AYRIK)</option>
                    <option value="3">4. HİBRİT (3 BÖLME)</option>
                    <option value="4">5. ÜÇLÜ (ALT BAR)</option>
                    <option value="5">6. DÖRTLÜ IZGARA</option>
                    <option value="6">7. GRAFİK ODAKLI</option>
                </select>

                <div id="sep-controls" style="margin-top:10px; display:none;">
                    <label style="color:#00e5ff">ÇİZGİ AYARLARI</label>
                    <div class="row">
                        <div class="col"><label><input type="checkbox" id="hideSep" onchange="updateSim()"> GİZLE</label></div>
                        <div class="col"><label>KAYDIR (<span id="sov">0</span>)</label><input type="range" id="sepOff" min="-20" max="20" value="0" oninput="sliderUpd('sep')"></div>
                    </div>
                </div>
            </div>

            <div id="slots-container"></div>
        </div>

        <div id="tools-panel" style="display:none;">
            <div class="card">
                <label>TERMİNAL / LOG</label>
                <textarea id="terminal" readonly>Sistem Başlatıldı...</textarea>
                <div class="row">
                    <div class="col"><input type="text" id="cmdInput" placeholder="OBD Komutu (Örn: 010C)"></div>
                    <div class="col" style="flex:0"><button class="btn-action" onclick="sendCustomCmd()">GÖNDER</button></div>
                </div>
                <div class="row" style="margin-top:10px;">
                     <div class="col"><button class="btn-sec" onclick="readDTC()">HATA KODLARINI OKU (DTC)</button></div>
                     <div class="col"><button class="btn-sec" onclick="clearDTC()">HATALARI SİL</button></div>
                </div>
                <div id="dtcResult" style="margin-top:10px; padding:10px; background:#111; display:none; border:1px dashed #444;"></div>
            </div>
        </div>

        <div class="card">
            <label>GENEL AYARLAR</label>
            <div class="row">
                <div class="col"><label>BİRİMLER</label><select id="units" onchange="syncGlobal()"><option value="1">GÖSTER</option><option value="0">GİZLE</option></select></div>
                <div class="col"><label>RENK MODU</label><select id="inv" onchange="syncGlobal()"><option value="0">NORMAL</option><option value="1">TERS (SİYAH/BEYAZ)</option></select></div>
                <div class="col"><label>YÖN</label><select id="rot" onchange="syncGlobal()"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></div>
            </div>
            <button class="btn-primary" onclick="uploadConfig()" id="saveBtn">AYARLARI KAYDET VE ÇIK</button>
        </div>
    </div>

    <script>
        const DB = [%DB_JSON%];
        let serverPages = [%PAGES_JSON%];
        let serverUnit = "%UNIT%";
        let serverRot = "%ROT%";

        const defSlot = { p:0, l:"RPM", f:8, g:0, x:0, y:0, a:0, lx:0, ly:0, lf:6, gx:0, gy:0, gw:0, gh:0, up:0 };
        const defPage = { n:"YENI SAYFA", l:0, hs:false, so:0, s:[{...defSlot, f:24, g:1}] };

        let pages = (serverPages && Array.isArray(serverPages) && serverPages.length > 0) ? serverPages : [JSON.parse(JSON.stringify(defPage))];
        let activePage = 0;
        let toolsActive = false;
        let simActive = false;
        let simInterval = null;
        let currentValues = [0, 0, 0, 0];
        let ws = null;

        const canvas = document.getElementById('cvs');
        const ctx = canvas.getContext('2d');
        const SCALE = 4;

        function init() {
            if(document.getElementById('units')) document.getElementById('units').value = serverUnit;
            if(document.getElementById('rot')) document.getElementById('rot').value = serverRot;
            renderTabs();
            setPage(0);
            connectWS();
        }

        function connectWS() {
            ws = new WebSocket('ws://' + location.hostname + ':81');
            ws.onopen = function() { log("WS Bağlandı"); };
            ws.onmessage = function(e) {
                try {
                    let d = JSON.parse(e.data);
                    if(d.v && Array.isArray(d.v)) {
                        // Telemetry Data (Live)
                        if(document.getElementById('mirrorCheck').checked && !simActive) {
                             // Update local values from device
                             // Need to map values to current slots
                             // But the device sends what is on ITS screen.
                             // If we are editing a DIFFERENT page, this might be confusing.
                             // Ideally, when Mirror is ON, we should see what the device sees.
                             // For now, let's just assume we are in sync or just log it if needed.
                             // Actually, update currentValues for drawing
                             for(let i=0; i<d.v.length; i++) {
                                 if(i < 4) {
                                    // Parse value. The device sends strings.
                                    let val = parseFloat(d.v[i].v);
                                    if(!isNaN(val)) currentValues[i] = val;
                                 }
                             }
                             drawScreen();
                        }
                    } else if(d.type === 'log') {
                        log(d.msg);
                    } else if(d.type === 'dtc') {
                        showDTC(d.codes);
                    }
                } catch(err) { console.log(err); }
            };
            ws.onclose = function() { setTimeout(connectWS, 2000); };
        }

        function log(msg) {
            let t = document.getElementById('terminal');
            t.value += "\n> " + msg;
            t.scrollTop = t.scrollHeight;
        }

        function sendCustomCmd() {
            let c = document.getElementById('cmdInput').value;
            if(!c) return;
            log("Giden: " + c);
            fetch('/cmd?c=' + encodeURIComponent(c));
            document.getElementById('cmdInput').value = "";
        }

        function readDTC() {
            log("DTC Okunuyor...");
            fetch('/cmd?c=READ_DTC');
        }

        function clearDTC() {
            if(confirm("Hataları silmek istediğinize emin misiniz?")) {
                log("DTC Siliniyor...");
                fetch('/cmd?c=CLEAR_DTC');
            }
        }

        function showDTC(codes) {
            let el = document.getElementById('dtcResult');
            el.style.display = 'block';
            if(!codes || codes.length === 0) {
                el.innerHTML = "<span style='color:#0f0'>HATA KODU BULUNAMADI.</span>";
            } else {
                el.innerHTML = "<strong style='color:red'>BULUNAN HATALAR:</strong><br>" + codes.join("<br>");
            }
        }

        function syncGlobal() {
           let u = document.getElementById('units').value;
           let r = document.getElementById('rot').value;
           let i = document.getElementById('inv').value;
           fetch(`/sync?u=${u}&r=${r}&inv=${i}`).catch(e=>{});
           updateSim();
        }

        function renderTabs() {
            let html = '';
            pages.forEach((p, i) => {
                html += `<div class="tab ${(!toolsActive && i===activePage)?'active':''}" onclick="setPage(${i})">${p.n || ('SAYFA '+(i+1))}</div>`;
            });
            if (pages.length < 5) html += `<div class="tab tab-add" onclick="addPage()">+</div>`;
            html += `<div class="tab tab-tools ${toolsActive?'active':''}" onclick="setTools()">ARAÇLAR</div>`;
            document.getElementById('tab-container').innerHTML = html;
        }

        function setPage(idx) {
            if(idx >= pages.length) idx = 0;
            saveCurrentUI();
            activePage = idx;
            toolsActive = false;
            document.getElementById('page-editor').style.display = 'block';
            document.getElementById('tools-panel').style.display = 'none';
            renderTabs();
            loadUI();
            fetch(`/sync?pg=${activePage}`).catch(e=>{});
        }

        function setTools() {
            saveCurrentUI();
            toolsActive = true;
            document.getElementById('page-editor').style.display = 'none';
            document.getElementById('tools-panel').style.display = 'block';
            renderTabs();
        }

        function addPage() {
            if (pages.length >= 5) return;
            saveCurrentUI();
            let newP = JSON.parse(JSON.stringify(defPage));
            newP.n = "SAYFA " + (pages.length + 1);
            pages.push(newP);
            setPage(pages.length - 1);
        }

        function deletePage() {
            if (pages.length <= 1) return alert("En az 1 sayfa kalmalı!");
            if (confirm("Bu sayfayı silmek istiyor musunuz?")) {
                pages.splice(activePage, 1);
                setPage(0);
            }
        }

        function updatePageName() {
            pages[activePage].n = document.getElementById('pageName').value;
            renderTabs();
        }

        function loadUI() {
            let p = pages[activePage];
            document.getElementById('layout').value = p.l;
            document.getElementById('pageName').value = p.n || "SAYFA " + (activePage+1);
            document.getElementById('hideSep').checked = p.hs || false;
            document.getElementById('sepOff').value = p.so || 0;
            document.getElementById('sov').innerText = p.so || 0;
            document.getElementById('sep-controls').style.display = (p.l > 0 && p.l < 6) ? 'block' : 'none';
            renderSlots(false);
            let slotCount = getSlotCount(p.l);
            for (let i = 0; i < slotCount; i++) {
                if (!p.s[i]) p.s[i] = JSON.parse(JSON.stringify(defSlot));
                let s = p.s[i];
                setVal('p'+i, s.p); setVal('l'+i, s.l);
                setVal('f'+i, s.f||8); setVal('lf'+i, s.lf||6);
                setVal('g'+i, s.g); setVal('a'+i, s.a);
                setVal('x'+i, s.x); setVal('y'+i, s.y);
                setVal('lx'+i, s.lx||0); setVal('ly'+i, s.ly||0);
                setVal('gx'+i, s.gx||0); setVal('gy'+i, s.gy||0); setVal('gw'+i, s.gw||0); setVal('gh'+i, s.gh||0);
                setVal('up'+i, s.up||0);
                sliderUpd(i);
            }
            drawScreen();
        }

        function saveCurrentUI() {
            if (toolsActive) return;
            if (!pages[activePage]) return;
            let p = pages[activePage];
            p.l = parseInt(document.getElementById('layout').value);
            p.hs = document.getElementById('hideSep').checked;
            p.so = parseInt(document.getElementById('sepOff').value);
            let slotCount = getSlotCount(p.l);
            for (let i = 0; i < slotCount; i++) {
                if (document.getElementById('p' + i)) {
                    p.s[i] = {
                        p: parseInt(getVal('p'+i)), l: getVal('l'+i),
                        f: parseInt(getVal('f'+i)), lf: parseInt(getVal('lf'+i)),
                        g: parseInt(getVal('g'+i)), a: parseInt(getVal('a'+i)),
                        x: parseInt(getVal('x'+i)), y: parseInt(getVal('y'+i)),
                        lx: parseInt(getVal('lx'+i)), ly: parseInt(getVal('ly'+i)),
                        gx: parseInt(getVal('gx'+i)), gy: parseInt(getVal('gy'+i)), gw: parseInt(getVal('gw'+i)), gh: parseInt(getVal('gh'+i)),
                        up: parseInt(getVal('up'+i))
                    };
                }
            }
        }

        function getSlotCount(layout) {
            if (layout == 0 || layout == 6) return 1;
            if (layout < 3) return 2;
            if (layout < 5) return 3;
            return 4;
        }

        function renderSlots(shouldSave = true) {
            if(shouldSave) saveCurrentUI();
            let layout = parseInt(document.getElementById('layout').value);
            let count = getSlotCount(layout);
            let html = '';
            let pidOpts = DB.map((d, i) => `<option value="${i}">${d.n}</option>`).join('');

            for (let i = 0; i < count; i++) {
                html += `<div class="slot-editor">
    <div class="slot-title"><span>KUTU ${i + 1}</span><span class="adv-toggle" onclick="toggleAdv(${i})">GELİŞMİŞ ▼</span></div>
    <div class="row"><div class="col" style="flex:2"><label>VERİ</label><select id="p${i}" onchange="autoLabel(${i})">${pidOpts}</select></div><div class="col"><label>ETİKET</label><input type="text" id="l${i}" oninput="updateSim()"></div></div>
    <div id="adv${i}" class="adv-panel">
        <div class="row">
            <div class="col"><label>DEĞER BOYUTU (<span id="fv${i}">8</span>px)</label><input type="range" id="f${i}" min="6" max="32" oninput="sliderUpd(${i})"></div>
            <div class="col"><label>ETİKET BOYUTU (<span id="lfv${i}">6</span>px)</label><input type="range" id="lf${i}" min="6" max="12" oninput="sliderUpd(${i})"></div>
        </div>
        <div class="row"><div class="col"><label>GRAFİK</label><select id="g${i}" onchange="updateSim()"><option value="0">YOK</option><option value="1">ÇİZGİ</option><option value="2">DOLU</option><option value="3">BAR</option><option value="4">KADRAN</option></select></div><div class="col"><label>HİZA</label><select id="a${i}" onchange="updateSim()"><option value="0">OTOMATİK (ORTA)</option><option value="1">SOLA YASLA</option><option value="2">SAĞA YASLA</option></select></div></div>
        <div class="row"><div class="col"><label>BİRİM KONUMU</label><select id="up${i}" onchange="updateSim()"><option value="0">YANINDA</option><option value="1">ALTINDA</option><option value="2">GİZLE (YOK)</option></select></div></div>
        <div style="border-top:1px dashed #333; margin:5px 0; padding-top:5px"><label style="color:#00e5ff">KONUM (OFFSET)</label><div class="row"><div class="col"><label>X (<span id="xv${i}">0</span>)</label><input type="range" id="x${i}" min="-30" max="30" value="0" oninput="sliderUpd(${i})"></div><div class="col"><label>Y (<span id="yv${i}">0</span>)</label><input type="range" id="y${i}" min="-20" max="20" value="0" oninput="sliderUpd(${i})"></div></div></div>
        <div style="border-top:1px dashed #333; margin:5px 0; padding-top:5px"><label style="color:#00e5ff">ETİKET AYAR</label><div class="row"><div class="col"><label>L-X (<span id="lxv${i}">0</span>)</label><input type="range" id="lx${i}" min="-30" max="30" value="0" oninput="sliderUpd(${i})"></div><div class="col"><label>L-Y (<span id="lyv${i}">0</span>)</label><input type="range" id="ly${i}" min="-20" max="20" value="0" oninput="sliderUpd(${i})"></div></div></div>
        <div style="border-top:1px dashed #333; margin:5px 0; padding-top:5px"><label style="color:#00e5ff">GRAFİK AYAR</label><div class="row"><div class="col"><label>G-X</label><input type="number" id="gx${i}" value="0" onchange="updateSim()"></div><div class="col"><label>G-Y</label><input type="number" id="gy${i}" value="0" onchange="updateSim()"></div><div class="col"><label>G-W</label><input type="number" id="gw${i}" value="0" onchange="updateSim()"></div><div class="col"><label>G-H</label><input type="number" id="gh${i}" value="0" onchange="updateSim()"></div></div></div>
    </div></div>`;
            }
            document.getElementById('slots-container').innerHTML = html;
            if(shouldSave) loadUI();
        }

        function toggleAdv(id) { let el = document.getElementById('adv' + id); el.style.display = (el.style.display === 'block') ? 'none' : 'block'; }
        function sliderUpd(id) {
            if(id === 'sep') { document.getElementById('sov').innerText = document.getElementById('sepOff').value; updateSim(); return; }
            const map = { x:'xv', y:'yv', lx:'lxv', ly:'lyv', f:'fv', lf:'lfv' };
            for(let k in map) { let el=document.getElementById(k+id); if(el) document.getElementById(map[k]+id).innerText = el.value; }
            updateSim();
        }
        function autoLabel(id) { let pidIdx = getVal('p'+id); document.getElementById('l'+id).value = DB[pidIdx].n; updateSim(); }
        function getVal(id) { let el=document.getElementById(id); return el ? el.value : 0; }
        function val(id) { return getVal(id); }
        function setVal(id, v) { let el=document.getElementById(id); if(el) el.value=v; }
        function updateSim() { if (!simActive) drawScreen(); }

        // --- DRAWING ENGINE ---
        function drawScreen() {
            saveCurrentUI();
            let p = pages[activePage];
            let rot = parseInt(document.getElementById('rot').value);
            let inv = document.getElementById('inv').value == "1";

            ctx.fillStyle = inv ? '#fff' : '#000';
            ctx.fillRect(0, 0, 288, 160);
            ctx.strokeStyle = inv ? '#000' : '#333';
            ctx.lineWidth = 2;

            if (rot > 0) {
                ctx.save();
                if(rot==1) { ctx.translate(144,80); ctx.rotate(Math.PI/2); ctx.translate(-144,-80); }
                if(rot==2) { ctx.translate(288, 160); ctx.rotate(Math.PI); }
                if(rot==3) { ctx.translate(144,80); ctx.rotate(-Math.PI/2); ctx.translate(-144,-80); }
            }

            let l = p.l;
            let so = (p.so || 0) * SCALE;
            let hs = p.hs;

            if (l == 0) drawBox(0, 0, 0, 72, 40, inv);
            if (l == 1) {
                let mid = (35*SCALE) + so;
                drawBox(0, 0, 0, mid/SCALE, 40, inv);
                if(!hs) { ctx.beginPath(); ctx.moveTo(mid,0); ctx.lineTo(mid,160); ctx.stroke(); }
                drawBox(1, mid/SCALE + 2/SCALE, 0, (288-mid-8)/SCALE, 40, inv);
            }
            if (l == 2) {
                let mid = (19*SCALE) + so;
                drawBox(0, 0, 0, 72, mid/SCALE, inv);
                if(!hs) { ctx.beginPath(); ctx.moveTo(0,mid); ctx.lineTo(288,mid); ctx.stroke(); }
                drawBox(1, 0, mid/SCALE + 2/SCALE, 72, (160-mid-8)/SCALE, inv);
            }
            if (l == 3) { drawBox(0, 0, 0, 40, 40, inv); drawBox(1, 42, 0, 30, 19, inv); drawBox(2, 42, 21, 30, 19, inv); if(!hs) { ctx.strokeRect(164,0,2,160); ctx.strokeRect(164,80,124,2); } }
            if (l == 4) { drawBox(0, 0, 0, 72, 24, inv); drawBox(1, 0, 26, 35, 14, inv); drawBox(2, 37, 26, 35, 14, inv); if(!hs) { ctx.strokeRect(0,100,288,2); ctx.strokeRect(144,100,2,60); } }
            if (l == 5) { drawBox(0, 0, 0, 35, 19, inv); drawBox(1, 37, 0, 35, 19, inv); drawBox(2, 0, 21, 35, 19, inv); drawBox(3, 37, 21, 35, 19, inv); if(!hs) { ctx.strokeRect(144,0,2,160); ctx.strokeRect(0,80,288,2); } }
            if (l == 6) drawBox(0, 0, 0, 72, 40, inv);

            if (rot > 0) ctx.restore();
        }

        function drawBox(id, x, y, w, h, inv) {
            let s = pages[activePage].s[id]; if (!s) return;
            let sx = x * SCALE; let sy = y * SCALE; let sw = w * SCALE; let sh = h * SCALE;
            let pid = DB[s.p];
            let valNum = simActive ? currentValues[id] : (pid.min + (pid.max - pid.min) / 2);

            // FIX: Turbo/Bar ondalık gösterme (Web Tarafı)
            let valStr = (pid.type === 1 || pid.type === 2 || pid.type === 3) ? valNum.toFixed(1) : Math.floor(valNum).toString();

            let colorMain = inv ? '#000' : '#fff';
            let colorSec = inv ? '#333' : '#888';
            let colorGraph = inv ? 'rgba(0,0,0,0.2)' : 'rgba(0,229,255,0.2)';
            let colorGraphLine = inv ? '#000' : '#00e5ff';

            if (s.g > 0) {
                let gX = (s.gx || 0) * SCALE; let gY = (s.gy || 0) * SCALE;
                let gW = (s.gw || 0) ? (s.gw * SCALE) : sw; let gH = (s.gh || 0) ? (s.gh * SCALE) : sh;
                let finalGX = sx + gX; let finalGY = sy + gY;
                ctx.fillStyle = colorGraph;
                if (s.g == 1 || s.g == 2) {
                    ctx.beginPath(); let stepX = gW / 20; ctx.moveTo(finalGX, finalGY + gH);
                    for (let i = 0; i <= 20; i++) { let rndH = simActive ? Math.random() * gH * 0.8 : gH * 0.5; ctx.lineTo(finalGX + (i * stepX), finalGY + gH - rndH); }
                    if (s.g == 2) { ctx.lineTo(finalGX + gW, finalGY + gH); ctx.lineTo(finalGX, finalGY + gH); ctx.fill(); } else { ctx.strokeStyle = colorGraphLine; ctx.lineWidth = 2; ctx.stroke(); }
                } else if (s.g == 3) {
                    let pct = (valNum - pid.min) / (pid.max - pid.min); ctx.fillRect(finalGX, finalGY + gH - 20, gW * pct, 20);
                } else if (s.g == 4) {
                    let pct = (valNum - pid.min) / (pid.max - pid.min); ctx.strokeStyle = colorSec; ctx.lineWidth = 4; ctx.strokeRect(finalGX, finalGY + gH - 24, gW, 12); ctx.fillStyle = colorGraphLine; ctx.fillRect(finalGX, finalGY + gH - 24, gW * pct, 12);
                }
            }

            if(s.l.length > 0) {
                let lx = (s.lx || 0) * SCALE; let ly = (s.ly || 0) * SCALE; let lfs = (s.lf || 6) * SCALE * 0.4;
                ctx.font = `${lfs}px monospace`; ctx.fillStyle = colorSec;
                let strW = ctx.measureText(s.l).width;
                let cx = sx + (sw - strW)/2;
                if(s.a==1) cx=sx+4; if(s.a==2) cx=sx+sw-strW-4;
                ctx.fillText(s.l, cx + lx, sy + (lfs*1.5) + ly);
            }

            ctx.fillStyle = colorMain;
            let fs = (s.f || 8) * SCALE * 0.4;
            ctx.font = `bold ${fs}px monospace`;
            let valW = ctx.measureText(valStr).width;

            let unit = (document.getElementById('units').value == "1") ? pid.u : "";
            if(s.up == 2) unit = "";

            ctx.font = "10px monospace";
            let unitW = ctx.measureText(unit).width;

            let totalW = valW;
            if(s.up == 0 && unit.length > 0) totalW += unitW + 8;

            let vx = sx + (sw - totalW)/2;
            if(s.a==1) vx=sx+4; if(s.a==2) vx=sx+sw-totalW-4;

            let vy = sy + (sh/2) + (fs/3) + (s.y*SCALE);
            if(s.up == 1 && unit.length>0) vy -= (fs/4);

            ctx.font = `bold ${fs}px monospace`;
            ctx.fillText(valStr, vx, vy);

            if(unit.length > 0) {
                ctx.font = "10px monospace"; ctx.fillStyle = colorSec;
                if(s.up == 0) { ctx.fillText(unit, vx + valW + 8, vy); }
                else {
                    let ux = sx + (sw - unitW)/2;
                    if(s.a==1) ux=sx+4; if(s.a==2) ux=sx+sw-unitW-4;
                    ctx.fillText(unit, ux, vy + 16);
                }
            }
        }

        function toggleSim() {
            simActive = !simActive; let btn = document.getElementById('simBtn');
            if (simActive) {
                fetch('/devsim').catch(e=>{});
                let p = pages[activePage]; let count = getSlotCount(p.l);
                for (let i = 0; i < count; i++) { if (p.s[i]) { let pid = DB[p.s[i].p]; currentValues[i] = pid.min + (pid.max - pid.min) / 2; } }
                btn.innerText = "DURDUR"; btn.className = "btn-danger"; simInterval = setInterval(simStep, 100);
            } else {
                fetch('/devsim').catch(e=>{});
                btn.innerText = "BAŞLAT"; btn.className = "btn-sec"; clearInterval(simInterval); updateSim();
            }
        }

        function toggleMirror() {
            let chk = document.getElementById('mirrorCheck').checked;
            fetch('/devsim').catch(e=>{});
        }

        function simStep() {
            let p = pages[activePage]; let slotCount = getSlotCount(p.l);
            let query = "?pg="+activePage+"&ly="+p.l+"&u="+val('units')+"&r="+val('rot')+"&inv="+val('inv')+"&hs="+(p.hs?1:0)+"&so="+p.so;
            let chk = document.getElementById('mirrorCheck').checked;
            let t = Date.now();

            for (let i = 0; i < slotCount; i++) {
                if (!p.s[i]) continue;
                let pid = DB[p.s[i].p];
                // SİNÜS DALGASI (Zaman Bazlı)
                let range = pid.max - pid.min;
                let wave = Math.sin(t * 0.002 + (i * 1.5));
                let norm = (wave + 1.0) / 2.0;
                currentValues[i] = pid.min + (range * norm);

                if(chk) {
                    let valS = (pid.type===1 || pid.type===2 || pid.type===3) ? currentValues[i].toFixed(1) : Math.floor(currentValues[i]);
                    let s = p.s[i];
                    query += `&v${i}=${valS}&r${i}=${currentValues[i]}&lbl${i}=${s.l}&pid${i}=${s.p}&f${i}=${s.f}&lf${i}=${s.lf}&g${i}=${s.g}&a${i}=${s.a}`;
                    query += `&x${i}=${s.x}&y${i}=${s.y}&lx${i}=${s.lx||0}&ly${i}=${s.ly||0}`;
                    query += `&gx${i}=${s.gx||0}&gy${i}=${s.gy||0}&gw${i}=${s.gw||0}&gh${i}=${s.gh||0}&up${i}=${s.up||0}`;
                }
            }
            drawScreen();
            if(chk) fetch('/sync' + query).catch(e=>{});
        }

        function uploadConfig() {
            saveCurrentUI();
            let payload = { unit: (document.getElementById('units').value == "1"), rot: parseInt(document.getElementById('rot').value), pc: pages.length, pages: pages };
            let btn = document.getElementById('saveBtn'); let oldText = btn.innerText;
            btn.innerText = "YÜKLENİYOR..."; btn.disabled = true;
            fetch('/save', { method: 'POST', headers: {'Content-Type': 'text/plain'}, body: JSON.stringify(payload) })
            .then(r => { alert("BAŞARILI! Cihaz yeniden başlatılıyor..."); location.reload(); })
            .catch(e => { alert("HATA! WiFi Bağlantısını kontrol edin."); })
            .finally(() => { btn.innerText = oldText; btn.disabled = false; });
        }

        init();
    </script>
</body>
</html>
)rawliteral";

#endif