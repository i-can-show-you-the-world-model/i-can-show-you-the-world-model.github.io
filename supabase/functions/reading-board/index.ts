const origins = new Set([
  "https://i-can-show-you-the-world-model.github.io",
  "http://localhost:8142",
  "http://127.0.0.1:8142"
]);
const themes = new Set(["Active perception and exploration", "In-context world models", "Contextual policy adaptation"]);
const topics = new Set([
  "Active perception", "Active tactile sensing", "Next-best-view selection", "Information gain and exploration",
  "Multimodal sensor fusion", "Learning from demonstrations", "Learning from observation and video",
  "Learning from interaction", "In-context world models", "Action-conditioned prediction",
  "Predictive uncertainty and calibration", "Online system identification", "Test-time learning and adaptation",
  "Test-time policy steering", "Policy memory and retrieval", "Vision-language-action models",
  "Agentic robotics and tool use", "Scaling vision-language models and test-time inference",
  "3D scene understanding", "Contact-rich manipulation", "Failure detection and recovery", "Closed-loop evaluation"
]);
const idPattern = /^(?:\d{4}\.\d{4,5}|[a-z.-]+\/\d{7})$/;
const table = Deno.env.get("SUPABASE_URL") + "/rest/v1/reading_papers";
const key = Deno.env.get("SUPABASE_SERVICE_ROLE_KEY")!;
const dbHeaders = { apikey: key, Authorization: "Bearer " + key, "Content-Type": "application/json" };

function tags(value: unknown, options: Set<string>, required = false): value is string[] {
  return Array.isArray(value) && (!required || value.length > 0) &&
    value.length <= options.size && value.every(tag => typeof tag === "string" && options.has(tag));
}

async function arxiv(params: Record<string, string>) {
  const response = await fetch("https://export.arxiv.org/api/query?" + new URLSearchParams(params), {
    signal: AbortSignal.timeout(9000)
  });
  if (!response.ok) throw new Error("arXiv lookup failed");
  return response.text();
}

// Read arXiv's XML with an XML parser on the server before storing metadata.
import { XMLParser } from "npm:fast-xml-parser@5.12.1";
const arxivXml = new XMLParser({ parseTagValue: false });
async function metadata(id: string) {
  const xml = await arxiv({ id_list: id, max_results: "1" });
  const feed = arxivXml.parse(xml).feed as Record<string, unknown>;
  const entry = (Array.isArray(feed?.entry) ? feed.entry[0] : feed?.entry) as Record<string, unknown> | undefined;
  if (!entry || typeof entry.title !== "string" || typeof entry.id !== "string") return null;
  const returnedId = new URL(entry.id).pathname.slice(5).replace(/v\d+$/, "");
  if (returnedId !== id) return null;
  const authors = (Array.isArray(entry.author) ? entry.author : [entry.author])
    .map(author => (author as {name?: string} | undefined)?.name).filter(Boolean).join(", ");
  const title = entry.title.replace(/\s+/g, " ").trim();
  return title && authors ? { title, authors } : null;
}

Deno.serve(async request => {
  const origin = request.headers.get("Origin");
  const headers = new Headers({
    "Access-Control-Allow-Methods": "GET, POST, OPTIONS",
    "Access-Control-Allow-Headers": "content-type",
    Vary: "Origin"
  });
  if (origin && origins.has(origin)) headers.set("Access-Control-Allow-Origin", origin);
  const json = (body: unknown, status = 200) => Response.json(body, { status, headers });
  if (origin && !origins.has(origin)) return json({ error: "Origin not allowed." }, 403);
  if (request.method === "OPTIONS") return new Response(null, { status: 204, headers });
  try {
    if (request.method === "GET") {
      const query = new URL(request.url).searchParams;
      const id = query.get("id");
      const title = query.get("title")?.trim();
      if (id !== null || title) {
        if (id !== null ? !idPattern.test(id) : !title || title.length > 350 || !/[\p{L}\p{N}]/u.test(title)) {
          return json({ error: "Invalid search." }, 400);
        }
        const search = id !== null ? { id_list: id } : { search_query: 'ti:"' + title!.replaceAll('"', " ") + '"' };
        const body = await arxiv({ ...search, max_results: "5" });
        headers.set("Content-Type", "application/atom+xml");
        return new Response(body, { headers });
      }
      const result = await fetch(table + "?select=arxiv_id,title,authors,project,themes,topics&archived=eq.false&order=created_at.desc,arxiv_id.asc&limit=500", { headers: dbHeaders });
      if (!result.ok) throw new Error("Database read failed");
      return json(await result.json());
    }
    if (request.method !== "POST") return json({ error: "Method not allowed." }, 405);
    if (!request.headers.get("Content-Type")?.startsWith("application/json")) return json({ error: "Expected JSON." }, 415);
    const body = await request.text();
    if (body.length > 5000) return json({ error: "Submission is too large." }, 413);
    let input;
    try { input = JSON.parse(body); } catch { return json({ error: "Invalid JSON." }, 400); }
    const { id, project, themes: selectedThemes, topics: selectedTopics } = input ?? {};
    if (typeof id !== "string" || !idPattern.test(id) || !tags(selectedThemes, themes, true) || !tags(selectedTopics, topics)) {
      return json({ error: "An arXiv ID and at least one workshop theme are required." }, 400);
    }
    if (project != null) {
      let url;
      try { url = new URL(project); } catch { return json({ error: "Invalid project page URL." }, 400); }
      if (typeof project !== "string" || project.length > 1500 || !["https:", "http:"].includes(url.protocol) || url.username || url.password) {
        return json({ error: "Invalid project page URL." }, 400);
      }
    }
    const existing = await fetch(table + "?select=arxiv_id&arxiv_id=eq." + encodeURIComponent(id) + "&limit=1", { headers: dbHeaders });
    if (!existing.ok) throw new Error("Database read failed");
    if ((await existing.json()).length) return json({ error: "That paper has already been submitted." }, 409);
    const paper = await metadata(id);
    if (!paper) return json({ error: "Could not verify this paper on arXiv." }, 422);
    const row = { arxiv_id: id, ...paper, project, themes: [...new Set(selectedThemes)], topics: [...new Set(selectedTopics)] };
    const result = await fetch(table, { method: "POST", headers: dbHeaders, body: JSON.stringify(row) });
    if (result.status === 409) return json({ error: "That paper has already been submitted." }, 409);
    if (!result.ok) throw new Error("Database write failed");
    return json(row, 201);
  } catch (error) {
    console.error(error instanceof Error ? error.message : "Unexpected reading board error");
    return json({ error: "The reading board is temporarily unavailable. Please try again." }, 503);
  }
});
