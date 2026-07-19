const LETTERS = [
  "ESKISTAFÜNF",
  "ZEHNZWANZIG",
  "DREIVIERTEL",
  "VORWIFINACH",
  "HALBAELFÜNF",
  "EINSXAMZWEI",
  "DREIAUJVIER",
  "SECHSNLACHT",
  "SIEBENZWÖLF",
  "ZEHNEUNKUHR"
];

const DEMO_CONFIG = {
  dayBrightness: 80,
  nightBrightness: 20,
  nightStartHour: 22,
  nightEndHour: 6,
  wordColor: "#ffe1c8",
  dialect: 0,
  transitionMs: 700,
  maxCurrentMa: 2500,
  ntpEnabled: true,
  startupAnimation: true,
  hourlyEffect: false,
  setupApTimeoutSeconds: 300,
  hostname: "wortuhr",
  wifiSsid: "",
  timezone: "CET-1CEST,M3.5.0/2,M10.5.0/3",
  hourlyEffectId: "heart"
};

const DEMO_ICONS = [
  { id: "heart", label: "Herz" },
  { id: "runner", label: "Laufendes Männchen" },
  { id: "smile", label: "Smiley" },
  { id: "sun", label: "Sonne" },
  { id: "moon", label: "Mond" },
  { id: "hourglass", label: "Sanduhr" },
  { id: "bell", label: "Glocke" },
  { id: "startup", label: "Startsequenz" }
];

const GLYPHS = {
  heart: "♥",
  runner: "➜",
  smile: "☺",
  sun: "☀",
  moon: "☾",
  hourglass: "⌛",
  bell: "♢",
  startup: "✦"
};

let config = { ...DEMO_CONFIG };
let icons = [...DEMO_ICONS];
let apiAvailable = true;
let editorFrames = [emptyFrame()];
let currentEditorFrame = 0;
let pointerDrawing = false;
let pointerValue = true;
let toastTimer;

const $ = id => document.getElementById(id);

function emptyFrame() {
  return Array.from({ length: 10 }, () => "00000000000");
}

function demoStatus() {
  const now = new Date();
  const pad = value => String(value).padStart(2, "0");
  return {
    time: `${pad(now.getDate())}.${pad(now.getMonth() + 1)}.${now.getFullYear()} ${pad(now.getHours())}:${pad(now.getMinutes())}:${pad(now.getSeconds())}`,
    rtcAvailable: true,
    ntpSynced: true,
    temperatureC: 21.4,
    freeHeap: 184320,
    network: { stationConnected: false, setupPortalActive: true, setupClients: 0, ip: "192.168.4.1", ssid: "", rssi: 0, hostname: "wortuhr", state: "Kein Heimnetz konfiguriert", attempts: 0 },
    display: {
      brightness: 80,
      scene: "Uhr",
      timerRemainingSeconds: 0,
      matrix: ["11011101111", "00000000000", "00000000000", "00000001111", "00000001111", "00000000000", "00000000000", "00000000000", "00000000000", "00000000000"]
    }
  };
}

async function api(path, options = {}) {
  const request = { ...options, headers: { ...(options.headers || {}) } };
  if (request.body && !(request.body instanceof FormData)) {
    request.headers["Content-Type"] = "application/json";
    if (typeof request.body !== "string") request.body = JSON.stringify(request.body);
  }
  const response = await fetch(path, request);
  const payload = await response.json().catch(() => ({}));
  if (!response.ok || payload.ok === false) throw new Error(payload.error || `HTTP ${response.status}`);
  return payload;
}

function toast(message, isError = false) {
  const element = $("toast");
  element.textContent = message;
  element.classList.toggle("error", isError);
  element.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => element.classList.remove("show"), 3300);
}

function createClockMatrix() {
  const matrix = $("clockMatrix");
  matrix.replaceChildren();
  LETTERS.forEach((row, y) => {
    [...row].forEach((letter, x) => {
      const cell = document.createElement("span");
      cell.className = "clock-cell";
      cell.textContent = letter;
      cell.dataset.x = x;
      cell.dataset.y = y;
      matrix.appendChild(cell);
    });
  });
  const dots = $("minuteDots");
  dots.replaceChildren();
  for (let index = 0; index < 4; index += 1) {
    const dot = document.createElement("span");
    dot.className = "minute-dot";
    dots.appendChild(dot);
  }
}

