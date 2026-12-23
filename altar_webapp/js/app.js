import React, { useState, useEffect, useMemo, useRef, useCallback } from "https://esm.sh/react@18.3.1";
import { createRoot } from "https://esm.sh/react-dom@18.3.1/client";
import htm from "https://esm.sh/htm@3.1.1";

import { solarToLunar, getUpcomingSacredLunarDates } from "./lunar.js";
import {
  loadSavedSession,
  saveSession,
  loginRainMaker,
  startDemoSession,
  fetchAltarNodes,
  fetchNodeGroups,
  createNodeGroup,
  updateLightParams,
  sendScheduleOperation,
  syncVietnamTimezone,
  rebootNode,
  buildLunarDateSchedules,
} from "./rainmaker.js";

const html = htm.bind(React.createElement);

const EFFECTS = [
  { id: "Static", icon: "✨", title: "Tĩnh Trang Nghiêm", desc: "Ánh sáng ổn định, dịu mắt" },
  { id: "Candle", icon: "🕯️", title: "Ánh Nến Tâm Linh", desc: "Lập lòe tự nhiên thay nến thật" },
  { id: "Halo", icon: "🪷", title: "Hào Quang Hoa Sen", desc: "Sóng vàng chuyển sắc êm 8 LED" },
  { id: "Breath", icon: "🧘", title: "Nhịp Thở Thiền", desc: "Nhịp tĩnh tâm 6 lần/phút (10s), êm dịu" },
  { id: "Rainbow", icon: "🌈", title: "Cầu Vồng Rực Rỡ", desc: "Dải 7 sắc xoay mượt quanh 8 LED" },
  { id: "Wave", icon: "🌊", title: "Sóng Nước Dâng Lễ", desc: "Hai sóng lệch pha trôi mềm quanh vòng" },
  { id: "Bloom", icon: "🌸", title: "Bung Nở Hoa Sen", desc: "Nhịp nở rộ từ tâm đài rồi tan dần" },
  { id: "Incense", icon: "♨️", title: "Nếp Khói Trầm Hương", desc: "Dải hồng trầm bay chậm như khói hương" },
  { id: "Aurora", icon: "🌌", title: "Quang Phổ Bắc Cực", desc: "Dải màu trôi uốn lượn huyền ảo" },
  { id: "Vigil", icon: "⛪", title: "Ánh Thánh Đường", desc: "Nhịp sáng dập tắt kiểu nến suy niệm (Âu-Mỹ)" },
  { id: "Fire", icon: "🔥", title: "Lửa Đom Đóm", desc: "Cháy bập bùng ngẫu nhiên như lửa trại" },
  { id: "Comet", icon: "☄️", title: "Sao Chổi Bay", desc: "Đầu sáng rực kéo đuôi mờ quanh vòng" },
  { id: "Twinkle", icon: "⭐", title: "Sao Đêm Lấp Lánh", desc: "Các hạt bật tắt ngẫu nhiên như trời sao" },
];

const SACRED_SWATCHES = [
  { label: "Vàng Trầm", hue: 35, sat: 88, css: "#f4a62a" },
  { label: "Lửa Nến", hue: 24, sat: 95, css: "#ff7b1c" },
  { label: "Kim Liên", hue: 46, sat: 92, css: "#ffd23f" },
  { label: "Trắng Ấm", hue: 36, sat: 18, css: "#fff3db" },
  { label: "Hồng Phúc", hue: 8, sat: 95, css: "#ff4733" },
  { label: "Ngọc Bích", hue: 155, sat: 72, css: "#4ad69d" },
];

const AUTO_TIMER_OPTIONS = [
  { min: 0, label: "Không hẹn" },
  { min: 1, label: "1 phút" },
  { min: 5, label: "5 phút" },
  { min: 15, label: "15 phút" },
  { min: 30, label: "30 phút" },
  { min: 60, label: "1 giờ" },
  { min: 120, label: "2 giờ" },
];

const SACRED_SCENES = [
  {
    tag: "Gia đình • Dân dụng",
    title: "🕯️ Thắp Hương Tối An Toàn",
    desc: "Ánh nến lập lòe ấm cúng 60%, tự động tắt sau 60 phút phòng cháy nổ.",
    patch: { Power: true, Hue: 28, Saturation: 92, Brightness: 60, Effect: "Candle", AutoOffMin: 60 },
  },
  {
    tag: "Chùa chiền • Phật giáo",
    title: "🪷 Đại Lễ Rằm & Mùng 1",
    desc: "Vòng hào quang hoa sen vàng kim rực rỡ 90% cho chánh điện trang nghiêm.",
    patch: { Power: true, Hue: 40, Saturation: 90, Brightness: 90, Effect: "Halo", AutoOffMin: 0 },
  },
  {
    tag: "Nhà thờ • Cầu nguyện",
    title: "🙏 Giờ Kinh Tĩnh Tâm",
    desc: "Ánh trắng ấm dịu nhẹ 45% kết hợp nhịp thở êm ả lúc suy niệm.",
    patch: { Power: true, Hue: 36, Saturation: 22, Brightness: 45, Effect: "Breath", AutoOffMin: 0 },
  },
  {
    tag: "Nhà thờ • Cử hành lễ",
    title: "⛪ Thánh Lễ Sáng Rõ",
    desc: "Chiếu sáng kiến trúc đồng loạt 95%, tông vàng trắng trang trọng.",
    patch: { Power: true, Hue: 36, Saturation: 18, Brightness: 95, Effect: "Static", AutoOffMin: 0 },
  },
];

function hsvToCss(h, s, v) {
  const sat = Math.max(0, Math.min(100, s)) / 100;
  const val = Math.max(0, Math.min(100, v)) / 100;
  const c = val * sat;
  const x = c * (1 - Math.abs(((h / 60) % 2) - 1));
  const m = val - c;
  let r = 0, g = 0, b = 0;
  if (h < 60) [r, g, b] = [c, x, 0];
  else if (h < 120) [r, g, b] = [x, c, 0];
  else if (h < 180) [r, g, b] = [0, c, x];
  else if (h < 240) [r, g, b] = [0, x, c];
  else if (h < 300) [r, g, b] = [x, 0, c];
  else [r, g, b] = [c, 0, x];
  const R = Math.round((r + m) * 255);
  const G = Math.round((g + m) * 255);
  const B = Math.round((b + m) * 255);
  return `rgb(${R}, ${G}, ${B})`;
}

