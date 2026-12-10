const video = document.querySelector(".stage video");
const toggle = document.querySelector(".play-toggle");
const chapters = document.querySelector(".chapters");
const buttons = Array.from(chapters.querySelectorAll("button"));
const description = document.querySelector("#demo-description");
const reducedMotion = matchMedia("(prefers-reduced-motion: reduce)");
const mobile = matchMedia("(max-width: 600px)");
const captions = [
  "A rover plans a straight path across a patterned rug.",
  "A contact probe reveals a ridge along the planned route.",
  "The rover updates its route and drives around the ridge."
];

let hasSource = false;
let wantsPlayback = !reducedMotion.matches && !navigator.connection?.saveData;
let inView = !("IntersectionObserver" in window);
let seekTarget = null;

function loadVideo() {
  if (hasSource) return;
  hasSource = true;
  video.preload = "auto";
  video.src = mobile.matches ? video.dataset.mobile : video.dataset.desktop;
}

function setChapter(index) {
  buttons.forEach((button, i) => {
    button.setAttribute("aria-pressed", String(i === index));
  });
  description.textContent = captions[index];
}

function updateChapter() {
  if (seekTarget !== null) return;
  const index = buttons.findLastIndex(button => video.currentTime >= Number(button.dataset.time));
  setChapter(Math.max(0, index));
}

function updateToggle() {
  const playing = !video.paused && !video.ended;
  toggle.classList.toggle("is-playing", playing);
  toggle.setAttribute("aria-label", playing ? "Pause the demo" : "Play the demo");
}

async function syncPlayback() {
  if (!wantsPlayback || !inView || document.hidden) {
    video.pause();
    return;
  }
  loadVideo();
  try {
    await video.play();
  } catch {
    updateToggle();
  }
}

function applyPendingSeek() {
  if (seekTarget === null || video.readyState < HTMLMediaElement.HAVE_METADATA) return;
  video.currentTime = seekTarget;
  seekTarget = null;
}

toggle.hidden = false;
chapters.hidden = false;
toggle.addEventListener("click", () => {
  wantsPlayback = video.paused || video.ended;
  if (video.ended) video.currentTime = 0;
  syncPlayback();
});

buttons.forEach((button, index) => {
  button.addEventListener("click", () => {
    wantsPlayback = false;
    video.pause();
    seekTarget = Number(button.dataset.time) + 0.01;
    setChapter(index);
    loadVideo();
    applyPendingSeek();
  });
});

video.addEventListener("loadedmetadata", applyPendingSeek);
video.addEventListener("loadeddata", () => video.classList.add("is-ready"));
video.addEventListener("timeupdate", updateChapter);
video.addEventListener("seeked", updateChapter);
video.addEventListener("play", updateToggle);
video.addEventListener("pause", updateToggle);
video.addEventListener("ended", () => {
  wantsPlayback = false;
  updateToggle();
});
video.addEventListener("error", () => {
  video.classList.remove("is-ready");
  wantsPlayback = false;
  toggle.hidden = true;
  chapters.hidden = true;
  setChapter(0);
});
document.addEventListener("visibilitychange", syncPlayback);
reducedMotion.addEventListener("change", event => {
  if (event.matches) {
    wantsPlayback = false;
    syncPlayback();
  }
});

if ("IntersectionObserver" in window) {
  new IntersectionObserver(([entry]) => {
    inView = entry.isIntersecting && entry.intersectionRatio >= 0.5;
    syncPlayback();
  }, { threshold: [0, 0.5] }).observe(video);
} else {
  syncPlayback();
}
