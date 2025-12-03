// ==================== WEBSOCKET ====================
var gateway = `ws://${window.location.hostname}/ws`;
var websocket;
let gaugeTemp = null;
let gaugeHumi = null;
let randomGaugeTimer = null;
let liveTelemetryEnabled = false;
let relayList = [];
let deleteTarget = null;

window.addEventListener('load', onLoad);

function onLoad(event) {
    initWebSocket();
    initGauges();
    renderRelayStatus();
}

function onOpen(event) {
    console.log('Connection opened');
}

function onClose(event) {
    console.log('Connection closed');
    setTimeout(initWebSocket, 2000);
}

function initWebSocket() {
    console.log('Trying to open a WebSocket connection…');
    websocket = new WebSocket(gateway);
    websocket.onopen = onOpen;
    websocket.onclose = onClose;
    websocket.onmessage = onMessage;
}

function Send_Data(data) {
    if (websocket && websocket.readyState === WebSocket.OPEN) {
        websocket.send(data);
        console.log("📤 Gửi:", data);
    } else {
        console.warn("⚠️ WebSocket chưa sẵn sàng!");
        alert("⚠️ WebSocket chưa kết nối!");
    }
}

function onMessage(event) {
    console.log("📩 Nhận:", event.data);
    try {
        var data = JSON.parse(event.data);
        handleSocketPayload(data);
    } catch (e) {
        console.warn("Không phải JSON hợp lệ:", event.data);
    }
}

function handleSocketPayload(payload) {
    if (!payload || typeof payload !== "object") return;

    if (payload.page === "telemetry" && payload.value) {
        const temperature = Number(payload.value.temperature);
        const humidity = Number(payload.value.humidity);

        if (Number.isFinite(temperature) && Number.isFinite(humidity)) {
            applyLiveTelemetry(temperature, humidity);
        }
    }

    if (payload.mode === "random" && liveTelemetryEnabled) {
        liveTelemetryEnabled = false;
        startRandomGaugeUpdates();
}
}

function initGauges() {
    gaugeTemp = new JustGage({
        id: "gauge_temp",
        value: 26,
        min: -10,
        max: 50,
        donut: true,
        pointer: false,
        gaugeWidthScale: 0.25,
        gaugeColor: "transparent",
        levelColorsGradient: true,
        levelColors: ["#00BCD4", "#4CAF50", "#FFC107", "#F44336"]
    });

    gaugeHumi = new JustGage({
        id: "gauge_humi",
        value: 60,
        min: 0,
        max: 100,
        donut: true,
        pointer: false,
        gaugeWidthScale: 0.25,
        gaugeColor: "transparent",
        levelColorsGradient: true,
        levelColors: ["#42A5F5", "#00BCD4", "#0288D1"]
    });

    startRandomGaugeUpdates();
}

function startRandomGaugeUpdates() {
    if (randomGaugeTimer) return;
    randomGaugeTimer = setInterval(() => {
        if (liveTelemetryEnabled || !gaugeTemp || !gaugeHumi) return;
        gaugeTemp.refresh(Math.floor(Math.random() * 15) + 20);
        gaugeHumi.refresh(Math.floor(Math.random() * 40) + 40);
    }, 3000);
}

function stopRandomGaugeUpdates() {
    if (randomGaugeTimer) {
        clearInterval(randomGaugeTimer);
        randomGaugeTimer = null;
    }
}

function clamp(value, min, max) {
    if (!Number.isFinite(value)) return min;
    return Math.min(Math.max(value, min), max);
}

function applyLiveTelemetry(temperature, humidity) {
    if (!gaugeTemp || !gaugeHumi) return;

    if (!liveTelemetryEnabled) {
        liveTelemetryEnabled = true;
        stopRandomGaugeUpdates();
    }

    const safeTemp = clamp(temperature, -10, 50);
    const safeHumi = clamp(humidity, 0, 100);

    gaugeTemp.refresh(safeTemp);
    gaugeHumi.refresh(safeHumi);
}


