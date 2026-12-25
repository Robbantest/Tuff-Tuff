import { createWasmEngine } from "./bridge.js?v=tuff4";

const canvas = document.getElementById("game-canvas");
const elSystemOverlay = document.getElementById("system-overlay");
const elMenuHome = document.getElementById("menu-home-view");
const elMenuPlay = document.getElementById("menu-play-view");
const elMenuTracks = document.getElementById("menu-tracks-view");
const elMenuSettings = document.getElementById("menu-settings-view");
const elMenuInfo = document.getElementById("menu-info-view");
const elIcoSoundOn = document.getElementById("ico-menu-sound-on");
const elIcoSoundOff = document.getElementById("ico-menu-sound-off");
const btnSetGi = document.getElementById("btn-set-gi");
const btnSetSound = document.getElementById("btn-set-sound");
const btnGi = document.getElementById("btn-gi");
const elTopbar = document.getElementById("topbar");
const elSysPill = document.getElementById("sys-pill");
const elPartsDrawer = document.getElementById("parts-drawer");
const elPartSearch = document.getElementById("part-search");
const elCategoryTabs = document.getElementById("category-tabs");
const elPartsGrid = document.getElementById("parts-grid");
const elBuildStatus = document.getElementById("build-status");
const elBuildStatusText = document.getElementById("build-status-text");
const elSelectBanner = document.getElementById("select-loco-banner");
const elHoverLoco = document.getElementById("hover-loco-name");
const elDriveHud = document.getElementById("drive-hud");
const elJunctionHud = document.getElementById("junction-hud");
const elJunctionTitle = document.getElementById("junction-title");
const elJunctionLockBadge = document.getElementById("junction-lock-badge");
const elJunctionArrows = document.getElementById("junction-arrows");
const elJunctionBar = document.getElementById("junction-bar");
const elJunctionHint = document.getElementById("junction-hint");
const elHudLocoName = document.getElementById("hud-loco-name");
const elHudSpeed = document.getElementById("hud-speed");
const elHudThrottle = document.getElementById("hud-throttle");
const elToast = document.getElementById("toast");
const btnDelete = document.getElementById("btn-delete");
const btnConnect = document.getElementById("btn-connect");
const btnMute = document.getElementById("btn-mute");

const PREFS_KEY = "tufftuff_prefs_v1";
const prefs = { quality: 2, gi: true, muted: false };
try {
  const raw = localStorage.getItem(PREFS_KEY);
  if (raw) {
    const parsed = JSON.parse(raw);
    if (parsed.quality === 0 || parsed.quality === 1 || parsed.quality === 2) prefs.quality = parsed.quality;
    if (typeof parsed.gi === "boolean") prefs.gi = parsed.gi;
    if (typeof parsed.muted === "boolean") prefs.muted = parsed.muted;
  }
} catch {}
function savePrefs() {
  try { localStorage.setItem(PREFS_KEY, JSON.stringify(prefs)); } catch {}
}

let engine = null;
let catalog = { system: 0, categories: [], parts: [] };
let activeCategory = -1; // -1 = Alla
let selectedPartId = 0;
let lastHudState = -1;
let lastTool = -1;
let lastHoverLoco = null;
let lastBuildText = "";
let lastLocoName = null;
let lastSpeed = null;
let lastThrottlePct = -1;
let lastJuncValid = null;
let lastJuncKey = "";
let lastJuncLocked = null;
let lastJuncProgress = -1;
let toastTimer = null;

function showMenuView(which) {
  elMenuHome.classList.toggle("hidden", which !== "home");
  elMenuPlay.classList.toggle("hidden", which !== "play");
  elMenuTracks.classList.toggle("hidden", which !== "tracks");
  elMenuSettings.classList.toggle("hidden", which !== "settings");
  elMenuInfo.classList.toggle("hidden", which !== "info");
}

function showToast(msg) {
  elToast.textContent = msg;
  elToast.classList.remove("hidden");
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => elToast.classList.add("hidden"), 2200);
}

