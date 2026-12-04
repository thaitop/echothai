// Thai install dialog around ESP Web Tools' flash(). flash() owns chip
// detection, writing and reset; this file owns the UI. The manifest
// (flasher.json) and the firmware files are written next to this page by
// assemble.py from the latest release (.github/workflows/pages-flasher.yml).
const FLASH_MODULE = "https://esm.sh/esp-web-tools@10.5.2/dist/flash.js?deps=esptool-js@0.7.1";

const dialog = document.getElementById("flash-dialog");
const view = dialog.querySelector("[data-view]");
const card = document.querySelector("[data-flash]");
const device = { manifest: "flasher.json", name: card.dataset.name };
let busy = false;

const ERRORS = {
  failed_initialize: {
    title: "เชื่อมต่อเครื่องไม่ได้",
    hint: "ถอดสายแล้วเสียบใหม่ ปิดโปรแกรมอื่นที่อาจใช้พอร์ตนี้อยู่ แล้วลองอีกครั้ง",
  },
  not_supported: {
    title: "เครื่องนี้ไม่ใช่ E-Ink4-Plus",
    hint: null, // filled in with the detected chip
  },
  failed_firmware_download: {
    title: "ดาวน์โหลดไฟล์เฟิร์มแวร์ไม่สำเร็จ",
    hint: "ตรวจการเชื่อมต่ออินเทอร์เน็ต แล้วลองอีกครั้ง",
  },
  write_failed: {
    title: "เขียนเฟิร์มแวร์ไม่สำเร็จ",
    hint: "เครื่องยังกู้ได้ อย่าเพิ่งถอดสาย กดลองอีกครั้งเพื่อติดตั้งใหม่",
  },
};

function render(html) {
  view.innerHTML = html;
  const focus = view.querySelector("[autofocus]") || view.querySelector("button");
  if (focus) focus.focus();
}

function escapeText(text) {
  const span = document.createElement("span");
  span.textContent = String(text);
  return span.innerHTML;
}

function showConfirm() {
  render(`
    <h2>ติดตั้งลง ${device.name}</h2>
    <p>เมื่อกดเริ่ม browser จะให้เลือกพอร์ต เลือกรายการที่เป็นเครื่องของคุณ แล้วกด เชื่อมต่อ</p>
    <p class="fd-note">การตั้งค่าและหนังสือในเครื่องยังอยู่ครบ เครื่องจะรีสตาร์ทเองเมื่อเสร็จ</p>
    <div class="fd-actions">
      <button class="btn btn-outline" data-action="close">ยกเลิก</button>
      <button class="btn" data-action="start" autofocus>เลือกพอร์ตและเริ่ม</button>
    </div>`);
}

const STEPS = [
  ["initializing", "เชื่อมต่อเครื่อง"],
  ["preparing", "ดาวน์โหลดไฟล์เฟิร์มแวร์"],
  ["writing", "เขียนเฟิร์มแวร์"],
];

function showProgress(state, percent) {
  const current = STEPS.findIndex(([id]) => id === state);
  const items = STEPS.map(([id, label], i) => {
    const status = i < current ? "done" : i === current ? "active" : "todo";
    const extra = id === "writing" && status === "active" ? ` <span class="fd-pct">${percent}%</span>` : "";
    return `<li class="fd-step is-${status}">${label}${extra}</li>`;
  }).join("");
  render(`
    <h2>กำลังติดตั้งลง ${device.name}</h2>
    <ol class="fd-steps">${items}</ol>
    <div class="fd-bar" role="progressbar" aria-label="ความคืบหน้า" aria-valuemin="0" aria-valuemax="100"
      aria-valuenow="${percent}"><span style="width: ${percent}%"></span></div>
    <p class="fd-warn">ห้ามถอดสายและห้ามปิดหน้านี้จนกว่าจะเสร็จ</p>`);
}

function updatePercent(percent) {
  const bar = view.querySelector(".fd-bar");
  const pct = view.querySelector(".fd-pct");
  if (!bar || !pct) return false;
  bar.setAttribute("aria-valuenow", percent);
  bar.firstElementChild.style.width = `${percent}%`;
  pct.textContent = `${percent}%`;
  return true;
}

function showDone() {
  render(`
    <h2>ติดตั้งเสร็จแล้ว</h2>
    <p>${device.name} กำลังรีสตาร์ทเข้า EchoThai ถอดสายได้เมื่อเครื่องแสดงหน้า Home</p>
    <ol class="fd-next">
      <li>Settings → General → Language เลือก <strong>ไทย</strong></li>
      <li>ตั้งเวลาที่ Settings → General → Clock</li>
    </ol>
    <div class="fd-actions">
      <button class="btn" data-action="close" autofocus>เสร็จแล้ว</button>
    </div>`);
}

function showError(code, detail, chip) {
  const known = ERRORS[code] || { title: "ติดตั้งไม่สำเร็จ", hint: "ถอดสายแล้วเสียบใหม่ แล้วลองอีกครั้ง" };
  const hint =
    code === "not_supported"
      ? `เครื่องที่เสียบเป็น <span class="nb">${escapeText(chip || "ชิปรุ่นอื่น")}</span> แต่ EchoThai ติดตั้งได้เฉพาะ E-Ink4-Plus <span class="nb">(ESP32-S31)</span>`
      : known.hint;
  render(`
    <h2>${known.title}</h2>
    <p>${hint}</p>
    ${detail ? `<details class="fd-detail"><summary>รายละเอียดสำหรับแจ้งปัญหา</summary><code>${escapeText(detail)}</code></details>` : ""}
    <div class="fd-actions">
      <button class="btn btn-outline" data-action="close">ปิด</button>
      <button class="btn" data-action="start" autofocus>ลองอีกครั้ง</button>
    </div>`);
}

