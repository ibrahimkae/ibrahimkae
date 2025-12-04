#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>EAPOL MANAGER</title>
    <style>
        :root {
            --bg-color: #0d0d0d;
            --text-color: #00ffcc;
            --accent-color: #ff00ff;
            --panel-bg: #1a1a1a;
            --border-color: #333;
        }
        body {
            font-family: 'Courier New', monospace;
            background-color: var(--bg-color);
            color: var(--text-color);
            margin: 0;
            padding: 20px;
            display: flex;
            flex-direction: column;
            align-items: center;
        }
        h2 {
            text-transform: uppercase;
            letter-spacing: 2px;
            border-bottom: 2px solid var(--accent-color);
            padding-bottom: 10px;
            margin-bottom: 20px;
            text-shadow: 0 0 10px var(--accent-color);
        }
        .container {
            width: 100%;
            max-width: 800px;
            background: var(--panel-bg);
            border: 1px solid var(--border-color);
            padding: 20px;
            border-radius: 5px;
            box-shadow: 0 0 20px rgba(0, 255, 204, 0.1);
        }
        .stats {
            display: flex;
            justify-content: space-between;
            margin-bottom: 20px;
            font-size: 0.9em;
            color: #888;
        }
        table {
            width: 100%;
            border-collapse: collapse;
            margin-bottom: 20px;
        }
        th, td {
            text-align: left;
            padding: 12px;
            border-bottom: 1px solid var(--border-color);
        }
        th {
            color: var(--accent-color);
            text-transform: uppercase;
            font-size: 0.8em;
        }
        tr:hover {
            background-color: #222;
        }
        .btn {
            display: inline-block;
            padding: 6px 12px;
            margin: 2px;
            text-decoration: none;
            color: #000;
            border-radius: 3px;
            font-size: 0.8em;
            font-weight: bold;
            cursor: pointer;
            border: none;
            transition: 0.2s;
        }
        .btn-dl { background-color: #00ffcc; box-shadow: 0 0 5px #00ffcc; }
        .btn-dl:hover { background-color: #fff; }
        .btn-ren { background-color: #ffcc00; }
        .btn-del { background-color: #ff0055; color: white; }
        .btn-sys { background-color: #333; color: #fff; width: 100%; padding: 15px; margin-top: 10px; border: 1px solid #555; }
        .btn-sys:hover { background-color: #444; border-color: #fff; }

        @media (max-width: 600px) {
            .btn { display: block; text-align: center; margin-bottom: 5px; }
            th, td { font-size: 0.8em; padding: 8px; }
        }
    </style>
    <script>
        function renameFile(oldName) {
            let newName = prompt('New Filename:', oldName);
            if (newName && newName !== '' && newName !== oldName) {
                window.location = '/rename?old=' + encodeURIComponent(oldName) + '&new=' + encodeURIComponent(newName);
            }
        }
        function deleteFile(fileName) {
            if (confirm('Are you sure you want to delete ' + fileName + '?')) {
                window.location = '/delete?file=' + encodeURIComponent(fileName);
            }
        }
    </script>
</head>
<body>
    <div class="container">
        <h2>Capture Storage</h2>
        <div class="stats">
            <span id="storage-info">Loading storage info...</span>
        </div>
        <table>
            <thead>
                <tr>
                    <th>Filename</th>
                    <th>Size</th>
                    <th>Actions</th>
                </tr>
            </thead>
            <tbody id="file-list">
                <!-- Files will be injected here -->
            </tbody>
        </table>
        <a href='/exit' class='btn btn-sys'>EXIT WEB MODE (REBOOT)</a>
    </div>
</body>
</html>
)rawliteral";

#endif
