#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>EAPOL MANAGER V2</title>
    <style>
        :root { --bg: #050505; --text: #00ffcc; --accent: #ff00ff; --panel: #111; --border: #333; --danger: #ff0055; }
        body { font-family: 'Courier New', monospace; background: var(--bg); color: var(--text); margin: 0; padding: 10px; }
        .container { max-width: 800px; margin: 0 auto; background: var(--panel); border: 1px solid var(--border); border-radius: 5px; padding: 15px; }
        h2 { border-bottom: 2px solid var(--accent); padding-bottom: 5px; margin-top: 0; text-shadow: 0 0 5px var(--accent); }
        .row { display: flex; gap: 10px; margin-bottom: 15px; flex-wrap: wrap; }
        .card { flex: 1; background: #000; border: 1px solid #222; padding: 10px; border-radius: 4px; min-width: 150px; text-align: center; }
        .card h3 { margin: 0 0 5px 0; font-size: 14px; color: #888; }
        .card .val { font-size: 24px; font-weight: bold; color: #fff; }
        .btn { padding: 8px 15px; border: none; border-radius: 3px; font-weight: bold; cursor: pointer; color: #000; width: 100%; box-sizing: border-box; margin-bottom: 5px; }
        .btn-pri { background: var(--text); }
        .btn-dan { background: var(--danger); color: #fff; }
        .btn-sec { background: #333; color: #fff; border: 1px solid #555; }
        table { width: 100%; border-collapse: collapse; margin-top: 10px; font-size: 12px; }
        th, td { padding: 8px; text-align: left; border-bottom: 1px solid #222; }
        th { color: var(--accent); }
        #log { background: #000; color: #aaa; padding: 10px; height: 150px; overflow-y: auto; border: 1px solid #333; font-size: 11px; margin-bottom: 10px; }
        .status-dot { height: 10px; width: 10px; background-color: #555; border-radius: 50%; display: inline-block; margin-right: 5px; }
        .active { background-color: #0f0; box-shadow: 0 0 5px #0f0; }
        .nav { margin-bottom: 15px; display: flex; gap: 5px; }
        .tab { padding: 8px 15px; background: #222; cursor: pointer; border: 1px solid #333; color: #888; }
        .tab.active { background: var(--accent); color: #000; border-color: var(--accent); font-weight: bold; }
    </style>
</head>
<body>
    <div class="container">
        <div class="nav">
            <div class="tab active" onclick="show('files')" id="t-files">FILES</div>
            <div class="tab" onclick="show('monitor')" id="t-monitor">MONITOR</div>
        </div>

        <!-- FILE MANAGER -->
        <div id="v-files">
            <h2>STORAGE</h2>
            <div class="stats" style="margin-bottom:10px; font-size:12px; color:#666">
                STORAGE: <span id="st-info">Loading...</span>
            </div>
            <table>
                <thead><tr><th>FILE</th><th>SIZE</th><th>ACTION</th></tr></thead>
                <tbody id="file-list"><!-- INJECT --></tbody>
            </table>
            <br>
            <button class="btn btn-sec" onclick="location.href='/exit'">REBOOT DEVICE</button>
        </div>

        <!-- LIVE MONITOR -->
        <div id="v-monitor" style="display:none">
            <h2>LIVE SNIFFER</h2>
            <div id="mon-conn">
                <p style="color:orange">Connecting to WebSocket...</p>
            </div>
            <div id="mon-ui" style="display:none">
                <div class="row">
                    <div class="card"><h3>PACKETS</h3><div class="val" id="v-pkts">0</div></div>
                    <div class="card"><h3>SIZE</h3><div class="val" id="v-size">0B</div></div>
                </div>
                <div class="row">
                    <div class="card"><h3>EAPOL</h3><div class="val" id="v-eapol" style="color:yellow">0</div></div>
                    <div class="card"><h3>DEAUTH</h3><div class="val" id="v-deauth" style="color:#555">OFF</div></div>
                </div>
                <div style="margin-bottom:10px">
                    <span class="status-dot" id="m1"></span>M1
                    <span class="status-dot" id="m2"></span>M2
                    <span class="status-dot" id="m3"></span>M3
                    <span class="status-dot" id="m4"></span>M4
                </div>
                <div id="log">Waiting for logs...</div>
                <div class="row">
                    <button class="btn btn-dan" onclick="toggleDeauth()">TOGGLE DEAUTH ATTACK</button>
                    <button class="btn btn-sec" onclick="stopMon()">STOP MONITOR & SAVE</button>
                </div>
            </div>
        </div>
    </div>

    <script>
        var ws = null;
        function show(id) {
            document.querySelectorAll('[id^="v-"]').forEach(e => e.style.display='none');
            document.querySelectorAll('[id^="t-"]').forEach(e => e.classList.remove('active'));
            document.getElementById('v-'+id).style.display='block';
            document.getElementById('t-'+id).classList.add('active');
            if(id === 'monitor') startWS();
        }

        function startWS() {
            if(ws) return;
            ws = new WebSocket('ws://' + location.hostname + ':81');
            ws.onopen = function() {
                document.getElementById('mon-conn').style.display='none';
                document.getElementById('mon-ui').style.display='block';
                log("Connected to ESP32.");
            };
            ws.onmessage = function(e) {
                try {
                    var d = JSON.parse(e.data);
                    document.getElementById('v-pkts').innerText = d.pkts;
                    document.getElementById('v-size').innerText = d.size;
                    document.getElementById('v-eapol').innerText = d.eapol;
                    var da = document.getElementById('v-deauth');
                    da.innerText = d.deauth ? "ON" : "OFF";
                    da.style.color = d.deauth ? "red" : "#555";

                    // Handshake visual
                    if(d.hs) {
                        for(let i=0; i<4; i++) {
                            let el = document.getElementById('m'+(i+1));
                            if(d.hs[i]) el.classList.add('active');
                            else el.classList.remove('active');
                        }
                    }
                } catch(err) {
                    // Maybe text log
                    log(e.data);
                }
            };
            ws.onclose = function() {
                document.getElementById('mon-conn').style.display='block';
                document.getElementById('mon-conn').innerHTML = "<p style='color:red'>Connection Lost. Reconnecting...</p>";
                ws = null;
                setTimeout(startWS, 2000);
            };
        }

        function log(msg) {
            var l = document.getElementById('log');
            l.innerHTML += "<div>> " + msg + "</div>";
            l.scrollTop = l.scrollHeight;
        }

        function toggleDeauth() { fetch('/deauth'); }
        function stopMon() { fetch('/stop').then(()=>location.reload()); }
    </script>
</body>
</html>
)rawliteral";

#endif
