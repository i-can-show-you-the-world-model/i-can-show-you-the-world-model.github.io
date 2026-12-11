const video = document.querySelector(".stage video");
const toggle = document.querySelector(".play-toggle");
const reducedMotion = matchMedia("(prefers-reduced-motion: reduce)");
const mobile = matchMedia("(max-width: 600px)");
let wantsPlayback = !reducedMotion.matches && !navigator.connection?.saveData;
let inView = false;

function updateToggle() {
  toggle.classList.toggle("is-playing", !video.paused);
  toggle.setAttribute("aria-label", video.paused ? "Play animation" : "Pause animation");
}

function syncPlayback() {
  if (!inView || document.hidden || !wantsPlayback) {
    video.pause();
    return;
  }
  if (!video.hasAttribute("src")) {
    video.src = mobile.matches ? video.dataset.mobile : video.dataset.desktop;
  }
  video.play().catch(updateToggle);
}

toggle.hidden = false;
toggle.addEventListener("click", () => {
  wantsPlayback = video.paused;
  syncPlayback();
});
video.addEventListener("playing", () => {
  video.classList.add("is-ready");
  updateToggle();
});
video.addEventListener("pause", updateToggle);
video.addEventListener("error", () => {
  video.classList.remove("is-ready");
  wantsPlayback = false;
  toggle.hidden = true;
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
    inView = entry.isIntersecting;
    syncPlayback();
  }).observe(video);
} else {
  inView = true;
  syncPlayback();
}