// Crisp mini SVG glyphs per part category/tags (resilient to enum additions!)
function partIconSvg(part) {
  const c = part.accent || "#60a5fa";
  const t = (part.tags || "").toLowerCase();
  if (t.includes("flex")) {
    return `<svg width="38" height="28" viewBox="0 0 38 28"><path d="M4 21 C14 21, 14 7, 24 7 L34 7" stroke="${c}" stroke-width="4" fill="none" stroke-linecap="round"/><circle cx="5" cy="21" r="2.6" fill="#fde047"/><circle cx="33" cy="7" r="2.6" fill="#fde047"/></svg>`;
  }
  if (t.includes("backe") || t.includes("ramp")) {
    const hasPier = !t.includes("utan");
    return `<svg width="38" height="28" viewBox="0 0 38 28"><path d="M4 22 Q18 22 22 14 Q26 7 34 7" stroke="${c}" stroke-width="3.6" fill="none" stroke-linecap="round"/>${hasPier ? `<rect x="27" y="9" width="5" height="15" rx="1" fill="#64748b"/><rect x="25" y="22" width="9" height="3" rx="0.5" fill="#475569"/>` : `<path d="M27 11 L33 11" stroke="${c}" stroke-width="1.6" stroke-dasharray="2 2"/>`}</svg>`;
  }
  if (t.includes("viadukt") || t.includes("högbro")) {
    return `<svg width="38" height="28" viewBox="0 0 38 28"><rect x="3" y="8" width="32" height="4" rx="1" fill="${c}"/><rect x="6" y="12" width="5" height="12" fill="#64748b"/><rect x="27" y="12" width="5" height="12" fill="#64748b"/><path d="M12 24 V17 Q19 11 26 17 V24" stroke="#94a3b8" stroke-width="1.5" fill="none"/></svg>`;
  }
  switch (part.cat) {
    case 0: // Spår
      if (t.includes("växel")) {
        return `<svg width="34" height="28" viewBox="0 0 34 28"><path d="M4 24 Q17 22 17 4 M17 24 Q17 16 29 6" stroke="${c}" stroke-width="3.5" fill="none" stroke-linecap="round"/></svg>`;
      }
      if (t.includes("korsning")) {
        return `<svg width="34" height="28" viewBox="0 0 34 28"><path d="M5 14 H29 M17 3 V25" stroke="${c}" stroke-width="3.5" stroke-linecap="round"/></svg>`;
      }
      if (t.includes("stoppbock") || t.includes("stoppkloss")) {
        return `<svg width="34" height="28" viewBox="0 0 34 28"><path d="M4 18 H24" stroke="#94a3b8" stroke-width="3.5"/><rect x="23" y="8" width="6" height="14" rx="1" fill="${c}"/></svg>`;
      }
      if (t.includes("kurva") || t.includes("högkurva")) {
        return `<svg width="34" height="28" viewBox="0 0 34 28"><path d="M6 24 Q8 8 28 6" stroke="${c}" stroke-width="4" fill="none" stroke-linecap="round"/></svg>`;
      }
      return `<svg width="34" height="28" viewBox="0 0 34 28"><path d="M3 14 H31" stroke="${c}" stroke-width="4" stroke-linecap="round"/><path d="M9 9 V19 M17 9 V19 M25 9 V19" stroke="#cbd5e1" stroke-width="2"/></svg>`;
    case 1: // Lok
      return `<svg width="42" height="28" viewBox="0 0 42 28"><rect x="4" y="10" width="32" height="11" rx="3" fill="${c}"/><rect x="8" y="4" width="12" height="8" rx="1" fill="${c}"/><rect x="28" y="5" width="4" height="6" fill="#fbbf24"/><circle cx="11" cy="22" r="3.5" fill="#1e293b"/><circle cx="21" cy="22" r="3.5" fill="#1e293b"/><circle cx="31" cy="22" r="3.5" fill="#1e293b"/></svg>`;
    case 2: // Vagnar
      return `<svg width="40" height="28" viewBox="0 0 40 28"><rect x="4" y="8" width="32" height="12" rx="2" fill="${c}"/><rect x="8" y="11" width="6" height="5" fill="#dbeafe" opacity="0.6"/><rect x="17" y="11" width="6" height="5" fill="#dbeafe" opacity="0.6"/><rect x="26" y="11" width="6" height="5" fill="#dbeafe" opacity="0.6"/><circle cx="11" cy="22" r="3" fill="#0f172a"/><circle cx="29" cy="22" r="3" fill="#0f172a"/></svg>`;
    case 3: // Stationer & Kranar
      if (t.includes("kran")) {
        return `<svg width="34" height="28" viewBox="0 0 34 28"><rect x="14" y="6" width="5" height="20" fill="${c}"/><rect x="6" y="6" width="24" height="4" fill="${c}"/><line x1="25" y1="10" x2="25" y2="20" stroke="#e2e8f0" stroke-width="1.5"/><rect x="21" y="19" width="8" height="5" fill="#dc2626"/></svg>`;
      }
      if (t.includes("kyrka")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><rect x="12" y="13" width="20" height="12" fill="#f1f5f9"/><polygon points="10,13 22,6 34,13" fill="#b91c1c"/><rect x="6" y="6" width="8" height="19" fill="#e2e8f0"/><polygon points="5,6 10,2 15,6" fill="#b91c1c"/><line x1="10" y1="0.5" x2="10" y2="4" stroke="#facc15" stroke-width="1.4"/><line x1="8.2" y1="1.9" x2="11.8" y2="1.9" stroke="#facc15" stroke-width="1.4"/></svg>`;
      }
      if (t.includes("ställverk")) {
        return `<svg width="36" height="28" viewBox="0 0 36 28"><rect x="12" y="13" width="12" height="13" fill="#e2e8f0"/><rect x="8" y="6" width="20" height="8" rx="1" fill="${c}"/><rect x="10" y="8" width="16" height="4" fill="#fef08a"/><rect x="6" y="4" width="24" height="2.5" fill="#334155"/></svg>`;
      }
      if (t.includes("villa")) {
        return `<svg width="36" height="28" viewBox="0 0 36 28"><polygon points="4,14 18,4 32,14" fill="#b91c1c"/><rect x="7" y="14" width="22" height="11" fill="${c}"/><rect x="11" y="17" width="4" height="4" fill="#fef08a"/><rect x="21" y="17" width="4" height="4" fill="#fef08a"/><rect x="16" y="18" width="4" height="7" fill="#78350f"/></svg>`;
      }
      if (t.includes("kiosk")) {
        return `<svg width="36" height="28" viewBox="0 0 36 28"><rect x="8" y="10" width="20" height="15" fill="#f5f0e1"/><polygon points="5,11 18,5 31,11" fill="#475569"/><rect x="7" y="11" width="22" height="3.5" fill="${c}"/><rect x="10" y="11" width="3" height="3.5" fill="#fff"/><rect x="16" y="11" width="3" height="3.5" fill="#fff"/><rect x="22" y="11" width="3" height="3.5" fill="#fff"/><rect x="12" y="16" width="12" height="5" fill="#fef08a"/></svg>`;
      }
      if (t.includes("lada")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><polygon points="3,13 19,4 35,13" fill="#b91c1c"/><rect x="6" y="13" width="26" height="12" fill="${c}"/><rect x="14" y="16" width="10" height="9" fill="#f8fafc"/><line x1="19" y1="16" x2="19" y2="25" stroke="${c}" stroke-width="1.2"/></svg>`;
      }
      if (t.includes("radhus")) {
        return `<svg width="40" height="28" viewBox="0 0 40 28"><polygon points="3,12 20,4 37,12" fill="#b91c1c"/><rect x="5" y="12" width="15" height="13" fill="#fef3c7"/><rect x="20" y="12" width="15" height="13" fill="#fed7aa"/><rect x="9" y="16" width="4" height="5" fill="#1e3a54"/><rect x="27" y="16" width="4" height="5" fill="#1e3a54"/><rect x="12" y="4" width="3" height="5" fill="#64748b"/><rect x="25" y="4" width="3" height="5" fill="#64748b"/></svg>`;
      }
      if (t.includes("tunnelbana") || t.includes("banhall")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><path d="M4 24 V14 Q19 2 34 14 V24 Z" fill="${c}"/><rect x="13" y="13" width="12" height="11" rx="1" fill="#dc2626"/><line x1="19" y1="13" x2="19" y2="24" stroke="#f8fafc" stroke-width="1.2"/><circle cx="19" cy="8.5" r="3" fill="#f8fafc"/><text x="19" y="10.2" text-anchor="middle" font-size="4.8" font-weight="700" fill="#1e293b">M</text></svg>`;
      }
      if (t.includes("perrong")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><polygon points="4,13 19,4 34,13" fill="${c}"/><rect x="6" y="13" width="26" height="9" fill="#e2e8f0"/><rect x="3" y="21" width="32" height="4" fill="#94a3b8"/></svg>`;
      }
      return `<svg width="36" height="28" viewBox="0 0 36 28"><polygon points="4,14 18,4 32,14" fill="${c}"/><rect x="7" y="14" width="22" height="11" fill="#e2e8f0"/><rect x="15" y="17" width="6" height="8" fill="#475569"/></svg>`;
    case 4: // Tunnlar & Broar
      if (t.includes("rörtunnel") || t.includes("tegelvalv")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><rect x="4" y="10" width="30" height="14" rx="7" fill="${c}"/><ellipse cx="11" cy="17" rx="5.5" ry="7" fill="#475569"/><ellipse cx="11" cy="17" rx="3.8" ry="5" fill="#0f172a"/><circle cx="23" cy="11.5" r="2.6" fill="#0f172a"/></svg>`;
      }
      return `<svg width="38" height="28" viewBox="0 0 38 28"><path d="M3 24 V10 Q19 2 35 10 V24 Z" fill="${c}"/><path d="M11 24 V15 Q19 10 27 15 V24 Z" fill="#0f172a"/></svg>`;
    case 5: // Skyltar & Ljus
      if (t.includes("kontaktledning") || t.includes("elstolpe")) {
        return `<svg width="36" height="28" viewBox="0 0 36 28"><rect x="8" y="4" width="3" height="22" fill="${c}"/><line x1="11" y1="8" x2="29" y2="8" stroke="${c}" stroke-width="2.2"/><line x1="11" y1="15" x2="26" y2="8" stroke="#94a3b8" stroke-width="1.4"/><line x1="19" y1="5" x2="34" y2="5" stroke="#cbd5e1" stroke-width="1.1"/></svg>`;
      }
      return `<svg width="30" height="28" viewBox="0 0 30 28"><rect x="13.5" y="12" width="3" height="14" fill="#94a3b8"/><circle cx="15" cy="9" r="6" fill="${c}"/></svg>`;
    default: // Omgivning
      if (t.includes("lastbåt") || t.includes("pråm")) {
        return `<svg width="40" height="28" viewBox="0 0 40 28"><path d="M3 16 H37 L32 24 H8 Z" fill="${c}"/><rect x="7" y="10" width="9" height="6" rx="1" fill="#dc2626"/><rect x="17" y="10" width="9" height="6" rx="1" fill="#ef4444"/><rect x="27" y="7" width="6" height="9" rx="1" fill="#f8fafc"/><rect x="29" y="9" width="3" height="3" fill="#1e3a54"/></svg>`;
      }
      if (t.includes("trädjur") || t.includes("savann") || t.includes("kor")) {
        return `<svg width="40" height="28" viewBox="0 0 40 28"><rect x="5" y="12" width="11" height="8" rx="3" fill="#9ca3af"/><rect x="5" y="18" width="3" height="6" fill="#9ca3af"/><rect x="13" y="18" width="3" height="6" fill="#9ca3af"/><circle cx="7" cy="12" r="3.2" fill="#9ca3af"/><rect x="20" y="13" width="9" height="6" rx="2" fill="#f8fafc"/><line x1="22" y1="13" x2="22" y2="19" stroke="#1e293b" stroke-width="1.4"/><line x1="25" y1="13" x2="25" y2="19" stroke="#1e293b" stroke-width="1.4"/><rect x="31" y="14" width="3" height="10" fill="#a16207"/><ellipse cx="32.5" cy="11" rx="6" ry="3.8" fill="#16a34a"/></svg>`;
      }
      if (t.includes("höstträd")) {
        return `<svg width="34" height="28" viewBox="0 0 34 28"><rect x="15" y="16" width="4" height="10" fill="#78350f"/><circle cx="17" cy="11" r="6" fill="${c}"/><circle cx="12" cy="13" r="4.5" fill="#ea580c"/><circle cx="22" cy="13" r="4.5" fill="#f59e0b"/></svg>`;
      }
      if (t.includes("figurer") || t.includes("passagerare")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><circle cx="9" cy="9" r="2.6" fill="#fed7aa"/><rect x="6.5" y="12" width="5" height="11" rx="1.5" fill="#2563eb"/><circle cx="19" cy="8" r="2.6" fill="#fed7aa"/><rect x="16.5" y="11" width="5" height="12" rx="1.5" fill="#dc2626"/><circle cx="29" cy="9.5" r="2.6" fill="#fed7aa"/><rect x="26.5" y="12.5" width="5" height="10.5" rx="1.5" fill="#eab308"/></svg>`;
      }
      if (t.includes("buss")) {
        return `<svg width="40" height="28" viewBox="0 0 40 28"><rect x="3" y="8" width="34" height="13" rx="2" fill="#f1f5f9"/><rect x="3" y="14" width="34" height="7" rx="1" fill="${c}"/><rect x="6" y="10" width="26" height="4.5" fill="#1e3a54"/><circle cx="10" cy="22" r="3" fill="#0f172a"/><circle cx="30" cy="22" r="3" fill="#0f172a"/></svg>`;
      }
      if (t.includes("lastbil")) {
        return `<svg width="40" height="28" viewBox="0 0 40 28"><rect x="3" y="7" width="21" height="13" rx="1" fill="#cbd5e1"/><rect x="24" y="11" width="12" height="9" rx="1.5" fill="${c}"/><rect x="28" y="12.5" width="6" height="4" fill="#1e3a54"/><circle cx="10" cy="21.5" r="3" fill="#0f172a"/><circle cx="30" cy="21.5" r="3" fill="#0f172a"/></svg>`;
      }
      if (t.includes("volvo") || t.includes("bil")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><rect x="4" y="13" width="30" height="8" rx="2" fill="${c}"/><rect x="8" y="8" width="18" height="6" rx="1" fill="${c}"/><circle cx="11" cy="22" r="3" fill="#0f172a"/><circle cx="27" cy="22" r="3" fill="#0f172a"/></svg>`;
      }
      if (t.includes("asfaltsväg") || t.includes("väg")) {
        if (t.includes("torg") || t.includes("plan")) {
          return `<svg width="36" height="28" viewBox="0 0 36 28"><rect x="4" y="4" width="28" height="20" rx="2" fill="${c}" stroke="#9ca3af" stroke-width="2"/></svg>`;
        }
        return `<svg width="36" height="28" viewBox="0 0 36 28"><rect x="3" y="6" width="30" height="16" fill="${c}"/><line x1="3" y1="8" x2="33" y2="8" stroke="#f1f5f9" stroke-width="1.3"/><line x1="3" y1="20" x2="33" y2="20" stroke="#f1f5f9" stroke-width="1.3"/><line x1="7" y1="14" x2="14" y2="14" stroke="#f1f5f9" stroke-width="1.5"/><line x1="21" y1="14" x2="29" y2="14" stroke="#f1f5f9" stroke-width="1.5"/></svg>`;
      }
      if (t.includes("häck")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><rect x="4" y="13" width="30" height="10" rx="3" fill="${c}"/><circle cx="11" cy="13" r="5" fill="#4d7c0f"/><circle cx="19" cy="12" r="5.5" fill="${c}"/><circle cx="27" cy="13" r="5" fill="#4d7c0f"/></svg>`;
      }
      if (t.includes("staket")) {
        return `<svg width="38" height="28" viewBox="0 0 38 28"><rect x="5" y="12" width="28" height="2.5" fill="${c}"/><rect x="5" y="18" width="28" height="2.5" fill="${c}"/><rect x="7" y="8" width="3" height="15" fill="#78350f"/><rect x="17.5" y="8" width="3" height="15" fill="#78350f"/><rect x="28" y="8" width="3" height="15" fill="#78350f"/></svg>`;
      }
      return `<svg width="30" height="28" viewBox="0 0 30 28"><rect x="13" y="18" width="4" height="8" fill="#78350f"/><polygon points="15,3 6,19 24,19" fill="${c}"/></svg>`;
  }
}

