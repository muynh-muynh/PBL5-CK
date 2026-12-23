/**
 * ESP RainMaker Cloud v1 Client & Demo Simulator
 * Tự động đi qua proxy nội bộ `/rmaker/v1/...` (tránh lỗi CORS trên Safari iPhone)
 * hoặc gọi trực tiếp `https://api.rainmaker.espressif.com/v1/...` nếu chạy file tĩnh.
 */

const STORAGE_KEY = "smart_altar_rmaker_session_v1";
const DIRECT_BASE = "https://api.rainmaker.espressif.com";

function getApiPrefix() {
  if (typeof window !== "undefined" && window.location.protocol.startsWith("http")) {
    return "/rmaker";
  }
  return DIRECT_BASE;
}

async function rawRequest(path, options = {}, retryDirect = true) {
  const prefix = getApiPrefix();
  const url = `${prefix}${path}`;
  try {
    const res = await fetch(url, options);
    /* Nếu chạy trên static host chưa cấu hình rewrite /rmaker, tự fallback sang DIRECT_BASE */
    if (res.status === 404 && prefix === "/rmaker" && retryDirect) {
      const directRes = await fetch(`${DIRECT_BASE}${path}`, options);
      return directRes;
    }
    return res;
  } catch (err) {
    if (prefix === "/rmaker" && retryDirect) {
      return fetch(`${DIRECT_BASE}${path}`, options);
    }
    throw err;
  }
}

/* Trạng thái mô phỏng cho Chế độ Demo 1-chạm */
let DEMO_NODES = [
  {
    id: "DEMO-ESP32C3-01",
    name: "Đèn Bàn Thờ Gia Tiên",
    deviceKey: "Altar Light",
    fwVersion: "1.0.0 (ESP32-C3)",
    online: true,
    timezone: "Asia/Ho_Chi_Minh",
    power: true,
    brightness: 55,
    hue: 35,
    saturation: 88,
    effect: "Candle",
    autoOffMin: 60,
    autoOnMin: 0,
    syncMode: 2,
    schedules: [
      {
        id: "DLYON01",
        name: "Thắp sáng lễ sớm",
        enabled: true,
        info: "Hằng ngày",
        triggers: [{ d: 127, m: 330 }],
        action: { "Altar Light": { Power: true, Effect: "Candle", Brightness: 55 } },
      },
    ],
  },
  {
    id: "DEMO-ESP32C3-02",
    name: "Đèn Hoa Sen Chánh Điện",
    deviceKey: "Altar Light",
    fwVersion: "1.0.0 (ESP32-C3)",
    online: true,
    timezone: "Asia/Ho_Chi_Minh",
    power: true,
    brightness: 80,
    hue: 40,
    saturation: 90,
    effect: "Halo",
    autoOffMin: 0,
    autoOnMin: 0,
    syncMode: 2,
    schedules: [],
  },
  {
    id: "DEMO-ESP32C3-03",
    name: "Đèn Đài Cầu Nguyện",
    deviceKey: "Altar Light",
    fwVersion: "1.0.0 (ESP32-C3)",
    online: true,
    timezone: "Asia/Ho_Chi_Minh",
    power: false,
    brightness: 40,
    hue: 32,
    saturation: 65,
    effect: "Breath",
    autoOffMin: 0,
    autoOnMin: 0,
    schedules: [],
  },
];

let DEMO_GROUPS = [
  { group_id: "grp_all", group_name: "Toàn Bộ Không Gian Thờ", nodes: ["DEMO-ESP32C3-01", "DEMO-ESP32C3-02", "DEMO-ESP32C3-03"] },
  { group_id: "grp_buddha", group_name: "Cặp Đèn Sen Phật Đài", nodes: ["DEMO-ESP32C3-01", "DEMO-ESP32C3-02"] },
];

export function loadSavedSession() {
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    return raw ? JSON.parse(raw) : null;
  } catch {
    return null;
  }
}

export function saveSession(session) {
  try {
    if (!session) localStorage.removeItem(STORAGE_KEY);
    else localStorage.setItem(STORAGE_KEY, JSON.stringify(session));
  } catch {
    /* ignore */
  }
}

export async function loginRainMaker(email, password) {
  const res = await rawRequest("/v1/login2", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ user_name: email.trim(), password }),
  });
  const data = await res.json();
  if (!res.ok || data.status === "failure" || !data.accesstoken) {
    throw new Error(data.description || "Đăng nhập ESP RainMaker thất bại. Kiểm tra lại Email/Mật khẩu.");
  }
  const session = {
    mode: "cloud",
    email: email.trim(),
    accessToken: data.accesstoken,
    refreshToken: data.refreshtoken || "",
  };
  saveSession(session);
  return session;
}

