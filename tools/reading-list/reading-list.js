import { lookupOnlyPapers, starterPapers } from "./starter-papers.js?v=6";

const $ = (id) => document.getElementById(id);
const sharedBoard = location.hostname === "i-can-show-you-the-world-model.github.io" ||
  new URLSearchParams(location.search).get("board") === "shared";
const boardApi = "https://gonrnjyrpsxguzblvvkb.supabase.co/functions/v1/reading-board";
const storageKey = "rss-2027-reading-list-preview";
const themeColors = new Map([
  ["Active perception and exploration", "#087348"],
  ["In-context world models", "#7045a4"],
  ["Contextual policy adaptation", "#aa521c"]
]);
let papers = JSON.parse(localStorage.getItem(storageKey) || "[]");
const pageSize = 6;
let visibleLimit = pageSize;

function arxivId(link) {
  try {
    const url = new URL(link);
    if (!["arxiv.org", "www.arxiv.org", "export.arxiv.org"].includes(url.hostname)) return "";
    return url.pathname.match(/^\/(?:abs|pdf|html)\/((?:\d{4}\.\d{4,5}|[a-z.-]+\/\d{7}))(?:v\d+)?(?:\.pdf)?\/?$/i)?.[1].toLowerCase() || "";
  } catch {
    return "";
  }
}
function canonicalLink(link) {
  const id = arxivId(link);
  if (id) return `arxiv:${id}`;
  const url = new URL(link);
  for (const key of [...url.searchParams.keys()]) {
    if (/^utm_/i.test(key)) url.searchParams.delete(key);
  }
  url.searchParams.sort();
  return url.host.toLowerCase().replace(/^www\./, "") + url.pathname.replace(/\/$/, "") + url.search;
}
const normalizeTitle = (title) => title.normalize("NFKC").toLowerCase().replace(/[^\p{L}\p{N}]/gu, "");

// Retire existing copies of the former example once per browser.
const removedExampleKey = storageKey + "-wiggle-retired";
if (!localStorage.getItem(removedExampleKey)) {
  papers = papers.map(paper => arxivId(paper.link) === "2604.22102" ? { ...paper, archived: true } : paper);
  try {
    localStorage.setItem(storageKey, JSON.stringify(papers));
    localStorage.setItem(removedExampleKey, "1");
  } catch {
    // Keep it archived for the current page even if storage is unavailable.
  }
}
function collection() {
  if (sharedBoard) return papers;
  const starters = new Set(starterPapers.map(paper => canonicalLink(paper.link)));
  const suggestions = papers.filter(paper => {
    const key = canonicalLink(paper.link);
    return !paper.archived && !starters.has(key);
  });
  return [...suggestions, ...starterPapers];
}
function boardPaper(row) {
  return { ...row, link: "https://arxiv.org/abs/" + row.arxiv_id };
}
async function loadSharedBoard() {
  $("board-status").textContent = "Loading the reading collection…";
  try {
    const response = await fetch(boardApi);
    if (!response.ok) throw new Error("Board request failed");
    papers = (await response.json()).map(boardPaper);
    $("board-status").textContent = "";
    draw();
  } catch {
    $("board-status").textContent = "The shared collection is temporarily unavailable. Refresh to try again.";
  }
}
// All entries have an arXiv ID. Its date prefix and monthly sequence give
// chronological first-posting order for modern IDs, without extra API requests.
function publicationOrder(paper) {
  const id = paper.arxiv_id || arxivId(paper.link);
  const modern = id.match(/^(\d{2})(\d{2})\.(\d+)$/);
  if (modern) return (2000 + Number(modern[1])) * 10000000 +
    Number(modern[2]) * 100000 + Number(modern[3]);

  const legacy = id.match(/\/(\d{2})(\d{2})(\d{3})$/);
  if (!legacy) return 0;
  const year = Number(legacy[1]);
  return (year >= 91 ? 1900 + year : 2000 + year) * 10000000 +
    Number(legacy[2]) * 100000;
}