// Crisp directional SVG arrow for junction overlay
function arrowSvg(type) {
  switch (type) {
    case "left":
      return `<svg viewBox="0 0 36 36" fill="none" stroke="currentColor" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"><path d="M22 30 V16 Q22 10 14 10 H8"/><path d="M14 4 L7 10 L14 16"/></svg>`;
    case "right":
      return `<svg viewBox="0 0 36 36" fill="none" stroke="currentColor" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"><path d="M14 30 V16 Q14 10 22 10 H28"/><path d="M22 4 L29 10 L22 16"/></svg>`;
    case "diagLeft":
      return `<svg viewBox="0 0 36 36" fill="none" stroke="currentColor" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"><path d="M24 30 L10 9"/><path d="M8 17 L9 8 L18 10"/></svg>`;
    case "diagRight":
      return `<svg viewBox="0 0 36 36" fill="none" stroke="currentColor" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"><path d="M12 30 L26 9"/><path d="M18 10 L27 8 L28 17"/></svg>`;
    default: // straight
      return `<svg viewBox="0 0 36 36" fill="none" stroke="currentColor" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"><path d="M18 30 V6"/><path d="M11 13 L18 5 L25 13"/></svg>`;
  }
}

function getJunctionArrowTypes(kind) {
  switch (kind) {
    case 1: return ["left", "straight"];             // SW_LEFT
    case 2: return ["straight", "right"];            // SW_RIGHT
    case 3: return ["diagLeft", "diagRight"];        // SW_Y
    case 4: return ["left", "straight", "right"];    // SW_THREE_WAY
    default: return ["straight"];
  }
}