export function startDemoSession() {
  const session = {
    mode: "demo",
    email: "demo@smart-altar.local",
    accessToken: "DEMO_TOKEN",
  };
  saveSession(session);
  return session;
}

async function authedRequest(session, path, options = {}) {
  const headers = {
    ...(options.headers || {}),
    Authorization: session.accessToken,
  };
  let res = await rawRequest(path, { ...options, headers });
  if (res.status === 401 && session.refreshToken) {
    const refRes = await rawRequest("/v1/login2", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ refreshtoken: session.refreshToken }),
    });
    const refData = await refRes.json();
    if (refRes.ok && refData.accesstoken) {
      session.accessToken = refData.accesstoken;
      saveSession(session);
      res = await rawRequest(path, {
        ...options,
        headers: { ...(options.headers || {}), Authorization: session.accessToken },
      });
    }
  }
  return res;
}

function normalizeCloudNode(detail) {
  const id = detail.id;
  const connected = Boolean(detail?.status?.connectivity?.connected);
  const devices = detail?.config?.devices || [];
  const lightDev =
    devices.find((d) => d.type === "esp.device.lightbulb") ||
    devices[0] ||
    { name: "Altar Light" };
  const deviceKey = lightDev.name || "Altar Light";
  const devParams = detail?.params?.[deviceKey] || {};
  const schedList = detail?.params?.Schedule?.Schedules || [];
  const tz = detail?.params?.Time?.TZ || "Asia/Ho_Chi_Minh";
  const displayName = devParams.Name || detail?.config?.info?.name || deviceKey;
  const fwVersion = detail?.config?.info?.fw_version || "1.0.0";

  return {
    id,
    name: displayName,
    deviceKey,
    fwVersion,
    online: connected,
    timezone: tz,
    power: Boolean(devParams.Power ?? true),
    brightness: Number(devParams.Brightness ?? 40),
    hue: Number(devParams.Hue ?? 35),
    saturation: Number(devParams.Saturation ?? 85),
    effect: String(devParams.Effect || "Static"),
    autoOffMin: Number(devParams.AutoOffMin ?? 0),
    autoOnMin: Number(devParams.AutoOnMin ?? 0),
    syncMode: devParams.SyncMode === "Mirror" ? 1 : devParams.SyncMode === "Ritual" ? 2 : 0,
    schedules: Array.isArray(schedList) ? schedList : [],
  };
}

export async function fetchAltarNodes(session) {
  if (session.mode === "demo") {
    return DEMO_NODES.map((n) => ({ ...n, schedules: [...n.schedules] }));
  }
  const res = await authedRequest(session, "/v1/user/nodes?node_details=true");
  const data = await res.json();
  if (!res.ok || data.status === "failure") {
    throw new Error(data.description || "Không thể tải danh sách thiết bị RainMaker.");
  }
  const details = data.node_details || [];
  return details.map(normalizeCloudNode);
}

export async function fetchNodeGroups(session) {
  if (session.mode === "demo") {
    return [...DEMO_GROUPS];
  }
  try {
    const res = await authedRequest(session, "/v1/user/node_group");
    const data = await res.json();
    return data.groups || [];
  } catch {
    return [];
  }
}

export async function createNodeGroup(session, groupName, nodeIds) {
  if (session.mode === "demo") {
    const newGrp = {
      group_id: "grp_" + Math.random().toString(36).slice(2, 7),
      group_name: groupName,
      nodes: nodeIds,
    };
    DEMO_GROUPS = [...DEMO_GROUPS, newGrp];
    return newGrp;
  }
  const res = await authedRequest(session, "/v1/user/node_group", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ group_name: groupName, nodes: nodeIds }),
  });
  const data = await res.json();
  if (!res.ok || data.status === "failure") {
    throw new Error(data.description || "Tạo nhóm đèn thất bại.");
  }
  return data;
}

export async function updateLightParams(session, node, patch) {
  if (session.mode === "demo") {
    DEMO_NODES = DEMO_NODES.map((n) => {
      if (n.id !== node.id) return n;
      return {
        ...n,
        ...(patch.Power !== undefined ? { power: patch.Power } : {}),
        ...(patch.Brightness !== undefined ? { brightness: patch.Brightness } : {}),
        ...(patch.Hue !== undefined ? { hue: patch.Hue } : {}),
        ...(patch.Saturation !== undefined ? { saturation: patch.Saturation } : {}),
        ...(patch.Effect !== undefined ? { effect: patch.Effect } : {}),
        ...(patch.AutoOffMin !== undefined ? { autoOffMin: patch.AutoOffMin } : {}),
        ...(patch.AutoOnMin !== undefined ? { autoOnMin: patch.AutoOnMin } : {}),
        ...(patch.SyncMode !== undefined ? { syncMode: patch.SyncMode === "Mirror" ? 1 : patch.SyncMode === "Ritual" ? 2 : 0 } : {}),
      };
    });
    return true;
  }

  const payload = { [node.deviceKey || "Altar Light"]: patch };
  const res = await authedRequest(session, `/v1/user/nodes/params?node_id=${encodeURIComponent(node.id)}`, {
    method: "PUT",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  });
  const data = await res.json();
  if (!res.ok || data.status === "failure") {
    throw new Error(data.description || "Gửi lệnh điều khiển xuống ESP32-C3 thất bại.");
  }
  return true;
}