function formatMinutes(mins) {
  const h = Math.floor((mins || 0) / 60);
  const m = (mins || 0) % 60;
  return `${String(h).padStart(2, "0")}:${String(m).padStart(2, "0")}`;
}

function parseTimeStr(str) {
  const [h, m] = (str || "05:30").split(":").map(Number);
  return (h || 0) * 60 + (m || 0);
}

/* Mô phỏng trực quan vòng 8 hạt LED WS2812B trong đài hoa sen */
function LotusVisualizer({ power, hue, saturation, brightness, effect, onTogglePower }) {
  const [tick, setTick] = useState(0);

  useEffect(() => {
    if (!power || effect === "Static") return;
    const id = setInterval(() => setTick((t) => (t + 1) % 10000), 60);
    return () => clearInterval(id);
  }, [power, effect]);

  const dots = useMemo(() => {
    const arr = [];
    const radius = 62;
    for (let i = 0; i < 8; i++) {
      const angle = (i / 8) * Math.PI * 2 - Math.PI / 2;
      const x = Math.cos(angle) * radius;
      const y = Math.sin(angle) * radius;

      let v = brightness;
      let h = hue;
      let s = saturation;
      if (!power) {
        v = 0;
      } else if (effect === "Candle") {
        const pseudo = Math.sin(tick * 0.43 + i * 2.1) * 0.5 + Math.cos(tick * 0.27 - i * 1.3) * 0.5;
        const factor = 0.62 + 0.38 * ((pseudo + 1) / 2);
        v = Math.max(12, brightness * factor);
        h = (hue + Math.round(pseudo * 6) + 360) % 360;
      } else if (effect === "Halo") {
        const wave = 0.5 * (1 + Math.sin(tick * 0.16 - (i / 8) * Math.PI * 2));
        v = Math.max(12, brightness * (0.28 + 0.72 * wave));
        h = (hue + Math.round(wave * 16)) % 360;
      } else if (effect === "Breath") {
        const ms = (tick * 60) % 10000;
        const phase = ms < 4200 ? ms / 4200 : 1 - (ms - 4200) / 5800;
        const breath = 0.35 + 0.65 * (0.5 * (1 - Math.cos(phase * Math.PI)));
        v = Math.max(22, brightness * breath);
      } else if (effect === "Rainbow") {
        h = (Math.round(tick * 5) + i * 45) % 360;
        s = 100;
        v = Math.max(25, brightness);
      } else if (effect === "Wave") {
        const w1 = 0.5 + 0.5 * Math.sin((tick * 0.12 + (i / 8) * Math.PI * 2) % (Math.PI * 2));
        const w2 = 0.5 + 0.5 * Math.sin((tick * 0.24 + (i / 8) * Math.PI * 2) % (Math.PI * 2));
        const wave = Math.min(1, (w1 + w2) * 0.62);
        v = Math.max(10, brightness * (0.15 + 0.85 * wave));
      } else if (effect === "Bloom") {
        const ms = (tick * 60) % 5000;
        const bloom = 0.5 - 0.5 * Math.cos((ms / 5000) * Math.PI * 2);
        const centerDist = Math.abs(i - 3.5) / 3.5;
        v = Math.max(10, brightness * (0.2 + 0.8 * bloom) * (1 - 0.25 * centerDist));
      } else if (effect === "Incense") {
        const head = ((tick * 0.05) % 1) * 8;
        const d = (i - head + 8) % 8;
        v = Math.max(0, brightness * (1 - d / 6.4));
        h = (hue + 360 - (i * 14) % 45) % 360;
      } else if (effect === "Aurora") {
        const wave = 0.5 + 0.5 * Math.sin(tick * 0.1 + (i / 8) * Math.PI * 2);
        h = (hue + Math.round(wave * 50)) % 360;
        v = Math.max(18, brightness * (0.25 + 0.75 * wave));
      } else if (effect === "Vigil") {
        const ms = (tick * 60) % 8000;
        const glow = ms < 1200 ? ms / 1200 : ms > 6800 ? (8000 - ms) / 1200 : 1;
        v = Math.max(22, brightness * (0.3 + 0.7 * glow));
      } else if (effect === "Fire") {
        const pseudo = Math.abs(Math.sin(tick * 0.7 + i * 3.3) * Math.cos(tick * 0.41 + i));
        h = (hue + 354) % 360;
        v = Math.max(15, brightness * (0.3 + 0.7 * pseudo));
      } else if (effect === "Comet") {
        const head = ((tick * 0.1) % 1) * 8;
        const d = (i - head + 8) % 8;
        v = Math.max(0, brightness * Math.max(0, 1 - d / 6));
      } else if (effect === "Twinkle") {
        const seed = Math.sin(i * 12.9898 + Math.floor(tick / 4) * 78.233) * 43758.5453;
        const frac = seed - Math.floor(seed);
        const tw = frac < 0.35 ? 0.6 + 0.4 * frac / 0.35 : 0.05;
        v = Math.max(5, brightness * tw);
      }

      const color = power ? hsvToCss(h, s, Math.max(25, v)) : "rgba(60,45,35,0.45)";
      const glow = power ? `0 0 ${Math.round(8 + (v / 100) * 18)}px ${color}` : "none";
      arr.push({ i, x, y, color, glow, opacity: power ? 0.35 + 0.65 * (v / 100) : 0.35 });
    }
    return arr;
  }, [power, hue, saturation, brightness, effect, tick]);

  return html`
    <div className="lotus-stage">
      <div className="lotus-ring">
        ${dots.map(
          (d) => html`
            <div
              key=${d.i}
              className="led-dot"
              style=${{
                transform: `translate(${d.x}px, ${d.y}px)`,
                backgroundColor: d.color,
                boxShadow: d.glow,
                opacity: d.opacity,
              }}
            />
          `
        )}
        <button className=${`power-orb ${power ? "on" : ""}`} onClick=${onTogglePower} title="Bật / Tắt đèn">
          <span className="power-orb-icon">${power ? "🪷" : "⏻"}</span>
          <span className="power-orb-txt">${power ? "ĐANG BẬT" : "ĐANG TẮT"}</span>
        </button>
      </div>
      <div className="stage-caption">
        ${power
          ? `Vòng 8 LED WS2812B • Chế độ ${effect} • Độ sáng ${brightness}%`
          : "Đèn đã tắt • ESP32-C3 tự động vào Light-sleep tiết kiệm điện"}
      </div>
    </div>
  `;
}