function junctionKindName(kind) {
  switch (kind) {
    case 1: return "Växel vänster";
    case 2: return "Växel höger";
    case 3: return "Y-växel";
    case 4: return "Trevägsväxel";
    default: return "Korsning";
  }
}

function refreshCatalog() {
  const ptr = engine.exports.game_get_catalog_ptr();
  const len = engine.exports.game_get_catalog_len();
  catalog = JSON.parse(engine.readString(ptr, len));

  elSysPill.textContent = catalog.system === 0 ? "Märklin" : "Brio";
  elSysPill.classList.toggle("brio", catalog.system === 1);

  // Build category tabs starting with "Alla"
  elCategoryTabs.innerHTML = "";
  const tabs = [{ id: -1, label: "Alla" }, ...catalog.categories];
  for (const t of tabs) {
    const b = document.createElement("button");
    b.type = "button";
    b.className = "tab-btn" + (activeCategory === t.id ? " active" : "");
    b.textContent = t.label;
    b.addEventListener("click", () => {
      activeCategory = t.id;
      for (const child of elCategoryTabs.children) child.classList.remove("active");
      b.classList.add("active");
      renderPartsGrid();
    });
    elCategoryTabs.appendChild(b);
  }
  renderPartsGrid();
}

function renderPartsGrid() {
  const q = elPartSearch.value.trim().toLowerCase();
  const filtered = catalog.parts.filter((p) => {
    if (activeCategory !== -1 && p.cat !== activeCategory) return false;
    if (!q) return true;
    const hay = `${p.name} ${p.catLabel} ${p.desc} ${p.tags}`.toLowerCase();
    return hay.includes(q);
  });

  elPartsGrid.innerHTML = "";
  if (filtered.length === 0) {
    const empty = document.createElement("div");
    empty.className = "empty-msg";
    empty.textContent = `Inga delar matchade "${elPartSearch.value}"`;
    elPartsGrid.appendChild(empty);
    return;
  }

  for (const p of filtered) {
    const btn = document.createElement("button");
    btn.type = "button";
    btn.className = "part-card" + (p.id === selectedPartId ? " selected" : "");
    btn.innerHTML = `
      <div class="part-thumb" style="background: ${p.accent}26; border: 1px solid ${p.accent}55;">
        ${partIconSvg(p)}
      </div>
      <div class="part-name">${p.name}</div>
      <div class="part-cat">${p.catLabel}</div>
    `;
    btn.title = p.desc;
    btn.addEventListener("click", () => {
      selectedPartId = p.id;
      engine.exports.game_set_selected_part(p.id);
      const isFlex = (p.tags || "").toLowerCase().includes("flex");
      btnDelete.classList.remove("active");
      if (btnConnect) btnConnect.classList.toggle("active", isFlex);
      for (const el of elPartsGrid.children) el.classList.remove("selected");
      btn.classList.add("selected");
      const msg = isFlex
        ? "Koppla ihop: Klicka på första öppna rälsänden (C = avbryt)"
        : `Vald del: ${p.name} — Klicka på banan för att placera (← / → = rotera)`;
      lastBuildText = msg;
      elBuildStatusText.textContent = msg;
    });
    elPartsGrid.appendChild(btn);
  }
}

