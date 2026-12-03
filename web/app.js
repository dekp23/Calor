// Calor web UI. Talks to the C++ server's JSON API; every chart number
// comes from a segment-tree range query on the server.
"use strict";

// ---------- Dates (local calendar, ISO strings) ----------
const pad = (n) => String(n).padStart(2, "0");
const iso = (d) => `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())}`;
const fromIso = (s) => { const [y, m, d] = s.split("-").map(Number); return new Date(y, m - 1, d); };
const addDays = (s, n) => { const d = fromIso(s); d.setDate(d.getDate() + n); return iso(d); };
const today = () => iso(new Date());
const pretty = (s, opts = { weekday: "short", month: "short", day: "numeric" }) =>
  fromIso(s).toLocaleDateString(undefined, opts);

// ---------- State ----------
const state = {
  nutrients: [],
  day: today(),
  rangeDays: 30,
  chartNutrient: "calories",
  editingId: null,
  editingFoodId: null,
  pickedFood: null,
  charts: {},
};

const $ = (id) => document.getElementById(id);
const fmt = (v, digits = 0) =>
  v === null || v === undefined ? "–" : Number(v).toLocaleString(undefined, { maximumFractionDigits: digits });
const unitOf = (key) => (state.nutrients.find((n) => n.key === key) || {}).unit || "";
const labelOf = (key) => (state.nutrients.find((n) => n.key === key) || {}).label || key;

async function api(path, opts = {}) {
  const res = await fetch(path, opts);
  const body = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(body.error || `Request failed (${res.status})`);
  return body;
}
const post = (path, data, method = "POST") =>
  api(path, { method, body: new URLSearchParams(data) });

// ---------- Heat calendar ----------
async function loadHeat() {
  const end = today();
  // Start on the Sunday on or before the day 52 weeks ago, so columns are weeks.
  let start = addDays(end, -364);
  start = addDays(start, -fromIso(start).getDay());
  const days = await api(`/api/series?from=${start}&to=${end}&bucket=day`);

  const logged = days.filter((d) => d.stats.logged_days).map((d) => d.stats.sum.calories).sort((a, b) => a - b);
  const q = (p) => logged[Math.min(logged.length - 1, Math.floor(p * logged.length))];
  const cuts = logged.length ? [q(0.2), q(0.4), q(0.6), q(0.8)] : [];
  const level = (v) => 1 + cuts.filter((c) => v > c).length;

  const grid = $("heat-grid");
  grid.replaceChildren();
  for (const d of days) {
    const b = document.createElement("button");
    b.type = "button";
    b.dataset.date = d.start;
    const kcal = d.stats.logged_days ? d.stats.sum.calories : null;
    if (kcal !== null) b.className = `h${level(kcal)}`;
    const label = `${pretty(d.start, { weekday: "long", month: "long", day: "numeric", year: "numeric" })}: ${
      kcal === null ? "not logged" : `${fmt(kcal)} kcal`}`;
    b.title = label;
    b.setAttribute("aria-label", label);
    b.setAttribute("aria-selected", d.start === state.day ? "true" : "false");
    b.addEventListener("click", () => setDay(d.start));
    grid.append(b);
  }
  const sel = grid.querySelector('[aria-selected="true"]');
  if (sel) sel.scrollIntoView({ block: "nearest", inline: "nearest" });
}

function markHeatSelection() {
  for (const b of $("heat-grid").children) b.setAttribute("aria-selected", b.dataset.date === state.day ? "true" : "false");
}

// ---------- Day panel ----------
function setDay(d) {
  state.day = d;
  $("day-input").value = d;
  markHeatSelection();
  loadDay();
}