function paintClock(rows, timeText, scene) {
  document.querySelectorAll(".clock-cell").forEach(cell => {
    const row = rows?.[Number(cell.dataset.y)] || "00000000000";
    cell.classList.toggle("active", row[Number(cell.dataset.x)] === "1");
  });
  const minuteMatch = timeText?.match(/\s\d{2}:(\d{2}):/);
  const minuteDots = scene === "Uhr" && minuteMatch ? Number(minuteMatch[1]) % 5 : 0;
  document.querySelectorAll(".minute-dot").forEach((dot, index) => dot.classList.toggle("active", index < minuteDots));
}

function updateStatus(status) {
  $("currentTime").textContent = status.time || "Wortuhr";
  $("systemTime").textContent = status.time || "Keine Daten";
  $("sceneName").textContent = status.display?.scene || "Uhr";
  $("brightnessBadge").textContent = `${status.display?.brightness ?? 0} %`;
  $("rtcState").textContent = status.rtcAvailable ? "Bereit" : "Nicht erkannt";
  $("ntpState").textContent = status.ntpSynced ? "Synchron" : "Wartet";
  $("temperatureState").textContent = status.temperatureC == null ? "Keine Daten" : `${Number(status.temperatureC).toFixed(1)} °C`;
  $("heapState").textContent = status.freeHeap == null ? "Keine Daten" : `${Math.round(status.freeHeap / 1024)} KB`;
  $("ipAddress").textContent = status.network?.ip || "";
  $("wifiDiagnosticState").textContent = status.network?.state || "Keine Statusdaten";
  const attempts = status.network?.attempts ?? 0;
  $("wifiDiagnosticDetails").textContent = status.network?.stationConnected
    ? `${status.network.ssid}, ${status.network.rssi} dBm, ${status.network.ip}`
    : `SSID: ${status.network?.ssid || "nicht gesetzt"}. Verbindungsversuche: ${attempts}`;

  const dot = $("connectionDot");
  dot.className = "status-dot";
  if (!apiAvailable) {
    $("connectionText").textContent = "Vorschaumodus";
  } else if (status.network?.stationConnected) {
    dot.classList.add("online");
    $("connectionText").textContent = "Im Heimnetz";
  } else if (status.network?.setupPortalActive) {
    dot.classList.add("setup");
    $("connectionText").textContent = "Setup aktiv";
  } else {
    $("connectionText").textContent = "Offline";
  }

  const remaining = status.display?.timerRemainingSeconds || 0;
  if (remaining > 0) {
    const minutes = Math.floor(remaining / 60);
    const seconds = remaining % 60;
    $("timerState").textContent = `${minutes}:${String(seconds).padStart(2, "0")}`;
  } else {
    $("timerState").textContent = "Bereit";
  }
  paintClock(status.display?.matrix, status.time, status.display?.scene);
}

function bindNavigation() {
  document.querySelectorAll("[data-view]").forEach(button => {
    button.addEventListener("click", () => openView(button.dataset.view));
  });
  document.querySelectorAll("[data-view-link]").forEach(link => {
    link.addEventListener("click", event => {
      event.preventDefault();
      openView(link.dataset.viewLink);
    });
  });
}

function openView(name) {
  document.querySelectorAll(".view").forEach(view => view.classList.toggle("active", view.id === `view-${name}`));
  document.querySelectorAll(".nav-item").forEach(item => item.classList.toggle("active", item.dataset.view === name));
  history.replaceState(null, "", `#${name}`);
  window.scrollTo({ top: 0, behavior: "smooth" });
}

function numberValue(id) {
  return Number($(id).value);
}