function syncResize() {
  const maxDpr = prefs.quality === 0 ? 1.0 : (prefs.quality === 1 ? 1.5 : 2.0);
  const dpr = Math.min(window.devicePixelRatio || 1, maxDpr);
  const w = Math.max(1, Math.floor(window.innerWidth * dpr));
  const h = Math.max(1, Math.floor(window.innerHeight * dpr));
  if (canvas.width !== w || canvas.height !== h) {
    canvas.width = w;
    canvas.height = h;
    if (engine) engine.exports.game_resize(w, h);
  }
}

function syncPrefsUI() {
  // Quality buttons
  const segs = document.querySelectorAll(".seg-btn[data-quality]");
  for (const s of segs) {
    s.classList.toggle("active", Number(s.dataset.quality) === prefs.quality);
  }
  // GI buttons (topbar + settings)
  if (btnGi) {
    btnGi.textContent = prefs.gi ? "GI: På" : "GI: Av";
    btnGi.classList.toggle("active", prefs.gi);
  }
  if (btnSetGi) {
    btnSetGi.textContent = prefs.gi ? "På" : "Av";
    btnSetGi.classList.toggle("on", prefs.gi);
  }
  // Sound buttons (topbar + settings + bottom-left corner)
  btnMute.textContent = prefs.muted ? "Ljud: Av" : "Ljud: På";
  if (btnSetSound) {
    btnSetSound.textContent = prefs.muted ? "Av" : "På";
    btnSetSound.classList.toggle("on", !prefs.muted);
  }
  if (elIcoSoundOn && elIcoSoundOff) {
    elIcoSoundOn.classList.toggle("hidden", prefs.muted);
    elIcoSoundOff.classList.toggle("hidden", !prefs.muted);
  }
}