function LoginScreen({ onLoggedIn }) {
  const [email, setEmail] = useState("");
  const [password, setPassword] = useState("");
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState("");

  const handleSubmit = async (e) => {
    e.preventDefault();
    if (!email || !password) {
      setError("Vui lòng nhập đầy đủ Email và Mật khẩu tài khoản ESP RainMaker.");
      return;
    }
    setLoading(true);
    setError("");
    try {
      const sess = await loginRainMaker(email, password);
      onLoggedIn(sess);
    } catch (err) {
      setError(err.message || "Lỗi kết nối máy chủ.");
    } finally {
      setLoading(false);
    }
  };

  return html`
    <div className="app-shell">
      <div className="card auth-card">
        <div className="auth-hero">
          <div className="auth-hero-icon">🪷</div>
          <h1>Đèn Thờ Thông Minh</h1>
          <p>
            Điều khiển ESP32-C3 từ xa, hiệu ứng Ánh Nến & Hào Quang Hoa Sen,
            hẹn giờ Lịch Âm (Rằm / Mùng 1) cho Gia đình, Chùa & Nhà thờ.
          </p>
        </div>

        ${error &&
        html`<div className="step-box" style=${{ borderColor: "#e74c3c", color: "#ffb3ab" }}>${error}</div>`}

        <form onSubmit=${handleSubmit}>
          <div className="field">
            <label>Email tài khoản ESP RainMaker</label>
            <input
              className="input"
              type="email"
              placeholder="ví dụ: nhom_pbl5@gmail.com"
              value=${email}
              onChange=${(e) => setEmail(e.target.value)}
              autoComplete="username"
            />
          </div>
          <div className="field">
            <label>Mật khẩu</label>
            <input
              className="input"
              type="password"
              placeholder="Nhập mật khẩu RainMaker"
              value=${password}
              onChange=${(e) => setPassword(e.target.value)}
              autoComplete="current-password"
            />
          </div>
          <button className="btn btn-gold btn-full" type="submit" disabled=${loading}>
            ${loading ? "Đang kết nối ESP RainMaker..." : "Đăng nhập điều khiển ESP32-C3"}
          </button>
        </form>

        <div style=${{ textAlign: "center", margin: "14px 0", fontSize: "12px", color: "var(--text-muted)" }}>
          — hoặc trải nghiệm ngay trên iPhone chưa cần nạp mạch —
        </div>

        <button
          className="btn btn-outline btn-full"
          type="button"
          onClick=${() => onLoggedIn(startDemoSession())}
        >
          ✨ Vào nhanh Chế độ Demo (Mô phỏng 3 Đèn Thờ)
        </button>
      </div>
    </div>
  `;
}