function resetBoardView() {
  visibleLimit = pageSize;
  draw();
}
function draw() {
  $("board").replaceChildren();
  const query = $("board-topic").value.trim().toLowerCase();
  const filters = [...$("theme-filters").querySelectorAll("input")];
  const checkedThemes = new Set(filters.filter(box => box.checked).map(box => box.value));
  const visible = collection().filter(paper =>
    (checkedThemes.size === filters.length || paper.themes.some(theme => checkedThemes.has(theme))) &&
    (!query || paper.topics.some(topic => topic.toLowerCase().includes(query)))
  );
  const sort = $("board-sort").value;
  if (sort !== "added") {
    const direction = sort === "published-asc" ? 1 : -1;
    visible.sort((a, b) => direction * (publicationOrder(a) - publicationOrder(b)));
  }
  const page = visible.slice(0, visibleLimit);
  $("board-count").textContent = `Showing ${page.length} of ${visible.length} papers`;
  $("board-more").hidden = page.length >= visible.length;
  if (!visible.length) $("board").textContent = "No papers match these filters.";
  for (const paper of page) {
    const card = document.createElement("article");
    card.className = "paper";
    const colors = [...new Set(paper.themes.map(theme => themeColors.get(theme)).filter(Boolean))];
    if (colors.length) card.style.setProperty("--paper-accent", colors[0]);
    if (colors.length > 1) card.style.setProperty("--paper-edge", `linear-gradient(120deg, ${colors.join(", ")})`);
    const heading = document.createElement("h4");
    const link = document.createElement("a");
    link.href = paper.project || paper.link;
    link.textContent = paper.title;
    link.title = paper.title;
    heading.append(link);
    card.append(heading);
    const names = paper.authors.split(/[,;]/).map(name => name.trim()).filter(Boolean);
    const byline = names.length > 1 ? names[0] + " et al." : names[0] || "Author not provided";
    for (const [value, className] of [[byline, "byline"], [paper.topics[0], "tags"]]) {
      if (!value) continue;
      const line = document.createElement("p");
      line.className = className;
      line.textContent = value;
      card.append(line);
    }
    $("board").append(card);
  }
}

function checkbox(container, value, { color, checked = false } = {}) {
  const label = document.createElement("label");
  const box = document.createElement("input");
  box.type = "checkbox";
  box.value = value;
  box.defaultChecked = checked;
  const text = document.createElement("span");
  text.textContent = value;
  label.append(box, text);
  if (container.id === "topics") label.className = "topic-chip";
  if (color) {
    label.className = "theme-checkbox";
    label.style.setProperty("--theme-color", color);
  }
  container.append(label);
}
for (const element of document.querySelectorAll(".themes h3")) {
  const name = element.textContent.trim();
  const color = themeColors.get(name);
  checkbox($("reading-themes"), name, { color });
  checkbox($("theme-filters"), name, { color, checked: true });
}
const topics = [...document.querySelectorAll(".topics-list li")].map(element => element.textContent.trim());
for (const topic of topics) checkbox($("topics"), topic);

function suggestBoardTopics() {
  const panel = $("board-topic-options");
  const query = $("board-topic").value.trim().toLowerCase();
  panel.replaceChildren();
  const matches = topics.filter(topic => topic.toLowerCase().includes(query)).slice(0, 6);
  panel.hidden = !matches.length;
  for (const topic of matches) {
    const option = document.createElement("button");
    option.type = "button";
    option.textContent = topic;
    option.addEventListener("click", () => {
      $("board-topic").value = topic;
      $("board-topic").focus();
      panel.hidden = true;
      resetBoardView();
    });
    panel.append(option);
  }
}
$("board-topic").addEventListener("focus", suggestBoardTopics);
$("board-topic").addEventListener("input", () => {
  suggestBoardTopics();
  resetBoardView();
});
$("board-topic").addEventListener("keydown", event => {
  if (event.key === "Escape") $("board-topic-options").hidden = true;
});
document.addEventListener("focusin", event => {
  if (event.target !== $("board-topic") && !$("board-topic-options").contains(event.target)) {
    $("board-topic-options").hidden = true;
  }
});
function setExpanded(expanded) {
  for (const id of ["suggest-more", "find-link", "fill-title"]) $(id).hidden = !expanded;
}
for (const id of ["paper-title", "link"]) $(id).addEventListener("focus", () => setExpanded(true));
setExpanded(false);

