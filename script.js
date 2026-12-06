const REPO = "Gr3nja/PromDock";
const $ = (id) => document.getElementById(id);
const esc = (s) => String(s).replace(/[&<>"']/g, (c) => ({ "&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;" }[c]));

/* ===== デザインのカルーセル ===== */
const CAPTIONS = {
  neon:   "ネオン　縁取りが淡く発光します。",
  dark:   "デフォルト　汎用性のある、落ち着いた配色です。",
  aurora: "オーロラ　半透明のウィジェットが壁紙の色を透かします。"
};
const carousel = $("carousel");
const slides = [...document.querySelectorAll("#ring .slide")];
const N = slides.length;
const START = slides.findIndex((s) => s.dataset.theme === "dark"); // 初期表示はダーク(中央)
const mod = (a, n) => ((a % n) + n) % n;
const reduce = matchMedia("(prefers-reduced-motion: reduce)").matches;

let pos = START;      // 連続値: 整数のとき、そのスライドが正面
let shown = -1;

/* 円周上に並べて描画。角度は周期関数なので何周回しても継ぎ目が出ない */
function render() {
  const rx = $("ring").clientWidth * 0.78, rz = 190;
  slides.forEach((s, k) => {
    const t = ((k - pos) * 2 * Math.PI) / N;
    const c = (Math.cos(t) + 1) / 2;          // 正面=1, 背面=0
    const x = Math.sin(t) * rx;
    const z = (Math.cos(t) - 1) * rz;
    const sc = 0.6 + 0.4 * c;
    s.style.transform = `translate3d(${x}px,0,${z}px) rotateY(${-Math.sin(t) * 34}deg) scale(${sc})`;
    s.style.opacity = String(0.18 + 0.82 * Math.pow(c, 0.7));
    s.style.zIndex = String(Math.round(c * 100));
    s.style.filter = c > 0.97 ? "none" : `brightness(${0.55 + 0.45 * c})`;
  });
  const idx = mod(Math.round(pos), N);
  if (idx !== shown) {
    shown = idx;
    $("caption").textContent = CAPTIONS[slides[idx].dataset.theme];
    slides.forEach((s, k) => s.setAttribute("aria-hidden", String(k !== idx)));
  }
}

/* 目標位置まで滑らかに回す */
let anim = 0;
function rotateTo(target) {
  cancelAnimationFrame(anim);
  const from = pos, dur = reduce ? 0 : 650, t0 = performance.now();
  const step = (now) => {
    const p = dur ? Math.min(1, (now - t0) / dur) : 1;
    pos = from + (target - from) * (1 - Math.pow(1 - p, 3));
    render();
    if (p < 1) anim = requestAnimationFrame(step);
  };
  anim = requestAnimationFrame(step);
}
const step = (d) => rotateTo(Math.round(pos) + d);

$("prev").addEventListener("click", () => step(-1));
$("next").addEventListener("click", () => step(1));
carousel.addEventListener("keydown", (e) => {
  if (e.key === "ArrowRight") { e.preventDefault(); step(1); }
  if (e.key === "ArrowLeft") { e.preventDefault(); step(-1); }
});

/* ドラッグ / スワイプ (マウス・タッチ共通) */
let drag = null, moved = false;
carousel.addEventListener("pointerdown", (e) => {
  if (e.pointerType === "mouse" && e.button !== 0) return;
  cancelAnimationFrame(anim);
  drag = { x: e.clientX, pos, base: Math.round(pos), id: e.pointerId };
  moved = false;
});
window.addEventListener("pointermove", (e) => {
  if (!drag || e.pointerId !== drag.id) return;
  const dx = e.clientX - drag.x;
  if (!moved && Math.abs(dx) > 6) { moved = true; carousel.classList.add("dragging"); }
  if (moved) { pos = drag.pos - dx / ($("ring").clientWidth * 0.6); render(); }
});
function endDrag(e) {
  if (!drag || e.pointerId !== drag.id) return;
  const d = drag; drag = null;
  carousel.classList.remove("dragging");
  if (!moved) return;
  let target = Math.round(pos);
  const dx = e.clientX - d.x;
  if (target === d.base && Math.abs(dx) > 30) target += dx < 0 ? 1 : -1;
  rotateTo(target);
}
window.addEventListener("pointerup", endDrag);
window.addEventListener("pointercancel", endDrag);

/* 脇のスライドをクリックで正面へ */
slides.forEach((s, i) => s.addEventListener("click", () => {
  if (moved) return;
  const base = Math.round(pos);
  let d = mod(i - base, N); if (d > N / 2) d -= N;
  if (d) rotateTo(base + d);
}));

render();
window.addEventListener("resize", render);

/* ===== リリースノート (GitHub Releases) ===== */
function inline(s) {
  return esc(s)
    .replace(/`([^`]+)`/g, "<code>$1</code>")
    .replace(/\*\*([^*]+)\*\*/g, "<b>$1</b>")
    .replace(/\[([^\]]+)\]\((https:\/\/[^)\s]+)\)/g, '<a href="$2" target="_blank" rel="noopener">$1</a>');
}
function md(body) {
  const out = []; let list = false;
  for (const raw of (body || "").split(/\r?\n/)) {
    const l = raw.trim();
    const li = l.match(/^[-*+]\s+(.*)/);
    if (li) { if (!list) { out.push("<ul>"); list = true; } out.push(`<li>${inline(li[1])}</li>`); continue; }
    if (list) { out.push("</ul>"); list = false; }
    const h = l.match(/^#{1,6}\s+(.*)/);
    if (h) out.push(`<h4>${inline(h[1])}</h4>`);
    else if (l) out.push(`<p>${inline(l)}</p>`);
  }
  if (list) out.push("</ul>");
  return out.join("");
}
const size = (b) => (b >= 1048576 ? `${(b / 1048576).toFixed(1)} MB` : `${Math.max(1, Math.round(b / 1024))} KB`);
function downloads(r) {
  const assets = (r.assets || []).slice().sort((a, b) => /\.exe$/i.test(b.name) - /\.exe$/i.test(a.name));
  const btns = assets.map((a) =>
    `<a class="dl" href="${esc(a.browser_download_url)}"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4v11M7 11l5 5 5-5M5 20h14"/></svg>${esc(a.name)}<small>${size(a.size)}</small></a>`);
  if (!btns.length && r.zipball_url) {
    btns.push(`<a class="dl" href="${esc(r.zipball_url)}"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4v11M7 11l5 5 5-5M5 20h14"/></svg>ソースコード (zip)</a>`);
  }
  return `<div class="dls">${btns.join("")}</div>`;
}
function releaseHtml(r, i) {
  const date = r.published_at ? new Date(r.published_at).toLocaleDateString("ja-JP") : "";
  const title = r.name && r.name !== r.tag_name ? r.name : "";
  const body = i === 0 ? md(r.body) : "";   // 更新内容の表示は最新版のみ
  return `<article>
    <div class="rel-meta"><b>${esc(r.tag_name)}</b><time>${esc(date)}</time></div>
    <div class="rel-body">${title ? `<h3>${esc(title)}</h3>` : ""}${body}${downloads(r)}</div>
  </article>`;
}
(async () => {
  const box = $("releaseList");
  try {
    const res = await fetch(`https://api.github.com/repos/${REPO}/releases?per_page=10`);
    if (!res.ok) throw new Error(res.status);
    const list = (await res.json()).filter((r) => !r.draft).slice(0, 4); // 最新4件のみ
    box.innerHTML = list.length
      ? list.map(releaseHtml).join("")
      : '<p class="muted">公開されたリリースはまだありません。</p>';
  } catch {
    box.innerHTML = '<p class="muted">リリースノートを取得できませんでした。下のリンクから GitHub でご確認ください。</p>';
  }
})();