async function runFlash() {
  let port;
  try {
    port = await navigator.serial.requestPort();
  } catch {
    showConfirm(); // picker dismissed: stay on the first step
    return;
  }

  busy = true;
  let reported = false;
  showProgress("initializing", 0);
  try {
    const [{ flash }, manifest] = await Promise.all([
      import(FLASH_MODULE),
      fetch(device.manifest).then((r) => r.json()),
    ]);
    await flash(
      (event) => {
        if (event.state === "writing") {
          const percent = event.details.percentage;
          if (!updatePercent(percent)) showProgress("writing", percent);
        } else if (event.state === "initializing" || event.state === "preparing") {
          const step = STEPS.findIndex(([id]) => id === event.state) + (event.details.done ? 1 : 0);
          showProgress(STEPS[step][0], 0);
        } else if (event.state === "finished") {
          busy = false;
          showDone();
        } else if (event.state === "error") {
          busy = false;
          reported = true;
          showError(event.details.error, event.message, event.chipFamily);
        }
      },
      port,
      device.manifest,
      manifest,
      false,
    );
  } catch (err) {
    busy = false;
    // flash() resets the device after reporting an error; a failure there
    // must not replace the specific message already shown.
    if (!reported) showError("unknown", err && err.message);
  }
}

dialog.addEventListener("click", (event) => {
  const action = event.target.closest("[data-action]")?.dataset.action;
  if (action === "close") dialog.close();
  if (action === "start") runFlash();
});
// Esc and the close event must not interrupt a running write.
dialog.addEventListener("cancel", (event) => {
  if (busy) event.preventDefault();
});
window.addEventListener("beforeunload", (event) => {
  if (busy) event.preventDefault();
});

const button = card.querySelector("[data-flash-start]");
if ("serial" in navigator && window.isSecureContext) {
  button.addEventListener("click", () => {
    showConfirm();
    dialog.showModal();
  });
} else {
  button.hidden = true;
  card.querySelector("[data-flash-unsupported]").hidden = false;
}

const RELEASES_URL = "https://github.com/thaitop/echothai/releases";

function el(tag, className, text) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

// Split text on **bold** pairs. An unpaired ** stays as text.
function inlineSegments(text) {
  const segments = [];
  let rest = text;
  for (;;) {
    const open = rest.indexOf("**");
    const close = open < 0 ? -1 : rest.indexOf("**", open + 2);
    if (close < 0) break;
    if (open > 0) segments.push({ text: rest.slice(0, open), bold: false });
    segments.push({ text: rest.slice(open + 2, close), bold: true });
    rest = rest.slice(close + 2);
  }
  if (rest || segments.length === 0) segments.push({ text: rest, bold: false });
  return segments;
}

// Release text is placed with textContent only; **bold** becomes <strong>.
function richText(tag, text) {
  const node = el(tag);
  for (const segment of inlineSegments(text)) {
    node.append(segment.bold ? el("strong", "", segment.text) : document.createTextNode(segment.text));
  }
  return node;
}

function notesList(notes) {
  const list = el("ul");
  for (const note of notes) {
    const item = richText("li", note.text);
    if (note.items.length) {
      const sub = el("ul");
      for (const text of note.items) sub.append(richText("li", text));
      item.append(sub);
    }
    list.append(item);
  }
  return list;
}

// "2026-12-01" -> "1 ธ.ค. 2026" (Gregorian year).
function formatThaiDate(isoDate) {
  return new Date(`${isoDate}T00:00:00`).toLocaleDateString("th-TH", {
    day: "numeric",
    month: "short",
    year: "numeric",
    calendar: "gregory",
  });
}

// Release number, size, date and what's new in the hero and on the card, the
// SD-card download and the release's license file. Without a manifest (no release yet,
// or a local preview) the install button stays and fails with a download error.
fetch(device.manifest)
  .then((r) => (r.ok ? r.json() : Promise.reject(r.status)))
  .then((m) => {
    const date = m.date ? formatThaiDate(m.date) : "";
    document.querySelector("[data-release]").textContent = date ? `${m.version} · ${date}` : m.version;
    const box = card.querySelector("[data-release-info]");
    const meta = [m.size ? `${(m.size / 1048576).toFixed(1)} MB` : "", date].filter(Boolean).join(" · ");
    box.append(el("p", "release-title", `EchoThai ${m.version}`));
    if (meta) box.append(el("p", "release-meta", meta));
    if (Array.isArray(m.notes) && m.notes.length) {
      box.append(el("p", "release-heading", "มีอะไรใหม่"), notesList(m.notes));
    }
    const link = el("a", "release-link", "ดูรุ่นก่อนหน้า");
    link.href = RELEASES_URL;
    box.append(link);
    box.hidden = false;
    if (m.license) {
      const link = document.querySelector("[data-license-link]");
      link.href = m.license;
      link.hidden = false;
    }
    if (m.firmware) {
      card.querySelector("[data-sd-download]").href = m.firmware;
      card.querySelector("[data-sd]").hidden = false;
    }
  })
  .catch(() => {});