export async function sendScheduleOperation(session, node, scheduleEntry) {
  if (session.mode === "demo") {
    DEMO_NODES = DEMO_NODES.map((n) => {
      if (n.id !== node.id) return n;
      let list = [...n.schedules];
      const op = scheduleEntry.operation;
      if (op === "remove") {
        list = list.filter((s) => s.id !== scheduleEntry.id);
      } else if (op === "enable" || op === "disable") {
        list = list.map((s) => (s.id === scheduleEntry.id ? { ...s, enabled: op === "enable" } : s));
      } else {
        const exists = list.some((s) => s.id === scheduleEntry.id);
        const item = { ...scheduleEntry, enabled: true };
        list = exists ? list.map((s) => (s.id === item.id ? item : s)) : [...list, item];
      }
      return { ...n, schedules: list };
    });
    return true;
  }

  const payload = {
    Schedule: {
      Schedules: [scheduleEntry],
    },
  };
  const res = await authedRequest(session, `/v1/user/nodes/params?node_id=${encodeURIComponent(node.id)}`, {
    method: "PUT",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  });
  const data = await res.json();
  if (!res.ok || data.status === "failure") {
    throw new Error(data.description || "Đồng bộ lịch xuống ESP32-C3 thất bại.");
  }
  return true;
}

export async function syncVietnamTimezone(session, node) {
  if (session.mode === "demo") return true;
  const payload = {
    Time: {
      TZ: "Asia/Ho_Chi_Minh",
      "TZ-POSIX": "ICT-7",
    },
  };
  const res = await authedRequest(session, `/v1/user/nodes/params?node_id=${encodeURIComponent(node.id)}`, {
    method: "PUT",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  });
  return res.ok;
}

export async function rebootNode(session, node) {
  if (session.mode === "demo") return true;
  const payload = { System: { Reboot: true } };
  const res = await authedRequest(session, `/v1/user/nodes/params?node_id=${encodeURIComponent(node.id)}`, {
    method: "PUT",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  });
  return res.ok;
}

/**
 * Tạo cặp lịch BẬT & TẮT theo ngày Dương quy đổi từ ngày Rằm / Mùng 1 Âm lịch
 * Đúng chuẩn parser `esp_rmaker_schedule.c` (ID tối đa 8 ký tự, mm là bitmask tháng 1<<(m-1))
 */
export function buildLunarDateSchedules(node, sacredDate, onMinutes, offMinutes, effect = "Halo", brightness = 85) {
  const mmMask = 1 << (sacredDate.solarMonth - 1);
  const tag = `${String(sacredDate.lunarMonth).padStart(2, "0")}${String(sacredDate.lunarDay).padStart(2, "0")}`;
  const idOn = `L${tag}ON`.slice(0, 8);
  const idOff = `L${tag}OF`.slice(0, 8);

  const existingIds = new Set((node.schedules || []).map((s) => s.id));
  const devKey = node.deviceKey || "Altar Light";

  const onEntry = {
    id: idOn,
    name: `${sacredDate.lunarDay === 15 ? "Rằm" : "Mùng 1"} T${sacredDate.lunarMonth} Bật`,
    operation: existingIds.has(idOn) ? "edit" : "add",
    info: `Âm lịch ${sacredDate.lunarDay}/${sacredDate.lunarMonth}`,
    triggers: [
      {
        dd: sacredDate.solarDay,
        mm: mmMask,
        yy: sacredDate.solarYear,
        r: false,
        m: onMinutes,
      },
    ],
    action: {
      [devKey]: {
        Power: true,
        Brightness: brightness,
        Hue: 38,
        Saturation: 90,
        Effect: effect,
      },
    },
  };

  const offEntry = {
    id: idOff,
    name: `${sacredDate.lunarDay === 15 ? "Rằm" : "Mùng 1"} T${sacredDate.lunarMonth} Tắt`,
    operation: existingIds.has(idOff) ? "edit" : "add",
    info: `Âm lịch ${sacredDate.lunarDay}/${sacredDate.lunarMonth}`,
    triggers: [
      {
        dd: sacredDate.solarDay,
        mm: mmMask,
        yy: sacredDate.solarYear,
        r: false,
        m: offMinutes,
      },
    ],
    action: {
      [devKey]: {
        Power: false,
      },
    },
  };

  return [onEntry, offEntry];
}
