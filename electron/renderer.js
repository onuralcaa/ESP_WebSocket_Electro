let ws;
const statusBadge = document.getElementById('statusBadge');
const logEl = document.getElementById('log');
const connectBtn = document.getElementById('connectBtn');
const disconnectBtn = document.getElementById('disconnectBtn');
const urlInput = document.getElementById('wsUrl');

function nowTime() {
  const d = new Date();
  return d.toLocaleTimeString();
}

function log(msg, type='incoming') {
  const div = document.createElement('div');
  div.className = 'entry ' + (type||'');
  const time = document.createElement('span');
  time.className = 'time';
  time.textContent = nowTime();
  const txt = document.createElement('span');
  txt.textContent = msg;
  div.appendChild(time);
  div.appendChild(txt);
  logEl.appendChild(div);
  logEl.scrollTop = logEl.scrollHeight;
}

function setConnected(isConnected) {
  if (isConnected) {
    statusBadge.textContent = 'Bağlı';
    statusBadge.className = 'badge on';
    connectBtn.style.display = 'none';
    disconnectBtn.style.display = 'inline-block';
    urlInput.disabled = true;
  } else {
    statusBadge.textContent = 'Kapalı';
    statusBadge.className = 'badge off';
    connectBtn.style.display = 'inline-block';
    disconnectBtn.style.display = 'none';
    urlInput.disabled = false;
  }
}

connectBtn.addEventListener('click', () => {
  const url = urlInput.value.trim();
  if (!url) return;
  ws = new WebSocket(url);

  ws.onopen = () => {
    setConnected(true);
    log('WebSocket açıldı: ' + url, 'outgoing');
  };

  ws.onmessage = (evt) => {
    // categorize message
    const data = evt.data;
    let t = 'incoming';
    if (typeof data === 'string' && data.indexOf('ACK') !== -1) t = 'ack';
    if (typeof data === 'string' && data.trim().startsWith('{')) t = 'json';
    log('<- ' + data, t);
  };

  ws.onclose = () => {
    setConnected(false);
    log('WebSocket kapandı', 'outgoing');
  };

  ws.onerror = (e) => {
    log('Hata: ' + (e && e.message? e.message : 'unknown'), 'outgoing');
  };
});

disconnectBtn.addEventListener('click', () => {
  if (ws) ws.close();
});

function sendCmd(cmd) {
  if (!ws || ws.readyState !== WebSocket.OPEN) { log('Önce bağlanın', 'outgoing'); return; }
  ws.send(cmd);
  log('-> ' + cmd, 'outgoing');
}

document.getElementById('takeoff').addEventListener('click', () => sendCmd('TAKEOFF'));
document.getElementById('holdAlt').addEventListener('click', () => sendCmd('HOLD_ALT'));
document.getElementById('land').addEventListener('click', () => sendCmd('LAND'));

