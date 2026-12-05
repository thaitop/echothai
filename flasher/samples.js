// Sample clips: one plays at a time; the hero button plays or pauses the first.
const samples = [...document.querySelectorAll("audio[data-sample]")];
const first = samples[0];
const button = document.querySelector("[data-play-first]");
const label = button?.querySelector("[data-play-label]");
const playText = label?.textContent;

for (const audio of samples) {
  audio.addEventListener("play", () => {
    for (const other of samples) if (other !== audio) other.pause();
  });
}

if (first && button) {
  const show = () => {
    const playing = !first.paused && !first.ended;
    button.classList.toggle("is-playing", playing);
    label.textContent = playing ? "หยุด" : playText;
  };
  for (const event of ["play", "pause", "ended"]) first.addEventListener(event, show);
  button.addEventListener("click", () => {
    if (first.paused || first.ended) first.play().catch(show);
    else first.pause();
  });
}