async function loadDay() {
  const d = state.day;
  $("day-title").textContent = d === today() ? "Today" : d === addDays(today(), -1) ? "Yesterday" : pretty(d);
  const entries = await api(`/api/entries?date=${d}`);
  const total = entries.reduce((s, e) => s + e.nutrients.calories, 0);
  const p = entries.reduce((s, e) => s + e.nutrients.protein_g, 0);
  $("day-total").innerHTML = entries.length
    ? `<strong>${fmt(total)}</strong> kcal, ${entries.length} ${entries.length === 1 ? "entry" : "entries"}, ${fmt(p)} g protein`
    : "";
  const k = state.chartNutrient;
  $("readout-label").textContent = $("day-title").textContent;
  $("readout-value").textContent = entries.length ? fmt(entries.reduce((s, e) => s + (e.nutrients[k] || 0), 0)) : "–";
  $("readout-unit").textContent = entries.length ? unitOf(k) : "nothing logged";

  const box = $("entries");
  box.replaceChildren();
  if (!entries.length) {
    box.innerHTML = `<p class="empty">Nothing logged for this day. Add a food below.</p>`;
    return;
  }
  const order = ["breakfast", "lunch", "dinner", "snack"];
  const groups = new Map();
  for (const e of entries) {
    const m = e.meal || "other";
    if (!groups.has(m)) groups.set(m, []);
    groups.get(m).push(e);
  }
  const keys = [...groups.keys()].sort((a, b) => (order.indexOf(a) + 99) % 99 - (order.indexOf(b) + 99) % 99);
  for (const m of keys) {
    const sec = document.createElement("div");
    sec.className = "meal";
    const h = document.createElement("h3");
    h.textContent = m;
    sec.append(h);
    for (const e of groups.get(m)) sec.append(entryRow(e));
    box.append(sec);
  }
}

function entryRow(e) {
  const row = document.createElement("div");
  row.className = "entry";
  const what = document.createElement("div");
  what.className = "what";
  what.textContent = e.name;
  const small = document.createElement("small");
  const bits = [];
  if (e.food_id && e.servings !== 1) bits.push(`${fmt(e.servings, 2)} servings`);
  bits.push(`P ${fmt(e.nutrients.protein_g)} g, C ${fmt(e.nutrients.carbs_g)} g, F ${fmt(e.nutrients.fat_g)} g`);
  if (e.notes) bits.push(e.notes);
  small.textContent = bits.join(". ");
  what.append(small);

  const kcal = document.createElement("div");
  kcal.className = "kcal";
  kcal.textContent = fmt(e.nutrients.calories);
  const unit = document.createElement("small");
  unit.textContent = "kcal";
  kcal.append(unit);

  const tools = document.createElement("div");
  tools.className = "tools";
  const edit = document.createElement("button");
  edit.type = "button";
  edit.textContent = "Edit";
  edit.setAttribute("aria-label", `Edit ${e.name}`);
  edit.addEventListener("click", () => startEdit(e));
  const del = document.createElement("button");
  del.type = "button";
  del.textContent = "Delete";
  del.setAttribute("aria-label", `Delete ${e.name}`);
  del.addEventListener("click", async () => {
    await api(`/api/entries/${e.id}`, { method: "DELETE" });
    message(`Deleted ${e.name}.`);
    refreshAfterWrite();
  });
  tools.append(edit, del);
  row.append(what, kcal, tools);
  return row;
}

// ---------- Form ----------
function buildNutrientFields() {
  const box = $("nutrient-fields");
  for (const n of state.nutrients) {
    const f = document.createElement("div");
    f.className = "field";
    f.innerHTML = `<label for="n-${n.key}">${n.label} (${n.unit})</label>
      <input id="n-${n.key}" name="${n.key}" type="number" min="0" step="any" inputmode="decimal">`;
    box.append(f);
  }
}

function message(text, isError = false) {
  const m = $("form-msg");
  m.textContent = text;
  m.className = isError ? "msg error" : "msg";
}

function resetForm() {
  state.editingId = null;
  state.editingFoodId = null;
  state.pickedFood = null;
  $("log-form").reset();
  $("servings-label").textContent = "Servings";
  $("servings").value = "1";
  $("form-title").textContent = "Log food";
  $("submit-btn").textContent = "Log food";
  $("cancel-edit").hidden = true;
  $("food-search").disabled = false;
  $("save-food").parentElement.hidden = false;
  $("manual").open = false;
  $("values-hint").textContent = "Values are per serving.";
}