function fillConfigForms() {
  $("wordColor").value = config.wordColor;
  $("effectColor").value = config.wordColor;
  $("dayBrightness").value = config.dayBrightness;
  $("nightBrightness").value = config.nightBrightness;
  $("dayBrightnessOutput").textContent = `${config.dayBrightness} %`;
  $("nightBrightnessOutput").textContent = `${config.nightBrightness} %`;
  $("nightStartHour").value = config.nightStartHour;
  $("nightEndHour").value = config.nightEndHour;
  $("dialect").value = config.dialect;
  $("transitionMs").value = config.transitionMs;
  $("transitionOutput").textContent = `${config.transitionMs} ms`;
  $("maxCurrentMa").value = config.maxCurrentMa;
  $("startupAnimation").checked = config.startupAnimation;
  $("wifiSsid").value = config.wifiSsid || "";
  $("hostname").value = config.hostname;
  $("setupApTimeoutSeconds").value = config.setupApTimeoutSeconds;
  $("timezone").value = config.timezone;
  $("ntpEnabled").checked = config.ntpEnabled;
  $("hourlyEffect").checked = config.hourlyEffect;
  $("hourlyEffectId").value = config.hourlyEffectId;
}

async function saveConfig(payload, successMessage) {
  if (!apiAvailable) {
    config = { ...config, ...payload };
    fillConfigForms();
    toast("Im Vorschaumodus lokal übernommen");
    return;
  }
  try {
    const response = await api("/api/config", { method: "POST", body: payload });
    config = { ...config, ...payload };
    toast(response.restartScheduled ? `${successMessage}. Die Wortuhr startet neu.` : successMessage);
  } catch (error) {
    toast(error.message, true);
  }
}

function bindSettings() {
  ["dayBrightness", "nightBrightness"].forEach(id => {
    $(id).addEventListener("input", () => $(`${id}Output`).textContent = `${$(id).value} %`);
  });
  $("transitionMs").addEventListener("input", () => $("transitionOutput").textContent = `${$("transitionMs").value} ms`);

  $("appearanceForm").addEventListener("submit", event => {
    event.preventDefault();
    saveConfig({
      wordColor: $("wordColor").value,
      dayBrightness: numberValue("dayBrightness"),
      nightBrightness: numberValue("nightBrightness"),
      nightStartHour: numberValue("nightStartHour"),
      nightEndHour: numberValue("nightEndHour"),
      dialect: numberValue("dialect"),
      transitionMs: numberValue("transitionMs"),
      maxCurrentMa: numberValue("maxCurrentMa"),
      startupAnimation: $("startupAnimation").checked
    }, "Anzeige gespeichert");
  });

  $("networkForm").addEventListener("submit", event => {
    event.preventDefault();
    saveConfig({
      wifiSsid: $("wifiSsid").value.trim(),
      wifiPassword: $("wifiPassword").value,
      hostname: $("hostname").value.trim(),
      setupApPassword: $("setupApPassword").value,
      setupApTimeoutSeconds: numberValue("setupApTimeoutSeconds"),
      timezone: $("timezone").value,
      ntpEnabled: $("ntpEnabled").checked,
      forgetWifi: $("forgetWifi").checked
    }, "Netzwerk gespeichert");
  });

  $("saveSystemSettingsButton").addEventListener("click", () => {
    saveConfig({ hourlyEffect: $("hourlyEffect").checked, hourlyEffectId: $("hourlyEffectId").value }, "Zeitoptionen gespeichert");
  });
}

function renderEffectGallery() {
  const gallery = $("effectGallery");
  gallery.replaceChildren();
  const hourlySelect = $("hourlyEffectId");
  hourlySelect.replaceChildren();

  icons.forEach(icon => {
    const tile = document.createElement("button");
    tile.className = "effect-tile";
    tile.type = "button";
    const glyph = document.createElement("span");
    glyph.className = "effect-glyph";
    glyph.textContent = GLYPHS[icon.id] || "✦";
    const label = document.createElement("strong");
    label.textContent = icon.label;
    const hint = document.createElement("small");
    hint.textContent = "Jetzt abspielen";
    tile.append(glyph, label, hint);
    tile.addEventListener("click", () => playEffect(icon.id));
    gallery.appendChild(tile);

    if (icon.id !== "startup") {
      const option = document.createElement("option");
      option.value = icon.id;
      option.textContent = icon.label;
      hourlySelect.appendChild(option);
    }
  });
  hourlySelect.value = config.hourlyEffectId;
}

async function playEffect(id) {
  if (!apiAvailable) {
    toast("Effekte benötigen die Verbindung zur Wortuhr");
    return;
  }
  try {
    await api("/api/display/icon", { method: "POST", body: { id, color: $("effectColor").value, speedMs: numberValue("effectSpeed"), loops: numberValue("effectLoops") } });
    toast("Piktogramm gestartet");
  } catch (error) {
    toast(error.message, true);
  }
}