function filterTopics() {
  const query = $("topic-search").value.trim().toLowerCase();
  let visible = 0;
  for (const label of $("topics").children) {
    label.hidden = !label.textContent.toLowerCase().includes(query) && !label.querySelector("input").checked;
    if (!label.hidden) visible++;
  }
  $("topic-empty").hidden = visible > 0;
}
$("topic-search").addEventListener("input", filterTopics);
let currentLookup;
let resolvedPaper;
function applyPaper(paper) {
  resolvedPaper = paper;
  $("paper-title").value = paper.title;
  $("link").value = paper.link;
  if (paper.project && !$("project").value) $("project").value = paper.project;
  $("matches").replaceChildren();
  $("lookup-status").textContent = paper.authors || "Paper details filled in.";
}
async function readPapers(response) {
  const contentType = response.headers.get("content-type") || "";
  if (contentType.includes("application/json")) {
    const body = await response.json();
    return (body.data || []).flatMap(paper => {
      const id = arxivId("https://arxiv.org/abs/" + paper.externalIds?.ArXiv);
      return id ? [{ title: paper.title, link: "https://arxiv.org/abs/" + id,
        authors: (paper.authors || []).map(author => author.name).join(", ") }] : [];
    });
  }
  if (contentType.includes("text/html")) {
    const page = new DOMParser().parseFromString(await response.text(), "text/html");
    const title = page.querySelector("meta[name=citation_title]")?.content;
    const id = arxivId("https://arxiv.org/abs/" + page.querySelector("meta[name=citation_arxiv_id]")?.content);
    const authors = [...page.querySelectorAll("meta[name=citation_author]")].map(author => {
      const [last, first] = author.content.split(", ");
      return first ? first + " " + last : last;
    });
    return title && id ? [{ title, link: "https://arxiv.org/abs/" + id, authors: authors.join(", ") }] : [];
  }
  const feed = new DOMParser().parseFromString(await response.text(), "application/xml");
  if (feed.querySelector("parsererror")) throw new Error();
  return [...feed.querySelectorAll("entry")].flatMap(entry => {
    const id = arxivId(entry.querySelector("id")?.textContent);
    if (!id) return [];
    return [{
      title: entry.querySelector("title").textContent.replace(/\s+/g, " ").trim(),
      link: "https://arxiv.org/abs/" + id,
      authors: [...entry.querySelectorAll("author > name")].map(author => author.textContent).join(", ")
    }];
  });
}
async function findPapers(mode, query, signal) {
  const knownPaper = [resolvedPaper, ...starterPapers, ...lookupOnlyPapers].filter(Boolean).find(paper => mode === "id"
    ? arxivId(paper.link) === query && paper.authors
    : [paper.title, paper.shortTitle].some(title => title && normalizeTitle(title) === normalizeTitle(query)));
  if (knownPaper) return [knownPaper];
  const response = await fetch((sharedBoard ? boardApi : "/api/arxiv") + "?" + new URLSearchParams({ [mode]: query }), { signal });
  if (!response.ok) throw new Error("Paper lookup failed");
  return readPapers(response);
}
async function lookup(mode) {
  const query = mode === "id" ? arxivId($("link").value.trim()) : $("paper-title").value.trim();
  $("matches").replaceChildren();
  if (!query) {
    $("lookup-status").textContent = mode === "id" ? "Enter a valid arXiv link." : "Enter a paper title.";
    return;
  }
  currentLookup?.abort();
  const request = new AbortController();
  currentLookup = request;
  $("lookup-status").textContent = "Searching arXiv…";
  try {
    const results = await findPapers(mode, query, request.signal);
    if (request.signal.aborted) return;
    if (results.length === 1) {
      applyPaper(results[0]);
      return;
    }
    $("lookup-status").textContent = results.length ? "Choose the matching paper." : "No arXiv match. You can enter the link yourself.";
    for (const paper of results) {
      const button = document.createElement("button");
      button.type = "button";
      button.textContent = paper.title + (paper.authors ? " · " + paper.authors : "");
      button.addEventListener("click", () => applyPaper(paper));
      $("matches").append(button);
    }
  } catch {
    if (!request.signal.aborted) {
      const status = $("lookup-status");
      const search = document.createElement("a");
      search.href = mode === "id"
        ? "https://arxiv.org/abs/" + query
        : "https://arxiv.org/search/?" + new URLSearchParams({ query, searchtype: "title" });
      search.textContent = mode === "id" ? "Open the paper on arXiv" : "Search directly on arXiv";
      search.target = "_blank";
      search.rel = "noopener noreferrer";
      status.replaceChildren("Live lookup is unavailable. ", search, " or retry in a moment.");
    }
  }
}
$("theme-filters").addEventListener("change", resetBoardView);
$("board-sort").addEventListener("change", resetBoardView);
$("board-more").addEventListener("click", () => {
  const firstNew = visibleLimit;
  visibleLimit += pageSize;
  draw();
  $("board").children[firstNew]?.querySelector("a")?.focus({ preventScroll: true });
});
$("find-link").addEventListener("click", () => lookup("title"));
$("fill-title").addEventListener("click", () => lookup("id"));
$("suggest").addEventListener("submit", async (event) => {
  event.preventDefault();
  const link = $("link").value.trim();
  const paperId = arxivId(link);
  const status = $("form-status");
  const project = $("project").value.trim();
  const add = $("add-paper");
  if (add.disabled) return;
  if (!paperId || !/^https?:\/\//i.test(link)) {
    status.textContent = "Enter an arXiv abstract, PDF, or HTML link.";
    return;
  }
  if (project && !/^https?:\/\//i.test(project)) {
    status.textContent = "Enter an HTTP or HTTPS project page link.";
    return;
  }
  if (collection().some(paper => arxivId(paper.link) === paperId)) {
    status.textContent = "That title or link is already on the reading list.";
    return;
  }
  const selected = (id) => [...$(id).querySelectorAll("input:checked")].map(input => input.value);
  if (!selected("reading-themes").length) {
    status.textContent = "Select at least one workshop theme.";
    $("reading-themes").querySelector("input").focus();
    return;
  }
  currentLookup?.abort();
  add.disabled = true;
  if (sharedBoard) {
    status.textContent = "Checking the paper and adding it to the shared collection…";
    try {
      const response = await fetch(boardApi, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ id: paperId, project: project || null, themes: selected("reading-themes"), topics: selected("topics") })
      });
      const result = await response.json();
      if (!response.ok) {
        status.textContent = result.error || "Could not add this paper.";
        return;
      }
      papers = [boardPaper(result), ...papers.filter(paper => paper.arxiv_id !== result.arxiv_id)];
      resetSuggestion(event.target);
      draw();
    } catch {
      status.textContent = "The shared collection is temporarily unavailable. Please try again.";
    } finally {
      add.disabled = false;
    }
    return;
  }
  status.textContent = "Checking the title and authors on arXiv…";
  let metadata;
  try {
    const results = await findPapers("id", paperId);
    metadata = results.find(paper => arxivId(paper.link) === paperId && paper.authors?.trim());
  } catch {
    status.textContent = "Couldn’t verify the authors right now. Try again in a moment.";
    return;
  } finally {
    add.disabled = false;
  }
  if (arxivId($("link").value.trim()) !== paperId) {
    status.textContent = "The arXiv link changed. Submit again to check the new link.";
    return;
  }
  if (!metadata) {
    status.textContent = "No author metadata found. Check the arXiv link and try again.";
    return;
  }
  if (collection().some(paper => normalizeTitle(paper.title) === normalizeTitle(metadata.title))) {
    status.textContent = "That paper is already on the reading list.";
    return;
  }
  const themes = selected("reading-themes");
  if (!themes.length) {
    status.textContent = "Select at least one workshop theme.";
    $("reading-themes").querySelector("input").focus();
    return;
  }
  const paper = { title: metadata.title, link: metadata.link, authors: metadata.authors,
    project: project || metadata.project, themes, topics: selected("topics") };
  const next = [paper, ...papers];
  try {
    localStorage.setItem(storageKey, JSON.stringify(next));
  } catch {
    status.textContent = "Your browser could not save the suggestion.";
    return;
  }
  papers = next;
  resetSuggestion(event.target);
  draw();
});
function resetSuggestion(form) {
  currentLookup?.abort();
  resolvedPaper = undefined;
  form.reset();
  filterTopics();
  for (const box of $("theme-filters").querySelectorAll("input")) box.checked = true;
  $("board-topic").value = "";
  $("board-sort").value = "added";
  visibleLimit = pageSize;
  setExpanded(false);
  $("lookup-status").textContent = "";
  $("matches").replaceChildren();
  $("form-status").textContent = "Added to the reading list.";
}
if (sharedBoard) {
  papers = [];
  loadSharedBoard();
} else {
  draw();
}