function startEdit(e) {
  resetForm();
  state.editingId = e.id;
  state.editingFoodId = e.food_id;
  $("form-title").textContent = `Edit ${e.name}`;
  $("submit-btn").textContent = "Save changes";
  $("cancel-edit").hidden = false;
  $("food-search").disabled = true;
  $("save-food").parentElement.hidden = true;
  $("manual").open = true;
  $("values-hint").textContent = "Values are totals for this entry; changing servings does not rescale them.";
  $("name").value = e.name;
  $("servings").value = e.servings;
  $("meal").value = e.meal || "snack";
  $("notes").value = e.notes;
  for (const n of state.nutrients) $(`n-${n.key}`).value = e.nutrients[n.key] || "";
  $("log-form").scrollIntoView({ behavior: "smooth", block: "start" });
  $("name").focus();
}

function manualValues() {
  const data = { name: $("name").value.trim() };
  for (const n of state.nutrients) {
    const v = $(`n-${n.key}`).value;
    if (v !== "") data[n.key] = v;
  }
  return data;
}

async function onSubmit(ev) {
  ev.preventDefault();
  const common = {
    date: state.day,
    servings: $("servings").value,
    meal: $("meal").value,
    notes: $("notes").value.trim(),
  };
  try {
    if (state.editingId) {
      const v = manualValues();
      if (!v.name) throw new Error("Give the entry a name.");
      const link = state.editingFoodId ? { food_id: state.editingFoodId } : {};
      await post(`/api/entries/${state.editingId}`, { ...common, ...v, ...link });
      message(`Saved changes to ${v.name}.`);
    } else if (state.pickedFood) {
      const e = await post("/api/entries", { ...common, food_id: state.pickedFood.id });
      message(`Added ${e.name}, ${fmt(e.nutrients.calories)} kcal.`);
    } else {
      const v = manualValues();
      if (!v.name) throw new Error("Pick a saved food, or open “Enter values by hand” and give it a name.");
      if ($("save-food").checked) {
        // Values typed are per serving; save the food, then log it.
        const food = await post("/api/foods", { ...v, serving: $("serving-desc").value.trim() });
        const e = await post("/api/entries", { ...common, food_id: food.id });
        message(`Saved ${food.name} to your foods and added ${fmt(e.nutrients.calories)} kcal.`);
      } else {
        // One-off entry: scale the typed per-serving values by servings.
        const s = Number(common.servings) || 1;
        const scaled = { ...v };
        for (const n of state.nutrients) if (scaled[n.key] !== undefined) scaled[n.key] = Number(scaled[n.key]) * s;
        const e = await post("/api/entries", { ...common, ...scaled });
        message(`Added ${e.name}, ${fmt(e.nutrients.calories)} kcal.`);
      }
    }
    resetForm();
    refreshAfterWrite();
  } catch (err) {
    message(err.message, true);
  }
}