function bindQuickControls() {
  $("showClockButton").addEventListener("click", async () => {
    if (!apiAvailable) return toast("Bereits in der Vorschau");
    try {
      await api("/api/display/clock", { method: "POST", body: {} });
      toast("Uhrzeit wird angezeigt");
    } catch (error) { toast(error.message, true); }
  });

  $("startTimerButton").addEventListener("click", async () => {
    const seconds = numberValue("timerMinutes") * 60 + numberValue("timerSeconds");
    if (seconds <= 0) return toast("Bitte eine Laufzeit eingeben", true);
    if (!apiAvailable) return toast("Timer benötigt die Verbindung zur Wortuhr");
    try {
      await api("/api/timer", { method: "POST", body: { seconds, color: $("effectColor").value } });
      toast("Timer gestartet");
    } catch (error) { toast(error.message, true); }
  });

  $("stopTimerButton").addEventListener("click", async () => {
    if (!apiAvailable) return;
    try {
      await api("/api/timer", { method: "POST", body: { seconds: 0 } });
      toast("Timer gestoppt");
    } catch (error) { toast(error.message, true); }
  });
}

function renderEditor() {
  const tabs = $("frameTabs");
  tabs.replaceChildren();
  editorFrames.forEach((frame, index) => {
    const button = document.createElement("button");
    button.type = "button";
    button.className = `frame-tab${index === currentEditorFrame ? " active" : ""}`;
    button.textContent = index + 1;
    button.addEventListener("click", () => {
      currentEditorFrame = index;
      renderEditor();
    });
    tabs.appendChild(button);
  });

  const editor = $("pixelEditor");
  editor.style.setProperty("--custom-color", $("customColor").value);
  editor.replaceChildren();
  LETTERS.forEach((row, y) => {
    [...row].forEach((letter, x) => {
      const pixel = document.createElement("button");
      pixel.type = "button";
      pixel.className = "editor-pixel";
      pixel.textContent = letter;
      pixel.classList.toggle("active", editorFrames[currentEditorFrame][y][x] === "1");
      pixel.addEventListener("pointerdown", event => {
        event.preventDefault();
        pointerDrawing = true;
        pointerValue = editorFrames[currentEditorFrame][y][x] !== "1";
        setEditorPixel(x, y, pointerValue);
      });
      pixel.addEventListener("pointerenter", () => {
        if (pointerDrawing) setEditorPixel(x, y, pointerValue);
      });
      editor.appendChild(pixel);
    });
  });
}

function setEditorPixel(x, y, active) {
  const row = editorFrames[currentEditorFrame][y].split("");
  row[x] = active ? "1" : "0";
  editorFrames[currentEditorFrame][y] = row.join("");
  const pixel = $("pixelEditor").children[y * 11 + x];
  pixel?.classList.toggle("active", active);
}

function bindEditor() {
  window.addEventListener("pointerup", () => pointerDrawing = false);
  $("customColor").addEventListener("input", renderEditor);
  $("addFrameButton").addEventListener("click", () => {
    if (editorFrames.length >= 8) return toast("Höchstens acht Bilder sind möglich", true);
    editorFrames.splice(currentEditorFrame + 1, 0, [...editorFrames[currentEditorFrame]]);
    currentEditorFrame += 1;
    renderEditor();
  });
  $("deleteFrameButton").addEventListener("click", () => {
    if (editorFrames.length === 1) return toast("Mindestens ein Bild wird benötigt", true);
    editorFrames.splice(currentEditorFrame, 1);
    currentEditorFrame = Math.max(0, currentEditorFrame - 1);
    renderEditor();
  });
  $("clearFrameButton").addEventListener("click", () => {
    editorFrames[currentEditorFrame] = emptyFrame();
    renderEditor();
  });
  $("saveCustomButton").addEventListener("click", () => submitCustom(true));
  $("previewCustomButton").addEventListener("click", () => submitCustom(false));
}

async function submitCustom(save) {
  if (!apiAvailable) return toast("Die Vorschau benötigt die Verbindung zur Wortuhr");
  try {
    await api("/api/display/custom", { method: "POST", body: {
      name: $("customName").value.trim() || "Eigenes Symbol",
      color: $("customColor").value,
      frameDurationMs: numberValue("customSpeed"),
      loops: numberValue("customLoops"),
      frames: editorFrames,
      save
    } });
    toast(save ? "Animation gespeichert und gestartet" : "Vorschau gestartet");
  } catch (error) { toast(error.message, true); }
}

