// Sample players. The dot columns are each clip's real loudness (80 bins,
// 0-9, measured with ffmpeg); the lit copy is clipped to the play position,
// and the sentence being spoken gets the same box as on the device.
const NS = "http://www.w3.org/2000/svg";
const COLS = 80;
const W = 800;
const H = 160;
const ROW = H / 9.5;

function waveSvg(levels, className) {
  const svg = document.createElementNS(NS, "svg");
  svg.setAttribute("viewBox", `0 0 ${W} ${H}`);
  svg.setAttribute("class", className);
  svg.setAttribute("aria-hidden", "true");
  const colWidth = W / COLS;
  [...levels].forEach((digit, col) => {
    const count = Math.max(1, Number(digit));
    for (let k = 0; k < count; k++) {
      const offset = k - (count - 1) / 2;
      const dot = document.createElementNS(NS, "circle");
      dot.setAttribute("cx", (col + 0.5) * colWidth);
      dot.setAttribute("cy", H / 2 + offset * ROW);
      dot.setAttribute("r", digit === "0" ? 1.4 : 4.6 * (1 - Math.abs(offset) / 10));
      svg.append(dot);
    }
  });
  return svg;
}

function clock(seconds) {
  const s = Math.max(0, Math.round(seconds));
  return `${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")}`;
}

const players = [];

for (const player of document.querySelectorAll("[data-player]")) {
  const audio = player.querySelector("audio[data-sample]");
  const button = player.querySelector("[data-play]");
  const wave = player.querySelector(".wave");
  const time = player.querySelector("[data-time]");
  const sentences = [...player.querySelectorAll("[data-at]")];
  const playLabel = button.getAttribute("aria-label");
  const duration = () => (Number.isFinite(audio.duration) ? audio.duration : Number(player.dataset.duration));

  const levels = wave.dataset.levels;
  wave.append(waveSvg(levels, "wave-dim"), waveSvg(levels, "wave-lit"));
  const seek = document.createElement("input");
  seek.type = "range";
  seek.className = "wave-seek";
  seek.min = "0";
  seek.max = "1000";
  seek.value = "0";
  seek.setAttribute("aria-label", `ตำแหน่งเสียง: ${playLabel.replace(/^เล่น/, "")}`);
  wave.append(seek);

  let frame = 0;
  const show = () => {
    const now = audio.currentTime;
    const total = duration();
    const p = total ? Math.min(1, now / total) : 0;
    player.style.setProperty("--p", p.toFixed(4));
    seek.value = String(Math.round(p * 1000));
    seek.setAttribute("aria-valuetext", `${clock(now)} จาก ${clock(total)}`);
    const started = !audio.paused || now > 0;
    let active = null;
    if (started && !audio.ended) {
      for (const s of sentences) if (Number(s.dataset.at) <= now) active = s;
    }
    for (const s of sentences) s.classList.toggle("is-reading", s === active);
    time.textContent = started && !audio.ended ? `${clock(now)} / ${clock(total)}` : clock(total);
  };
  const loop = () => {
    show();
    frame = audio.paused ? 0 : requestAnimationFrame(loop);
  };
  const setPlaying = (playing) => {
    player.classList.toggle("is-playing", playing);
    button.setAttribute("aria-label", playing ? playLabel.replace(/^เล่น/, "หยุด") : playLabel);
  };

  audio.addEventListener("play", () => {
    for (const other of players) if (other !== audio) other.pause();
    setPlaying(true);
    if (!frame) frame = requestAnimationFrame(loop);
  });
  audio.addEventListener("pause", () => {
    setPlaying(false);
    show();
  });
  audio.addEventListener("ended", () => {
    setPlaying(false);
    audio.currentTime = 0;
    show();
  });
  audio.addEventListener("loadedmetadata", show);
  audio.addEventListener("seeked", show);

  button.addEventListener("click", () => {
    if (audio.paused || audio.ended) audio.play().catch(() => setPlaying(false));
    else audio.pause();
  });
  seek.addEventListener("input", () => {
    audio.currentTime = (Number(seek.value) / 1000) * duration();
    show();
  });

  players.push(audio);
  player.classList.add("is-ready");
  show();
}