// Food search: trie-backed prefix search on the server.
function setupSearch() {
  const input = $("food-search");
  const list = $("food-results");
  let timer = null, results = [], active = -1;

  const close = () => { list.hidden = true; active = -1; input.setAttribute("aria-expanded", "false"); };
  const pick = (f) => {
    state.pickedFood = f;
    input.value = f.name;
    close();
    $("servings-label").textContent = f.serving ? `Servings (1 = ${f.serving})` : "Servings";
    message(`${f.name}: ${fmt(f.nutrients.calories)} kcal per ${f.serving || "serving"}${f.source ? ` (${f.source})` : ""}.`);
  };
  const render = () => {
    list.replaceChildren();
    results.forEach((f, i) => {
      const li = document.createElement("li");
      li.setAttribute("role", "option");
      li.setAttribute("aria-selected", i === active ? "true" : "false");
      li.innerHTML = `<span class="food-name"><span></span><small></small></span><small class="food-kcal"></small>`;
      li.querySelector(".food-name span").textContent = f.name;
      li.querySelector(".food-name small").textContent = f.source || "Your food";
      li.querySelector(".food-kcal").textContent = `${fmt(f.nutrients.calories)} kcal per ${f.serving || "serving"}`;
      li.addEventListener("mousedown", (e) => { e.preventDefault(); pick(f); });
      list.append(li);
    });
    if (!results.length) {
      const li = document.createElement("li");
      li.textContent = "No food matches. Try fewer letters, or enter values by hand below.";
      list.append(li);
    }
    list.hidden = false;
    input.setAttribute("aria-expanded", "true");
  };

  input.addEventListener("input", () => {
    state.pickedFood = null;
    $("servings-label").textContent = "Servings";
    clearTimeout(timer);
    const q = input.value.trim();
    if (!q) return close();
    timer = setTimeout(async () => {
      results = await api(`/api/foods?q=${encodeURIComponent(q)}&limit=8`);
      active = -1;
      render();
    }, 120);
  });
  input.addEventListener("keydown", (e) => {
    if (list.hidden) return;
    if (e.key === "ArrowDown") { active = Math.min(results.length - 1, active + 1); render(); e.preventDefault(); }
    else if (e.key === "ArrowUp") { active = Math.max(0, active - 1); render(); e.preventDefault(); }
    else if (e.key === "Enter" && active >= 0) { pick(results[active]); e.preventDefault(); }
    else if (e.key === "Escape") close();
  });
  input.addEventListener("blur", () => setTimeout(close, 100));
}

// ---------- Range panel ----------
function rangeBounds() {
  const to = today();
  return { from: addDays(to, -(state.rangeDays - 1)), to };
}

async function loadRange() {
  const { from, to } = rangeBounds();
  const [stats, daily, rolling, weekly] = await Promise.all([
    api(`/api/stats?from=${from}&to=${to}`),
    api(`/api/series?from=${from}&to=${to}&bucket=day`),
    api(`/api/rolling?from=${from}&to=${to}&window=7&nutrient=${state.chartNutrient}`),
    api(`/api/series?from=${from}&to=${to}&bucket=${state.rangeDays > 120 ? "month" : "week"}`),
  ]);
  renderFacts(stats);
  renderDaily(daily, rolling);
  renderMacros(weekly);
}

function renderFacts(s) {
  const st = s.stats;
  const avg = st.avg, n = st.logged_days;
  const g = (key, unit, digits = 0) => (n ? `${fmt(avg[key], digits)} ${unit}` : "–");
  const pct = (key, per) => (n && avg.calories ? `${fmt(((avg[key] * per) / avg.calories) * 100)}% of kcal` : "");
  const day = (which) => {
    const date = s[which].calories;
    if (!date) return ["–", ""];
    return [`${fmt(st[which === "max_day" ? "max" : "min"].calories)} kcal`, pretty(date)];
  };
  const [hi, hiDate] = day("max_day");
  const [lo, loDate] = day("min_day");
  const row = (name, value, note = "", cls = "") =>
    `<dt class="${cls}">${name} <span>${value}</span></dt><dd class="${cls.replace("sub", "")}">${note}</dd>`;
  const span = state.rangeDays === 365 ? "year" : `${state.rangeDays} days`;
  $("facts").innerHTML = `
    <h2 id="facts-title">Nutrition facts</h2>
    <p class="sub-title">Last ${span}, per logged day</p>
    <div class="bar" aria-hidden="true"></div>
    <div class="cal"><span class="cal-name">Calories</span><span class="cal-value">${n ? fmt(avg.calories) : "–"}</span></div>
    <div class="bar mid" aria-hidden="true"></div>
    <dl>
      ${row("Days logged", n, `of ${s.days}`)}
      ${row("Highest day", hi, hiDate)}
      ${row("Lowest day", lo, loDate, "thick")}
      ${row("Total fat", g("fat_g", "g"), pct("fat_g", 9))}
      ${row("Saturated fat", g("sat_fat_g", "g"), "", "sub")}
      ${row("Sodium", g("sodium_mg", "mg"))}
      ${row("Total carbohydrate", g("carbs_g", "g"), pct("carbs_g", 4))}
      ${row("Dietary fiber", g("fiber_g", "g"), "", "sub")}
      ${row("Total sugars", g("sugar_g", "g"), "", "sub")}
      ${row("Protein", g("protein_g", "g"), pct("protein_g", 4), "heavy")}
      ${row("Water", g("water_ml", "ml"), "", "last")}
    </dl>
    <p class="fine">Averages count only days with at least one entry.</p>`;
}