function applyQuality(q) {
  prefs.quality = q;
  savePrefs();
  if (engine) engine.exports.game_set_quality(q);
  syncResize();
  syncPrefsUI();
}

function toggleGi(silent = false) {
  prefs.gi = !prefs.gi;
  savePrefs();
  if (engine) engine.exports.game_set_gi(prefs.gi ? 1 : 0);
  syncPrefsUI();
  if (!silent) showToast(prefs.gi ? "Global Illumination på" : "Global Illumination av");
}

function toggleMute() {
  prefs.muted = !prefs.muted;
  savePrefs();
  if (engine) engine.setMuted(prefs.muted);
  syncPrefsUI();
}

function mapKeyCode(e) {
  switch (e.code) {
    case "ArrowUp": return 0;
    case "ArrowDown": return 1;
    case "ArrowLeft": return 2;
    case "ArrowRight": return 3;
    case "KeyW": return 4;
    case "KeyS": return 5;
    case "KeyA": return 6;
    case "KeyD": return 7;
    case "Space": return 8;
    case "KeyR": return 9;
    case "KeyF": return 10;
    case "Escape": return 11;
    case "Delete":
    case "Backspace": return 12;
    case "KeyC": return 13;
    default: return -1;
  }
}

function updateHud() {
  const ptr = engine.exports.game_get_hud_ptr();
  const len = engine.exports.game_get_hud_len();
  let hud;
  try {
    hud = JSON.parse(engine.readString(ptr, len));
  } catch {
    return;
  }

  const st = hud.state;
  if (st !== lastHudState) {
    lastHudState = st;
    elSystemOverlay.classList.toggle("hidden", st !== 0);
    if (st === 0) showMenuView("home");
    elTopbar.classList.toggle("hidden", st !== 1);
    elBuildStatus.classList.toggle("hidden", st !== 1);
    if (st !== 1) elPartsDrawer.classList.add("hidden");
    elSelectBanner.classList.toggle("hidden", st !== 2);
    elDriveHud.classList.toggle("hidden", st !== 3 && st !== 4);
    canvas.style.cursor = st === 2 ? "pointer" : (st === 1 ? "crosshair" : "default");
  }

  if (hud.tool !== lastTool) {
    lastTool = hud.tool;
    btnDelete.classList.toggle("active", hud.tool === 1);
    if (btnConnect) btnConnect.classList.toggle("active", hud.tool === 2);
  }

  if (st === 2) {
    const hl = hud.hoverLoco || "";
    if (hl !== lastHoverLoco) {
      lastHoverLoco = hl;
      if (hl) {
        elHoverLoco.textContent = hl;
        elHoverLoco.classList.remove("hidden");
      } else {
        elHoverLoco.classList.add("hidden");
      }
    }
  }

  if (st === 1) {
    let txt = "";
    if (hud.tool === 0) {
      const curPart = catalog.parts.find((p) => p.id === selectedPartId);
      const pname = curPart ? curPart.name : "del";
      txt = hud.snapped
        ? `Snappad! ${pname} — Klicka för att fästa (← / → = byt vinkel/ände)`
        : `Vald del: ${pname} — Klicka för att placera (← / → = rotera)`;
    } else if (hud.tool === 1) {
      txt = "Ta bort-läge aktivt — Klicka på en del för att radera den (Esc = avbryt)";
    } else if (hud.tool === 2) {
      if (hud.connectStep === 1) {
        txt = "Koppla ihop (1/2): Klicka på första öppna rälsänden (blå/grön pil)";
      } else {
        txt = hud.connectReady
          ? "Koppla ihop (2/2): Klicka för att fästa flexrälsen mellan ändarna!"
          : "Koppla ihop (2/2): Peka på en annan öppen rälsände (Esc = välj om)";
      }
    }
    if (txt && txt !== lastBuildText) {
      lastBuildText = txt;
      elBuildStatusText.textContent = txt;
    }
  }

  if (st === 3 || st === 4) {
    const ln = hud.locoName || "Lok";
    if (ln !== lastLocoName) {
      lastLocoName = ln;
      elHudLocoName.textContent = ln;
    }
    const spd = Math.round(hud.speedKmh || 0);
    if (spd !== lastSpeed) {
      lastSpeed = spd;
      elHudSpeed.textContent = spd;
    }
    const pct = Math.round(Math.min(100, Math.max(0, Math.abs(hud.throttle || 0) * 100)));
    if (pct !== lastThrottlePct) {
      lastThrottlePct = pct;
      elHudThrottle.style.width = `${pct}%`;
    }

    const j = hud.junc;
    const jValid = !!(j && j.valid);
    if (jValid !== lastJuncValid) {
      lastJuncValid = jValid;
      elJunctionHud.classList.toggle("hidden", !jValid);
    }
    if (jValid) {
      const locked = !!j.locked;
      if (locked !== lastJuncLocked) {
        lastJuncLocked = locked;
        elJunctionHud.classList.toggle("locked", locked);
        elJunctionLockBadge.classList.toggle("hidden", !locked);
        elJunctionHint.textContent = locked ? "För nära — spårväxel låst!" : "← / → Växla spårriktning";
      }
      const jKey = `${j.kind}:${j.active}`;
      if (jKey !== lastJuncKey) {
        lastJuncKey = jKey;
        elJunctionTitle.textContent = junctionKindName(j.kind);
        const types = getJunctionArrowTypes(j.kind);
        elJunctionArrows.innerHTML = types.map((tp, idx) =>
          `<div class="j-arrow${idx === j.active ? " active" : ""}">${arrowSvg(tp)}</div>`
        ).join("");
      }
      const progress = Math.round(Math.min(100, Math.max(0, (1 - j.dist / j.maxDist) * 100)));
      if (progress !== lastJuncProgress) {
        lastJuncProgress = progress;
        elJunctionBar.style.width = `${progress}%`;
      }
    } else {
      lastJuncKey = "";
      lastJuncLocked = null;
      lastJuncProgress = -1;
    }
  }
}