function App() {
  const [session, setSession] = useState(() => loadSavedSession());
  const [nodes, setNodes] = useState([]);
  const [groups, setGroups] = useState([]);
  const [selectedNodeId, setSelectedNodeId] = useState("");
  const [activeTab, setActiveTab] = useState("control");
  const [loadingNodes, setLoadingNodes] = useState(false);
  const [toast, setToast] = useState("");

  /* Form tạo lịch Âm & Hằng ngày */
  const [lunarOnTime, setLunarOnTime] = useState("05:30");
  const [lunarOffTime, setLunarOffTime] = useState("22:00");
  const [lunarEffect, setLunarEffect] = useState("Halo");
  const [dailyOnTime, setDailyOnTime] = useState("18:00");
  const [dailyOffTime, setDailyOffTime] = useState("21:30");
  const [newGroupName, setNewGroupName] = useState("");

  const debounceRef = useRef(null);

  const showToast = useCallback((msg) => {
    setToast(msg);
    setTimeout(() => {
      setToast((cur) => (cur === msg ? "" : cur));
    }, 2800);
  }, []);

  const refreshData = useCallback(
    async (silent = false) => {
      if (!session) return;
      if (!silent) setLoadingNodes(true);
      try {
        const [nodeList, groupList] = await Promise.all([
          fetchAltarNodes(session),
          fetchNodeGroups(session),
        ]);
        setNodes(nodeList);
        setGroups(groupList);
        if (nodeList.length > 0) {
          setSelectedNodeId((prev) =>
            nodeList.some((n) => n.id === prev) ? prev : nodeList[0].id
          );
        }
      } catch (err) {
        showToast(err.message || "Không tải được dữ liệu thiết bị");
      } finally {
        if (!silent) setLoadingNodes(false);
      }
    },
    [session, showToast]
  );

  useEffect(() => {
    if (!session) return;
    refreshData(false);
    if (session.mode === "cloud") {
      const id = setInterval(() => refreshData(true), 12000);
      return () => clearInterval(id);
    }
  }, [session, refreshData]);

  const currentNode = useMemo(
    () => nodes.find((n) => n.id === selectedNodeId) || nodes[0] || null,
    [nodes, selectedNodeId]
  );

  const todayInfo = useMemo(() => {
    const now = new Date();
    const sDay = now.getDate();
    const sMonth = now.getMonth() + 1;
    const sYear = now.getFullYear();
    const lunar = solarToLunar(sDay, sMonth, sYear);
    const upcoming = getUpcomingSacredLunarDates(95, now);
    return { sDay, sMonth, sYear, lunar, upcoming };
  }, []);

  const patchLocalNode = (nodeId, fields) => {
    setNodes((prev) => prev.map((n) => (n.id === nodeId ? { ...n, ...fields } : n)));
  };

  const sendPatchImmediate = async (node, patch, successMsg) => {
    if (!node) return;
    const localFields = {};
    if (patch.Power !== undefined) localFields.power = patch.Power;
    if (patch.Brightness !== undefined) localFields.brightness = patch.Brightness;
    if (patch.Hue !== undefined) localFields.hue = patch.Hue;
    if (patch.Saturation !== undefined) localFields.saturation = patch.Saturation;
    if (patch.Effect !== undefined) localFields.effect = patch.Effect;
    if (patch.AutoOffMin !== undefined) localFields.autoOffMin = patch.AutoOffMin;
    if (patch.AutoOnMin !== undefined) localFields.autoOnMin = patch.AutoOnMin;
    if (patch.SyncMode !== undefined) localFields.syncMode = patch.SyncMode;
    patchLocalNode(node.id, localFields);

    try {
      await updateLightParams(session, node, patch);
      if (successMsg) showToast(successMsg);
    } catch (err) {
      showToast(err.message);
      refreshData(true);
    }
  };

  const sendPatchDebounced = (node, patch, localFields) => {
    if (!node) return;
    patchLocalNode(node.id, localFields);
    if (debounceRef.current) clearTimeout(debounceRef.current);
    debounceRef.current = setTimeout(async () => {
      try {
        await updateLightParams(session, node, patch);
      } catch (err) {
        showToast(err.message);
      }
    }, 220);
  };

  const handleApplySceneToNodes = async (targetNodes, patch, label) => {
    if (!targetNodes.length) {
      showToast("Chưa có đèn thờ nào trong danh sách.");
      return;
    }
    targetNodes.forEach((n) => {
      patchLocalNode(n.id, {
        ...(patch.Power !== undefined ? { power: patch.Power } : {}),
        ...(patch.Brightness !== undefined ? { brightness: patch.Brightness } : {}),
        ...(patch.Hue !== undefined ? { hue: patch.Hue } : {}),
        ...(patch.Saturation !== undefined ? { saturation: patch.Saturation } : {}),
        ...(patch.Effect !== undefined ? { effect: patch.Effect } : {}),
        ...(patch.AutoOffMin !== undefined ? { autoOffMin: patch.AutoOffMin } : {}),
        ...(patch.AutoOnMin !== undefined ? { autoOnMin: patch.AutoOnMin } : {}),
      });
    });
    try {
      await Promise.all(targetNodes.map((n) => updateLightParams(session, n, patch)));
      showToast(`Đã kích hoạt "${label}" cho ${targetNodes.length} đèn!`);
    } catch (err) {
      showToast(err.message);
    }
  };

  const handlePushLunarSchedule = async (sacredDate) => {
    if (!currentNode) return;
    try {
      const onMins = parseTimeStr(lunarOnTime);
      const offMins = parseTimeStr(lunarOffTime);
      const [onEntry, offEntry] = buildLunarDateSchedules(
        currentNode,
        sacredDate,
        onMins,
        offMins,
        lunarEffect,
        85
      );
      await sendScheduleOperation(session, currentNode, onEntry);
      await sendScheduleOperation(session, currentNode, offEntry);
      await refreshData(true);
      showToast(`Đã lưu lịch ${sacredDate.title} vào NVS của ${currentNode.name}!`);
    } catch (err) {
      showToast(err.message);
    }
  };

  const handlePushDailySchedule = async () => {
    if (!currentNode) return;
    try {
      const existingIds = new Set((currentNode.schedules || []).map((s) => s.id));
      const devKey = currentNode.deviceKey || "Altar Light";
      const onEntry = {
        id: "DLYON01",
        name: "Hằng ngày - Thắp đèn",
        operation: existingIds.has("DLYON01") ? "edit" : "add",
        info: "Lặp lại T2-CN",
        triggers: [{ d: 127, m: parseTimeStr(dailyOnTime) }],
        action: { [devKey]: { Power: true, Effect: currentNode.effect, Brightness: currentNode.brightness } },
      };
      const offEntry = {
        id: "DLYOF01",
        name: "Hằng ngày - Tắt đèn",
        operation: existingIds.has("DLYOF01") ? "edit" : "add",
        info: "Lặp lại T2-CN",
        triggers: [{ d: 127, m: parseTimeStr(dailyOffTime) }],
        action: { [devKey]: { Power: false } },
      };
      await sendScheduleOperation(session, currentNode, onEntry);
      await sendScheduleOperation(session, currentNode, offEntry);
      await refreshData(true);
      showToast("Đã đồng bộ lịch Bật/Tắt hằng ngày xuống ESP32-C3!");
    } catch (err) {
      showToast(err.message);
    }
  };

  const handleLogout = () => {
    saveSession(null);
    setSession(null);
    setNodes([]);
  };

  if (!session) {
    return html`<${LoginScreen} onLoggedIn=${(s) => setSession(s)} />`;
  }

  return html`
    <div className="app-shell">
      ${toast && html`<div className="toast">${toast}</div>`}

      <header className="top-bar">
        <div className="brand">
          <div className="brand-icon">🪷</div>
          <div>
            <div className="brand-title">Smart Altar Light</div>
            <div className="brand-sub">
              Âm lịch hôm nay: ${todayInfo.lunar.day}/${todayInfo.lunar.month}${todayInfo.lunar.leap ? "N" : ""} (${todayInfo.lunar.yearCanChi})
            </div>
          </div>
        </div>
        <div className="badge-row">
          <span className=${`pill-badge ${session.mode === "demo" ? "demo" : "online"}`}>
            ${session.mode === "demo" ? "Chế độ Demo" : "RainMaker Cloud"}
          </span>
          <button className="btn btn-outline btn-sm" onClick=${() => refreshData(false)} title="Làm mới">
            ↻
          </button>
        </div>
      </header>

      ${nodes.length > 1 &&
      html`
        <div style=${{ marginBottom: "14px" }}>
          <select
            className="select"
            value=${currentNode ? currentNode.id : ""}
            onChange=${(e) => setSelectedNodeId(e.target.value)}
          >
            ${nodes.map(
              (n) => html`
                <option key=${n.id} value=${n.id}>
                  ${n.online ? "🟢" : "⚪"} ${n.name} (${n.id})
                </option>
              `
            )}
          </select>
        </div>
      `}

      ${activeTab === "control" &&
      (currentNode
        ? html`
            <div className="grid-2">
              <div className="card">
                <div className="card-title">
                  <span>${currentNode.name}</span>
                  <span className=${`pill-badge ${currentNode.online ? "online" : ""}`}>
                    ${currentNode.online ? "Đang trực tuyến" : "Ngoại tuyến"}
                  </span>
                </div>

                <${LotusVisualizer}
                  power=${currentNode.power}
                  hue=${currentNode.hue}
                  saturation=${currentNode.saturation}
                  brightness=${currentNode.brightness}
                  effect=${currentNode.effect}
                  onTogglePower=${() =>
                    sendPatchImmediate(
                      currentNode,
                      { Power: !currentNode.power },
                      !currentNode.power ? "Đã bật đèn bàn thờ" : "Đã tắt đèn bàn thờ"
                    )}
                />

                <div className="card-title" style=${{ fontSize: "13.5px" }}>
                  Chế độ ánh sáng tâm linh
                </div>
                <div className="effect-grid">
                  ${EFFECTS.map(
                    (ef) => html`
                      <button
                        key=${ef.id}
                        className=${`effect-card ${currentNode.effect === ef.id ? "active" : ""}`}
                        onClick=${() =>
                          sendPatchImmediate(
                            currentNode,
                            currentNode.power ? { Effect: ef.id } : { Power: true, Effect: ef.id },
                            `Đã chuyển hiệu ứng: ${ef.title}`
                          )}
                      >
                        <div className="effect-card-title">${ef.icon} ${ef.title}</div>
                        <div className="effect-card-desc">${ef.desc}</div>
                      </button>
                    `
                  )}
                </div>
              </div>

              <div className="card">
                <div className="card-title">Màu sắc & Độ sáng (Gamma mượt)</div>
                <div className="swatch-row">
                  ${SACRED_SWATCHES.map(
                    (sw) => html`
                      <button
                        key=${sw.label}
                        className="swatch-btn"
                        onClick=${() =>
                          sendPatchImmediate(
                            currentNode,
                            currentNode.power
                              ? { Hue: sw.hue, Saturation: sw.sat }
                              : { Power: true, Hue: sw.hue, Saturation: sw.sat },
                            `Màu: ${sw.label}`
                          )}
                      >
                        <span className="swatch-dot" style=${{ backgroundColor: sw.css }} />
                        <span>${sw.label}</span>
                      </button>
                    `
                  )}
                </div>

                <div className="slider-group">
                  <div className="slider-header">
                    <span>Độ sáng (Brightness)</span>
                    <span className="slider-val">${currentNode.brightness}%</span>
                  </div>
                  <input
                    type="range"
                    min="1"
                    max="100"
                    value=${currentNode.brightness}
                    onChange=${(e) => {
                      const val = Number(e.target.value);
                      sendPatchDebounced(currentNode, { Brightness: val }, { brightness: val });
                    }}
                  />
                </div>

                <div className="slider-group">
                  <div className="slider-header">
                    <span>Sắc độ màu (Hue)</span>
                    <span className="slider-val">${currentNode.hue}°</span>
                  </div>
                  <input
                    className="hue-slider"
                    type="range"
                    min="0"
                    max="360"
                    value=${currentNode.hue}
                    onChange=${(e) => {
                      const val = Number(e.target.value);
                      sendPatchDebounced(currentNode, { Hue: val }, { hue: val });
                    }}
                  />
                </div>

                <div className="slider-group">
                  <div className="slider-header">
                    <span>Độ đậm màu (Saturation)</span>
                    <span className="slider-val">${currentNode.saturation}%</span>
                  </div>
                  <input
                    type="range"
                    min="0"
                    max="100"
                    value=${currentNode.saturation}
                    onChange=${(e) => {
                      const val = Number(e.target.value);
                      sendPatchDebounced(currentNode, { Saturation: val }, { saturation: val });
                    }}
                  />
                </div>

                <hr style=${{ border: "none", borderTop: "1px solid var(--border-gold)", margin: "16px 0" }} />

                <div className="card-title" style=${{ fontSize: "14px" }}>
                  ⏱️ Hẹn giờ tự tắt an toàn (Thắp hương)
                </div>
                <div className="card-sub">
                  Bộ đếm chạy trực tiếp trên ESP32-C3 (tối thiểu 1 phút); tự tắt đèn kể cả khi mất Wi-Fi.
                </div>
                <div className="chip-row">
                  ${AUTO_TIMER_OPTIONS.map(
                    (opt) => html`
                      <button
                        key=${`off-${opt.min}`}
                        className=${`chip ${currentNode.autoOffMin === opt.min ? "active" : ""}`}
                        onClick=${() =>
                          sendPatchImmediate(
                            currentNode,
                            { AutoOffMin: opt.min },
                            opt.min > 0
                              ? `Hẹn tự tắt sau ${opt.min} phút`
                              : "Đã tắt bộ đếm hẹn giờ tự tắt"
                          )}
                      >
                        ${opt.label}
                      </button>
                    `
                  )}
                </div>
                <div className="slider-group" style=${{ marginTop: "10px" }}>
                  <div className="slider-header">
                    <span>Tùy chỉnh tự tắt (0–240 phút)</span>
                    <span className="slider-val">
                      ${currentNode.autoOffMin > 0 ? `${currentNode.autoOffMin} phút` : "Không hẹn"}
                    </span>
                  </div>
                  <input
                    type="range"
                    min="0"
                    max="240"
                    step="1"
                    value=${currentNode.autoOffMin || 0}
                    onChange=${(e) => {
                      const val = Number(e.target.value);
                      sendPatchDebounced(currentNode, { AutoOffMin: val }, { autoOffMin: val });
                    }}
                  />
                </div>

                <hr style=${{ border: "none", borderTop: "1px solid var(--border-gold)", margin: "16px 0" }} />

                <div className="card-title" style=${{ fontSize: "14px" }}>
                  🌅 Hẹn giờ tự bật đèn
                </div>
                <div className="card-sub">
                  Đếm ngược trên ESP32-C3 khi đèn đang tắt (tối thiểu 1 phút); tự đánh thức mạch và bật đèn.
                </div>
                <div className="chip-row">
                  ${AUTO_TIMER_OPTIONS.map(
                    (opt) => html`
                      <button
                        key=${`on-${opt.min}`}
                        className=${`chip ${currentNode.autoOnMin === opt.min ? "active" : ""}`}
                        onClick=${() =>
                          sendPatchImmediate(
                            currentNode,
                            { AutoOnMin: opt.min },
                            opt.min > 0
                              ? currentNode.power
                                ? `Sẽ tự bật sau ${opt.min} phút (đếm từ khi đèn tắt)`
                                : `Hẹn tự bật sau ${opt.min} phút`
                              : "Đã tắt bộ đếm hẹn giờ tự bật"
                          )}
                      >
                        ${opt.label}
                      </button>
                    `
                  )}
                </div>
                <div className="slider-group" style=${{ marginTop: "10px" }}>
                  <div className="slider-header">
                    <span>Tùy chỉnh tự bật (0–240 phút)</span>
                    <span className="slider-val">
                      ${currentNode.autoOnMin > 0 ? `${currentNode.autoOnMin} phút` : "Không hẹn"}
                    </span>
                  </div>
                  <input
                    type="range"
                    min="0"
                    max="240"
                    step="1"
                    value=${currentNode.autoOnMin || 0}
                    onChange=${(e) => {
                      const val = Number(e.target.value);
                      sendPatchDebounced(currentNode, { AutoOnMin: val }, { autoOnMin: val });
                    }}
                  />
                </div>

                <hr style=${{ border: "none", borderTop: "1px solid var(--border-gold)", margin: "16px 0" }} />

                <div className="card-title" style=${{ fontSize: "14px" }}>
                  🔗 Đồng Bộ Đôi (ESP-NOW giữa 2 đèn thờ)
                </div>
                <div className="card-sub">
                  Kết nối trực tiếp 2 đèn qua sóng Wi-Fi ESP-NOW — không cần Internet, hoạt động cả khi offline.
                  Chọn cách hai đài đèn cùng thắp:
                </div>
                <div className="chip-row">
                  ${[
                    { id: 0, label: "Độc lập", icon: "🏮", desc: "Mỗi đèn tự hoạt động" },
                    { id: 1, label: "Mirror", icon: "🪞", desc: "Hai đèn trông như một" },
                    { id: 2, label: "Nghi lễ", icon: "🛕", desc: "Nhấn 1 đèn → 2 đèn cùng sáng" },
                  ].map(
                    (m) => html`
                      <button
                        key=${`sync-${m.id}`}
                        className=${`chip ${(currentNode.syncMode || 0) === m.id ? "active" : ""}`}
                        onClick=${() =>
                          sendPatchImmediate(
                            currentNode,
                            { SyncMode: m.id === 0 ? "Independent" : m.id === 1 ? "Mirror" : "Ritual" },
                            m.id === 0 ? "Đã chuyển sang chế độ Độc lập" : m.id === 1 ? "Đã bật Mirror — hai đèn đồng bộ" : "Đã bật Nghi lễ — lệnh đôi 2 đèn"
                          )}
                        title=${m.desc}
                      >
                        ${m.icon} ${m.label}
                      </button>
                    `
                  )}
                </div>
                ${currentNode.syncMode === 2 &&
                  html`
                    <div className="card-sub" style=${{ marginTop: "8px" }}>
                      ⚠️ Chế độ Nghi lễ: bấm nút vật lý trên một đèn sẽ thắp/tắt đèn còn lại cùng lúc.
                    </div>
                  `}
              </div>
            </div>
          `
        : html`
            <div className="card" style=${{ textAlign: "center", padding: "32px 20px" }}>
              <div style=${{ fontSize: "40px", marginBottom: "8px" }}>📡</div>
              <h3 style=${{ color: "var(--gold-bright)", margin: "0 0 8px" }}>
                ${loadingNodes ? "Đang tìm đèn thờ ESP32-C3..." : "Chưa có đèn nào trong tài khoản này"}
              </h3>
              <p className="card-sub" style=${{ maxWidth: "460px", margin: "0 auto 16px" }}>
                Hãy quét mã QR BLE của mạch ESP32-C3 bằng app ESP RainMaker (cùng Email đăng nhập này) để liên kết lần đầu, hoặc chuyển sang tab Thiết Bị để xem hướng dẫn.
              </p>
              <button className="btn btn-outline" onClick=${() => setSession(startDemoSession())}>
                Dùng thử Chế độ Demo ngay
              </button>
            </div>
          `)}

      ${activeTab === "lunar" &&
      html`
        <div className="grid-2">
          <div className="card">
            <div className="lunar-hero">
              <div>
                <div style=${{ fontSize: "12px", color: "var(--gold-primary)", fontWeight: 700 }}>
                  ÂM LỊCH VIỆT NAM (UTC+7)
                </div>
                <div className="lunar-big-day">
                  Ngày ${todayInfo.lunar.day} Tháng ${todayInfo.lunar.month}${todayInfo.lunar.leap ? " (Nhuận)" : ""}
                </div>
                <div className="lunar-meta">
                  Năm ${todayInfo.lunar.yearCanChi} • Ngày ${todayInfo.lunar.dayCanChi}
                </div>
              </div>
              <div style=${{ textAlign: "right" }}>
                <div className="pill-badge">Dương lịch</div>
                <div style=${{ fontSize: "16px", fontWeight: 700, marginTop: "6px" }}>
                  ${todayInfo.sDay}/${todayInfo.sMonth}/${todayInfo.sYear}
                </div>
              </div>
            </div>

            <div className="card-title">Lập lịch tự động ngày Rằm & Mùng 1</div>
            <div className="card-sub">
              Web App tự quy đổi Âm lịch sang Dương lịch và lưu trực tiếp vào NVS của ESP32-C3 (hoạt động ngay cả khi rớt mạng Internet).
            </div>

            <div style=${{ display: "grid", gridTemplateColumns: "1fr 1fr 1fr", gap: "8px", marginBottom: "14px" }}>
              <div>
                <label style=${{ fontSize: "11.5px", color: "var(--gold-bright)" }}>Giờ Bật lễ</label>
                <input className="input" type="time" value=${lunarOnTime} onChange=${(e) => setLunarOnTime(e.target.value)} />
              </div>
              <div>
                <label style=${{ fontSize: "11.5px", color: "var(--gold-bright)" }}>Giờ Tắt</label>
                <input className="input" type="time" value=${lunarOffTime} onChange=${(e) => setLunarOffTime(e.target.value)} />
              </div>
              <div>
                <label style=${{ fontSize: "11.5px", color: "var(--gold-bright)" }}>Hiệu ứng</label>
                <select className="select" value=${lunarEffect} onChange=${(e) => setLunarEffect(e.target.value)}>
                  <option value="Halo">Hào Quang</option>
                  <option value="Candle">Ánh Nến</option>
                  <option value="Static">Tĩnh Ấm</option>
                </select>
              </div>
            </div>

            ${todayInfo.upcoming.slice(0, 6).map(
              (d) => html`
                <div key=${`${d.solarYear}-${d.solarMonth}-${d.solarDay}`} className="list-item">
                  <div>
                    <div className="list-item-title">
                      ${d.type === "RAM" ? "🌕" : "🌑"} ${d.title}
                    </div>
                    <div className="list-item-sub">
                      Dương lịch: ${d.solarDay}/${d.solarMonth}/${d.solarYear} •
                      ${d.daysLeft === 0 ? " Hôm nay!" : ` Còn ${d.daysLeft} ngày`}
                    </div>
                  </div>
                  <button
                    className="btn btn-gold btn-sm"
                    disabled=${!currentNode}
                    onClick=${() => handlePushLunarSchedule(d)}
                  >
                    + Lưu lịch
                  </button>
                </div>
              `
            )}
          </div>

          <div className="card">
            <div className="card-title">Lịch Hằng Ngày (Gia đình / Nhà thờ / Chùa)</div>
            <div className="card-sub">Tự động thắp đèn đúng giờ hành lễ mỗi ngày trong tuần.</div>
            <div style=${{ display: "grid", gridTemplateColumns: "1fr 1fr auto", gap: "8px", alignItems: "end", marginBottom: "18px" }}>
              <div>
                <label style=${{ fontSize: "11.5px", color: "var(--gold-bright)" }}>Giờ Bật</label>
                <input className="input" type="time" value=${dailyOnTime} onChange=${(e) => setDailyOnTime(e.target.value)} />
              </div>
              <div>
                <label style=${{ fontSize: "11.5px", color: "var(--gold-bright)" }}>Giờ Tắt</label>
                <input className="input" type="time" value=${dailyOffTime} onChange=${(e) => setDailyOffTime(e.target.value)} />
              </div>
              <button className="btn btn-outline" disabled=${!currentNode} onClick=${handlePushDailySchedule}>
                Đồng bộ
              </button>
            </div>

            <div className="card-title">
              <span>Lịch đang lưu trong ESP32-C3</span>
              <span className="pill-badge">${currentNode ? currentNode.schedules.length : 0}/15</span>
            </div>

            ${!currentNode || currentNode.schedules.length === 0
              ? html`<div className="card-sub">Chưa có lịch nào lưu trên đèn này. Hãy bấm "+ Lưu lịch" ở cột bên cạnh.</div>`
              : currentNode.schedules.map((sc) => {
                  const t = (sc.triggers && sc.triggers[0]) || {};
                  const timeTxt = formatMinutes(t.m || 0);
                  const dateTxt = t.dd ? `Ngày ${t.dd} Dương (${sc.info || "Lịch Âm"})` : "Lặp lại hằng ngày";
                  return html`
                    <div key=${sc.id} className="list-item">
                      <div>
                        <div className="list-item-title">${sc.name || sc.id}</div>
                        <div className="list-item-sub">⏰ ${timeTxt} • ${dateTxt}</div>
                      </div>
                      <div style=${{ display: "flex", gap: "6px" }}>
                        <button
                          className="btn btn-outline btn-sm"
                          onClick=${async () => {
                            await sendScheduleOperation(session, currentNode, {
                              id: sc.id,
                              operation: sc.enabled ? "disable" : "enable",
                            });
                            refreshData(true);
                          }}
                        >
                          ${sc.enabled ? "Đang bật" : "Tắt"}
                        </button>
                        <button
                          className="btn btn-danger btn-sm"
                          onClick=${async () => {
                            await sendScheduleOperation(session, currentNode, {
                              id: sc.id,
                              operation: "remove",
                            });
                            refreshData(true);
                            showToast("Đã xóa lịch khỏi ESP32-C3");
                          }}
                        >
                          ✕
                        </button>
                      </div>
                    </div>
                  `;
                })}
          </div>
        </div>
      `}

      ${activeTab === "scenes" &&
      html`
        <div>
          <div className="card" style=${{ marginBottom: "16px" }}>
            <div className="card-title">
              <span>Ngữ cảnh 1-Chạm (Gia đình • Chùa • Nhà thờ)</span>
              <button
                className="btn btn-danger btn-sm"
                onClick=${() =>
                  handleApplySceneToNodes(nodes, { Power: false }, "Tắt toàn bộ đèn")}
              >
                ⏻ Tắt toàn bộ (${nodes.length} đèn)
              </button>
            </div>
            <div className="card-sub">
              Áp dụng đồng loạt màu sắc, độ sáng Gamma và hiệu ứng cho toàn bộ các đèn trong hệ thống.
            </div>
            <div className="scene-grid">
              ${SACRED_SCENES.map(
                (sc) => html`
                  <div key=${sc.title} className="scene-card">
                    <div>
                      <span className="scene-tag">${sc.tag}</span>
                      <div style=${{ fontSize: "15px", fontWeight: 700, color: "var(--gold-bright)", marginBottom: "6px" }}>
                        ${sc.title}
                      </div>
                      <div style=${{ fontSize: "12.5px", color: "var(--text-muted)", lineHeight: 1.45 }}>
                        ${sc.desc}
                      </div>
                    </div>
                    <button
                      className="btn btn-gold btn-sm btn-full"
                      onClick=${() => handleApplySceneToNodes(nodes, sc.patch, sc.title)}
                    >
                      Kích hoạt đồng loạt
                    </button>
                  </div>
                `
              )}
            </div>
          </div>

          <div className="card">
            <div className="card-title">Nhóm Thiết Bị (Grouping: Chánh điện / Hành lang / Đài Đức Mẹ)</div>
            <div style=${{ display: "flex", gap: "8px", marginBottom: "14px" }}>
              <input
                className="input"
                placeholder="Tên nhóm mới (VD: Cặp Đèn Bàn Thờ Chính)"
                value=${newGroupName}
                onChange=${(e) => setNewGroupName(e.target.value)}
              />
              <button
                className="btn btn-outline"
                onClick=${async () => {
                  if (!newGroupName.trim()) return;
                  await createNodeGroup(session, newGroupName.trim(), nodes.map((n) => n.id));
                  setNewGroupName("");
                  refreshData(true);
                  showToast("Đã tạo nhóm đèn mới!");
                }}
              >
                + Tạo nhóm
              </button>
            </div>

            ${groups.map((g) => {
              const groupNodes = nodes.filter((n) => (g.nodes || []).includes(n.id));
              return html`
                <div key=${g.group_id} className="list-item">
                  <div>
                    <div className="list-item-title">⛩️ ${g.group_name}</div>
                    <div className="list-item-sub">${(g.nodes || []).length} thiết bị ESP32-C3 trong nhóm</div>
                  </div>
                  <div style=${{ display: "flex", gap: "8px" }}>
                    <button
                      className="btn btn-gold btn-sm"
                      onClick=${() => handleApplySceneToNodes(groupNodes, { Power: true }, `Bật ${g.group_name}`)}
                    >
                      Bật nhóm
                    </button>
                    <button
                      className="btn btn-outline btn-sm"
                      onClick=${() => handleApplySceneToNodes(groupNodes, { Power: false }, `Tắt ${g.group_name}`)}
                    >
                      Tắt nhóm
                    </button>
                  </div>
                </div>
              `;
            })}
          </div>
        </div>
      `}

      ${activeTab === "system" &&
      html`
        <div className="grid-2">
          <div className="card">
            <div className="card-title">
              <span>Tài khoản & Danh sách Node ESP32-C3</span>
              <button className="btn btn-danger btn-sm" onClick=${handleLogout}>
                Đăng xuất
              </button>
            </div>
            <div className="card-sub">Đang đăng nhập: <strong>${session.email}</strong></div>

            ${nodes.map(
              (n) => html`
                <div key=${n.id} className="list-item">
                  <div>
                    <div className="list-item-title">
                      ${n.online ? "🟢" : "⚪"} ${n.name}
                    </div>
                    <div className="list-item-sub">
                      Node ID: <code>${n.id}</code> • FW: ${n.fwVersion} • Múi giờ: ${n.timezone}
                    </div>
                  </div>
                  <div style=${{ display: "flex", gap: "6px", flexWrap: "wrap", justifyContent: "flex-end" }}>
                    <button
                      className="btn btn-outline btn-sm"
                      onClick=${async () => {
                        await syncVietnamTimezone(session, n);
                        showToast("Đã đồng bộ múi giờ Việt Nam (UTC+7)");
                      }}
                    >
                      Đồng bộ UTC+7
                    </button>
                    <button
                      className="btn btn-outline btn-sm"
                      onClick=${async () => {
                        await rebootNode(session, n);
                        showToast(`Đã gửi lệnh khởi động lại ${n.name}`);
                      }}
                    >
                      Reboot
                    </button>
                  </div>
                </div>
              `
            )}
          </div>

          <div className="card">
            <div className="card-title">📱 Hướng dẫn cài lên màn hình chính iPhone</div>
            <div className="step-box">
              <strong>Bước 1 (Kết nối mạch lần đầu):</strong> Nạp firmware lên ESP32-C3 (GPIO LED = <code>4</code>, Nút nhấn = <code>9</code>). Mở app <strong>ESP RainMaker</strong> trên iPhone quét mã QR trên Terminal để cấp Wi-Fi cho đèn (chỉ cần làm 1 lần duy nhất).
            </div>
            <div className="step-box">
              <strong>Bước 2 (Mở Web App trên iPhone):</strong> Đảm bảo iPhone bắt chung Wi-Fi với máy tính đang chạy <code>python altar_webapp/server.py</code>, mở trình duyệt <strong>Safari</strong> vào địa chỉ IP hiển thị trên Terminal.
            </div>
            <div className="step-box">
              <strong>Bước 3 (Biến thành App trên iPhone):</strong> Ở thanh dưới cùng của Safari, nhấn biểu tượng <strong>Chia sẻ (Share ⬆️)</strong> → cuộn xuống chọn <strong>"Thêm vào MH chính" (Add to Home Screen)</strong> → bấm <strong>Thêm</strong>.
            </div>
            <div className="step-box">
              <strong>Bước 4 (Sử dụng):</strong> Mở icon <strong>🪷 Đèn Thờ</strong> ngay trên màn hình chính iPhone (full-screen như App thật) và đăng nhập cùng Email/Mật khẩu RainMaker để điều khiển!
            </div>
          </div>
        </div>
      `}

      <nav className="bottom-nav">
        <button
          className=${`nav-tab ${activeTab === "control" ? "active" : ""}`}
          onClick=${() => setActiveTab("control")}
        >
          <span className="nav-tab-icon">🪷</span>
          <span>Đèn Thờ</span>
        </button>
        <button
          className=${`nav-tab ${activeTab === "lunar" ? "active" : ""}`}
          onClick=${() => setActiveTab("lunar")}
        >
          <span className="nav-tab-icon">🌙</span>
          <span>Lịch Âm</span>
        </button>
        <button
          className=${`nav-tab ${activeTab === "scenes" ? "active" : ""}`}
          onClick=${() => setActiveTab("scenes")}
        >
          <span className="nav-tab-icon">⛩️</span>
          <span>Không Gian</span>
        </button>
        <button
          className=${`nav-tab ${activeTab === "system" ? "active" : ""}`}
          onClick=${() => setActiveTab("system")}
        >
          <span className="nav-tab-icon">📱</span>
          <span>Thiết Bị</span>
        </button>
      </nav>
    </div>
  `;
}

createRoot(document.getElementById("root")).render(html`<${App} />`);