function cssVar(name) { return getComputedStyle(document.documentElement).getPropertyValue(name).trim(); }

function baseOptions(yTitle) {
  const ink = cssVar("--muted"), grid = cssVar("--hair");
  return {
    responsive: true,
    maintainAspectRatio: false,
    animation: window.matchMedia("(prefers-reduced-motion: reduce)").matches ? false : { duration: 250 },
    interaction: { mode: "index", intersect: false },
    scales: {
      x: { ticks: { color: ink, maxRotation: 0, autoSkip: true, maxTicksLimit: 8 }, grid: { display: false } },
      y: { beginAtZero: true, ticks: { color: ink }, grid: { color: grid }, title: { display: true, text: yTitle, color: ink } },
    },
    plugins: {
      legend: { labels: { color: ink, boxWidth: 12 } },
      tooltip: { callbacks: { label: (c) => `${c.dataset.label}: ${fmt(c.parsed.y, 1)} ${yTitle}` } },
    },
  };
}

Chart.defaults.font.family = '"Spectral", Georgia, serif';
Chart.defaults.font.size = 13;

function draw(id, config) {
  if (state.charts[id]) state.charts[id].destroy();
  state.charts[id] = new Chart($(id), config);
}

// Draws chart-recorder grid paper inside the plot area: fine lines every
// 12 px, heavier ones every 60 px, under the data.
const recorderPaper = {
  id: "recorderPaper",
  beforeDraw(chart) {
    const { ctx, chartArea: a } = chart;
    if (!a) return;
    ctx.save();
    ctx.fillStyle = cssVar("--panel");
    ctx.fillRect(a.left, a.top, a.width, a.height);
    for (const [step, color] of [[12, cssVar("--grid-minor")], [60, cssVar("--grid-major")]]) {
      ctx.strokeStyle = color;
      ctx.lineWidth = 1;
      ctx.beginPath();
      for (let x = a.left; x <= a.right; x += step) { ctx.moveTo(Math.round(x) + 0.5, a.top); ctx.lineTo(Math.round(x) + 0.5, a.bottom); }
      for (let y = a.bottom; y >= a.top; y -= step) { ctx.moveTo(a.left, Math.round(y) + 0.5); ctx.lineTo(a.right, Math.round(y) + 0.5); }
      ctx.stroke();
    }
    ctx.strokeStyle = cssVar("--paper-edge");
    ctx.strokeRect(a.left + 0.5, a.top + 0.5, a.width - 1, a.height - 1);
    ctx.restore();
  },
};

function renderDaily(daily, rolling) {
  const k = state.chartNutrient;
  const span = state.rangeDays === 365 ? "year" : `${state.rangeDays} days`;
  $("strip-title").textContent = `${labelOf(k)}, last ${span}`;
  const lastAvg = [...rolling].reverse().find((r) => r.avg !== null && r.avg !== undefined);
  $("readout-avg").textContent = lastAvg ? `7-day average ${fmt(lastAvg.avg)} ${unitOf(k)}` : "";

  const short = (s) => pretty(s, { month: "short", day: "numeric" });
  const opts = baseOptions(unitOf(k));
  opts.scales.y.grid = { display: false };
  opts.scales.y.border = { display: false };
  opts.scales.x.border = { display: false };
  opts.layout = { padding: { right: 8 } };
  opts.plugins.legend = { display: false };
  const many = daily.length > 120;
  draw("daily-chart", {
    type: "line",
    data: {
      labels: daily.map((d) => short(d.start)),
      datasets: [
        {
          label: `${labelOf(k)} per day`,
          data: daily.map((d) => (d.stats.logged_days ? d.stats.sum[k] : null)),
          borderColor: cssVar("--bright"),
          backgroundColor: cssVar("--bright"),
          borderWidth: many ? 1.25 : 2,
          pointRadius: daily.length <= 31 ? 2.5 : 0,
          pointStyle: "rect",
          pointHoverRadius: 5,
          spanGaps: false,
          tension: 0,
          order: 1,
        },
        {
          label: "7-day average",
          data: rolling.map((r) => r.avg),
          borderColor: cssVar("--avg-line"),
          backgroundColor: cssVar("--avg-line"),
          borderWidth: 4,
          pointRadius: 0,
          spanGaps: true,
          tension: 0,
          order: 2,
        },
      ],
    },
    options: opts,
    plugins: [recorderPaper],
  });
}