async function main() {
  try {
    engine = await createWasmEngine(canvas, "./game.wasm");
  } catch (err) {
    document.body.innerHTML = `<div style="padding:40px;color:#fff;font-family:sans-serif">
      <h2>Kunde inte starta Tuff-Tuff</h2><p>${err.message}</p></div>`;
    return;
  }

  try {
    syncResize();
    engine.exports.game_init(canvas.width, canvas.height);
    engine.exports.game_set_quality(prefs.quality);
    engine.exports.game_set_gi(prefs.gi ? 1 : 0);
    engine.setMuted(prefs.muted);
    syncPrefsUI();
    refreshCatalog();
  } catch (err) {
    console.error("Tuff-Tuff init error:", err);
    document.body.innerHTML = `<div style="padding:40px;color:#fff;font-family:sans-serif;background:#0a0e17;white-space:pre-wrap">
      <h2>Fel vid start av Tuff-Tuff</h2><p>${err?.message || err}</p></div>`;
    return;
  }

  window.addEventListener("resize", syncResize);

  function startWithSystem(sysId, loadEmpty = false) {
    engine.unlockAudio();
    if (loadEmpty) {
      engine.exports.game_clear_layout();
    } else {
      engine.exports.game_load_demo();
    }
    engine.exports.game_select_system(sysId);
    refreshCatalog();
    elPartsDrawer.classList.remove("hidden");
  }

  // Main menu navigation buttons
  document.getElementById("btn-menu-play").addEventListener("click", () => {
    engine.unlockAudio();
    showMenuView("play");
  });
  document.getElementById("btn-menu-tracks").addEventListener("click", () => {
    engine.unlockAudio();
    showMenuView("tracks");
  });
  document.getElementById("btn-menu-settings").addEventListener("click", () => {
    engine.unlockAudio();
    syncPrefsUI();
    showMenuView("settings");
  });
  document.getElementById("btn-menu-exit").addEventListener("click", () => {
    engine.unlockAudio();
    showToast("Stäng fliken för att avsluta Tuff-Tuff!");
  });
  document.getElementById("btn-menu-info").addEventListener("click", () => {
    engine.unlockAudio();
    const isOpen = !elMenuInfo.classList.contains("hidden");
    showMenuView(isOpen ? "home" : "info");
  });
  document.getElementById("btn-menu-mute").addEventListener("click", () => {
    toggleMute();
  });
  document.getElementById("btn-play-back").addEventListener("click", () => showMenuView("home"));
  document.getElementById("btn-tracks-back").addEventListener("click", () => showMenuView("home"));
  document.getElementById("btn-settings-back").addEventListener("click", () => showMenuView("home"));
  document.getElementById("btn-info-back").addEventListener("click", () => showMenuView("home"));

  // System selector buttons (inside SPELA sub-view)
  document.getElementById("btn-pick-marklin").addEventListener("click", () => {
    engine.unlockAudio();
    engine.exports.game_select_system(0);
    refreshCatalog();
    elPartsDrawer.classList.remove("hidden");
  });
  document.getElementById("btn-pick-brio").addEventListener("click", () => {
    engine.unlockAudio();
    engine.exports.game_select_system(1);
    refreshCatalog();
    elPartsDrawer.classList.remove("hidden");
  });

  // Track preset buttons (inside BANOR sub-view)
  document.getElementById("btn-track-demo-m").addEventListener("click", () => startWithSystem(0, false));
  document.getElementById("btn-track-demo-b").addEventListener("click", () => startWithSystem(1, false));
  document.getElementById("btn-track-empty-m").addEventListener("click", () => startWithSystem(0, true));
  document.getElementById("btn-track-empty-b").addEventListener("click", () => startWithSystem(1, true));

  // Settings controls
  for (const s of document.querySelectorAll(".seg-btn[data-quality]")) {
    s.addEventListener("click", () => {
      engine.unlockAudio();
      applyQuality(Number(s.dataset.quality));
      showToast(`Grafik: ${s.textContent}`);
    });
  }
  btnSetGi.addEventListener("click", () => { engine.unlockAudio(); toggleGi(false); });
  btnSetSound.addEventListener("click", () => { toggleMute(); });

  // Topbar actions
  document.getElementById("btn-main-menu").addEventListener("click", () => {
    engine.unlockAudio();
    elPartsDrawer.classList.add("hidden");
    engine.exports.game_return_to_menu();
  });
  document.getElementById("btn-parts").addEventListener("click", () => {
    engine.unlockAudio();
    elPartsDrawer.classList.toggle("hidden");
  });
  document.getElementById("btn-close-drawer").addEventListener("click", () => {
    elPartsDrawer.classList.add("hidden");
  });
  elPartSearch.addEventListener("input", renderPartsGrid);

  document.getElementById("btn-rotate-left").addEventListener("click", () => {
    engine.unlockAudio();
    engine.exports.game_rotate_left();
  });
  document.getElementById("btn-rotate-right").addEventListener("click", () => {
    engine.unlockAudio();
    engine.exports.game_rotate_right();
  });
  document.getElementById("btn-flip").addEventListener("click", () => {
    engine.unlockAudio();
    engine.exports.game_flip_preview();
  });
  if (btnConnect) {
    btnConnect.addEventListener("click", () => {
      engine.unlockAudio();
      const isConn = btnConnect.classList.contains("active");
      engine.exports.game_set_tool(isConn ? 0 : 2);
    });
  }
  btnDelete.addEventListener("click", () => {
    engine.unlockAudio();
    const isDel = btnDelete.classList.contains("active");
    engine.exports.game_set_tool(isDel ? 0 : 1);
    elBuildStatusText.textContent = isDel
      ? "Klicka på banan för att placera vald del (← / → = rotera)"
      : "Ta bort-läge aktivt — Klicka på en del för att radera den";
  });
  document.getElementById("btn-undo").addEventListener("click", () => {
    engine.unlockAudio();
    engine.exports.game_undo();
  });
  document.getElementById("btn-demo").addEventListener("click", () => {
    engine.unlockAudio();
    engine.exports.game_load_demo();
    showToast("Demobana laddad!");
  });
  document.getElementById("btn-clear").addEventListener("click", () => {
    engine.unlockAudio();
    engine.exports.game_clear_layout();
    showToast("Banan rensad");
  });
  document.getElementById("btn-system").addEventListener("click", () => {
    engine.unlockAudio();
    const nextSys = catalog.system === 0 ? 1 : 0;
    engine.exports.game_select_system(nextSys);
    refreshCatalog();
    showToast(nextSys === 0 ? "Bytte till Märklin" : "Bytte till Brio");
  });
  if (btnGi) {
    btnGi.addEventListener("click", () => { engine.unlockAudio(); toggleGi(false); });
  }
  btnMute.addEventListener("click", () => { toggleMute(); });
  document.getElementById("btn-drive").addEventListener("click", () => {
    engine.unlockAudio();
    const count = engine.exports.game_enter_drive_mode();
    if (count === 0) {
      showToast("Placera minst ett lok på banan först!");
    } else {
      elPartsDrawer.classList.add("hidden");
    }
  });
  document.getElementById("btn-cancel-select").addEventListener("click", () => {
    engine.exports.game_exit_drive_mode();
  });
  document.getElementById("btn-switch-loco").addEventListener("click", () => {
    engine.exports.game_switch_loco_mode();
  });
  document.getElementById("btn-exit-drive").addEventListener("click", () => {
    engine.exports.game_exit_drive_mode();
  });

  // Canvas pointer events
  const norm = (e) => {
    const r = canvas.getBoundingClientRect();
    return [(e.clientX - r.left) / Math.max(1, r.width), (e.clientY - r.top) / Math.max(1, r.height)];
  };
  canvas.addEventListener("contextmenu", (e) => e.preventDefault());
  canvas.addEventListener("pointermove", (e) => {
    const [nx, ny] = norm(e);
    engine.exports.game_mouse_move(nx, ny);
  });
  canvas.addEventListener("pointerdown", (e) => {
    engine.unlockAudio();
    const [nx, ny] = norm(e);
    canvas.setPointerCapture(e.pointerId);
    engine.exports.game_mouse_down(nx, ny, e.button, e.shiftKey ? 1 : 0);
  });
  canvas.addEventListener("pointerup", (e) => {
    const [nx, ny] = norm(e);
    engine.exports.game_mouse_up(nx, ny, e.button);
  });
  canvas.addEventListener("wheel", (e) => {
    e.preventDefault();
    engine.exports.game_wheel(e.deltaY);
  }, { passive: false });

  // Keyboard events (skip when typing inside the parts search input!)
  window.addEventListener("keydown", (e) => {
    if (document.activeElement === elPartSearch && e.code !== "Escape") return;
    if (document.activeElement === elPartSearch && e.code === "Escape") {
      elPartSearch.blur();
      return;
    }
    const kc = mapKeyCode(e);
    if (kc !== -1) {
      if (kc <= 3 || kc === 8) e.preventDefault();
      engine.unlockAudio();
      engine.exports.game_key_event(kc, 1);
    }
  });
  window.addEventListener("keyup", (e) => {
    const kc = mapKeyCode(e);
    if (kc !== -1) {
      engine.exports.game_key_event(kc, 0);
    }
  });

  // Main render loop
  let prev = performance.now();
  function loop(now) {
    const dt = Math.min(0.05, Math.max(0.001, (now - prev) / 1000));
    prev = now;
    engine.exports.game_frame(dt);
    updateHud();
    requestAnimationFrame(loop);
  }
  requestAnimationFrame(loop);
}

main();