async function loadCustomAnimation() {
  if (!apiAvailable) return renderEditor();
  try {
    const custom = await api("/api/display/custom");
    editorFrames = custom.frames?.length ? custom.frames : [emptyFrame()];
    $("customName").value = custom.name || "Eigenes Symbol";
    $("customColor").value = custom.color || "#ff4f81";
    $("customSpeed").value = custom.frameDurationMs || 400;
    $("customLoops").value = custom.loops || 3;
  } catch (_) {
    editorFrames = [emptyFrame()];
  }
  renderEditor();
}

function bindSystem() {
  $("setBrowserTimeButton").addEventListener("click", async () => {
    if (!apiAvailable) return toast("Die Zeit kann nur an der Wortuhr gesetzt werden");
    const now = new Date();
    try {
      await api("/api/time", { method: "POST", body: { year: now.getFullYear(), month: now.getMonth() + 1, day: now.getDate(), hour: now.getHours(), minute: now.getMinutes(), second: now.getSeconds() } });
      toast("Browserzeit übernommen");
    } catch (error) { toast(error.message, true); }
  });

  $("firmwareFile").addEventListener("change", () => {
    $("firmwareFileName").textContent = $("firmwareFile").files[0]?.name || "Keine Datei ausgewählt";
  });

  $("uploadFirmwareButton").addEventListener("click", async () => {
    const file = $("firmwareFile").files[0];
    if (!file) return toast("Bitte eine Firmwaredatei auswählen", true);
    const body = new FormData();
    body.append("firmware", file);
    try {
      await api("/api/system/firmware", { method: "POST", body });
      toast("Firmware übertragen. Die Wortuhr startet neu.");
    } catch (error) { toast(error.message, true); }
  });

  $("restartButton").addEventListener("click", async () => {
    if (!apiAvailable) return;
    try {
      await api("/api/system/restart", { method: "POST", body: {} });
      toast("Die Wortuhr startet neu");
    } catch (error) { toast(error.message, true); }
  });

  $("exportConfigButton").addEventListener("click", async () => {
    try {
      const exported = apiAvailable ? await api("/api/config/export") : config;
      const blob = new Blob([JSON.stringify(exported, null, 2)], { type: "application/json" });
      const link = document.createElement("a");
      link.href = URL.createObjectURL(blob);
      link.download = "wortuhr-konfiguration.json";
      link.click();
      URL.revokeObjectURL(link.href);
    } catch (error) { toast(error.message, true); }
  });

  $("importConfigFile").addEventListener("change", async event => {
    const file = event.target.files[0];
    if (!file) return;
    try {
      const imported = JSON.parse(await file.text());
      await saveConfig(imported, "Konfiguration importiert");
    } catch (error) { toast(`Import fehlgeschlagen: ${error.message}`, true); }
    event.target.value = "";
  });
}

async function pollStatus() {
  if (!apiAvailable) {
    updateStatus(demoStatus());
    return;
  }
  try {
    updateStatus(await api("/api/status"));
  } catch (_) {
    $("connectionText").textContent = "Verbindung unterbrochen";
    $("connectionDot").className = "status-dot";
  }
}

async function initialize() {
  createClockMatrix();
  bindNavigation();
  bindSettings();
  bindQuickControls();
  bindEditor();
  bindSystem();

  try {
    const [loadedConfig, loadedIcons, status] = await Promise.all([
      api("/api/config"),
      api("/api/icons"),
      api("/api/status")
    ]);
    config = loadedConfig;
    icons = loadedIcons.icons;
    updateStatus(status);
  } catch (_) {
    apiAvailable = false;
    config = { ...DEMO_CONFIG };
    icons = [...DEMO_ICONS];
    updateStatus(demoStatus());
  }

  fillConfigForms();
  renderEffectGallery();
  await loadCustomAnimation();
  const initialView = location.hash.slice(1);
  if (["dashboard", "appearance", "effects", "editor", "network", "system"].includes(initialView)) openView(initialView);
  setInterval(pollStatus, 1000);
}

initialize();