function renderMacros(buckets) {
  const label = (b) => pretty(b.start, state.rangeDays > 120 ? { month: "short", year: "2-digit" } : { month: "short", day: "numeric" });
  const avg = (b, key, per) => (b.stats.logged_days ? b.stats.avg[key] * per : null);
  const opts = baseOptions("kcal per logged day");
  opts.scales.x.stacked = true;
  opts.scales.y.stacked = true;
  // 2px surface gap between stacked segments so they read as separate parts.
  const gap = { borderColor: cssVar("--paper"), borderWidth: { top: 2 }, borderSkipped: "bottom" };
  opts.plugins.tooltip = { callbacks: { label: (c) => `${c.dataset.label}: ${fmt(c.parsed.y)} kcal` } };
  draw("macro-chart", {
    type: "bar",
    data: {
      labels: buckets.map(label),
      datasets: [
        { label: "Protein", data: buckets.map((b) => avg(b, "protein_g", 4)), backgroundColor: cssVar("--s-protein"), ...gap },
        { label: "Carbohydrates", data: buckets.map((b) => avg(b, "carbs_g", 4)), backgroundColor: cssVar("--s-carbs"), ...gap },
        { label: "Fat", data: buckets.map((b) => avg(b, "fat_g", 9)), backgroundColor: cssVar("--s-fat"), ...gap },
      ],
    },
    options: opts,
  });
}

async function loadEngineInfo() {
  const m = await api("/api/meta");
  $("engine-info").textContent =
    `The segment tree indexes ${fmt(m.tree.days)} days from ${pretty(m.tree.first_day, { month: "short", day: "numeric", year: "numeric" })} in ${fmt(m.tree.memory_bytes / 1024)} KB. ${m.foods} saved ${m.foods === 1 ? "food" : "foods"}.`;
  return m;
}

function refreshAfterWrite() {
  loadDay();
  loadHeat();
  loadRange();
  loadEngineInfo();
}

// ---------- Boot ----------
async function boot() {
  const meta = await loadEngineInfo();
  state.nutrients = meta.nutrients;
  buildNutrientFields();

  const pick = $("nutrient-pick");
  for (const n of state.nutrients) pick.add(new Option(`${n.label} (${n.unit})`, n.key));
  pick.addEventListener("change", () => { state.chartNutrient = pick.value; loadRange(); loadDay(); });

  for (const b of document.querySelectorAll(".chips button")) {
    b.addEventListener("click", () => {
      state.rangeDays = Number(b.dataset.days);
      for (const o of document.querySelectorAll(".chips button")) o.setAttribute("aria-pressed", o === b ? "true" : "false");
      loadRange();
    });
  }

  $("day-input").value = state.day;
  $("day-input").addEventListener("change", (e) => e.target.value && setDay(e.target.value));
  $("prev-day").addEventListener("click", () => setDay(addDays(state.day, -1)));
  $("next-day").addEventListener("click", () => setDay(addDays(state.day, 1)));
  $("log-form").addEventListener("submit", onSubmit);
  $("cancel-edit").addEventListener("click", () => { resetForm(); message(""); });
  setupSearch();

  await Promise.all([loadHeat(), loadDay(), loadRange()]);
}

boot().catch((err) => {
  document.querySelector("main").insertAdjacentHTML(
    "afterbegin",
    `<p class="msg error">Could not reach the Calor server: ${err.message}. Check that it is running, then reload.</p>`,
  );
});