// ==================== UI NAVIGATION ====================
function showSection(id, event) {
    document.querySelectorAll('.section').forEach(sec => sec.style.display = 'none');
    document.getElementById(id).style.display = id === 'settings' ? 'flex' : 'block';
    document.querySelectorAll('.nav-item').forEach(i => i.classList.remove('active'));
    event.currentTarget.classList.add('active');
}

// ==================== DEVICE FUNCTIONS ====================
function openAddRelayDialog() {
    document.getElementById('addRelayDialog').style.display = 'flex';
}
function closeAddRelayDialog() {
    document.getElementById('addRelayDialog').style.display = 'none';
}
function saveRelay() {
    const name = document.getElementById('relayName').value.trim();
    const gpio = document.getElementById('relayGPIO').value.trim();
    if (!name || !gpio) return alert("⚠️ Please fill all fields!");
    relayList.push({ id: Date.now(), name, gpio, state: false });
    renderRelays();
    closeAddRelayDialog();
}
function renderRelays() {
    const container = document.getElementById('relayContainer');
    container.innerHTML = "";
    relayList.forEach(r => {
        const card = document.createElement('div');
        card.className = 'device-card';
        card.innerHTML = `
      <i class="fa-solid fa-bolt device-icon"></i>
      <h3>${r.name}</h3>
      <p>GPIO: ${r.gpio}</p>
      <button class="toggle-btn ${r.state ? 'on' : ''}" onclick="toggleRelay(${r.id})">
        ${r.state ? 'ON' : 'OFF'}
      </button>
      <i class="fa-solid fa-trash delete-icon" onclick="showDeleteDialog(${r.id})"></i>
    `;
        container.appendChild(card);
    });
    renderRelayStatus();
}

function renderRelayStatus() {
    const container = document.getElementById('relayStatusContainer');
    if (!container) return;

    if (relayList.length === 0) {
        container.innerHTML = '<p class="relay-state-empty">Chưa có relay nào. Thêm relay ở tab Thiết bị để theo dõi.</p>';
        return;
    }

    container.innerHTML = "";
    relayList.forEach(relay => {
        const isOn = relay.state;
        const card = document.createElement('div');
        card.className = 'relay-status-card';
        card.innerHTML = `
            <h3>${relay.name}</h3>
            <p class="relay-gpio">GPIO: ${relay.gpio}</p>
            <div class="relay-led-indicator ${isOn ? 'on' : 'off'}"></div>
            <div class="relay-state-text">${isOn ? 'ON' : 'OFF'}</div>
        `;
        container.appendChild(card);
    });
}
function toggleRelay(id) {
    const relay = relayList.find(r => r.id === id);
    if (relay) {
        relay.state = !relay.state;
        const relayJSON = JSON.stringify({
            page: "device",
            value: {
                name: relay.name,
                status: relay.state ? "ON" : "OFF",
                gpio: relay.gpio
            }
        });
        Send_Data(relayJSON);
        renderRelays();
    }
}
function showDeleteDialog(id) {
    deleteTarget = id;
    document.getElementById('confirmDeleteDialog').style.display = 'flex';
}
function closeConfirmDelete() {
    document.getElementById('confirmDeleteDialog').style.display = 'none';
}
function confirmDelete() {
    relayList = relayList.filter(r => r.id !== deleteTarget);
    renderRelays();
    closeConfirmDelete();
}


// ==================== SETTINGS FORM (BỔ SUNG) ====================
document.getElementById("settingsForm").addEventListener("submit", function (e) {
    e.preventDefault();

    const ssid = document.getElementById("ssid").value.trim();
    const password = document.getElementById("password").value.trim();
    const token = document.getElementById("token").value.trim();
    const server = document.getElementById("server").value.trim();
    const port = document.getElementById("port").value.trim();

    const settingsJSON = JSON.stringify({
        page: "setting",
        value: {
            ssid: ssid,
            password: password,
            token: token,
            server: server,
            port: port
        }
    });

    Send_Data(settingsJSON);
    alert("✅ Cấu hình đã được gửi đến thiết bị!");
});
