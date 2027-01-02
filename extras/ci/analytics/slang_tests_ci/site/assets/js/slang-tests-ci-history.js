/* SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
(() => {
  "use strict";
  const root = document.querySelector("[data-history]");
  if (!root) return;
  const el = (name) => document.getElementById(`history-${name}`);
  const day = 86_400_000;
  const formatCount = new Intl.NumberFormat("en-US");
  const formatDay = new Intl.DateTimeFormat("en-GB", {day: "numeric", month: "short", timeZone: "UTC"});
  const formatMonth = new Intl.DateTimeFormat("en-GB", {month: "short", year: "numeric", timeZone: "UTC"});
  const formatRunDate = new Intl.DateTimeFormat("en-GB", {day: "numeric", month: "short", year: "numeric", timeZone: "UTC"});
  const seriesStyles = [
    {color: "#0d6efd", dash: [], legend: "ci-legend-first"},
    {color: "#6f42c1", dash: [5, 4], legend: "ci-legend-second"},
    {color: "#198754", dash: [2, 4], legend: "ci-legend-third"},
  ];
  const operatingSystems = [["linux", "Linux"], ["windows", "Windows"], ["macos", "macOS"]];
  const apiNames = {dx11: "DirectX 11", dx12: "DirectX 12", vk: "Vulkan", wgpu: "WebGPU",
    cuda: "CUDA", cpp: "C++", cpu: "CPU", llvm: "LLVM", metal: "Metal", mtl: "Metal (mtl)", glsl: "GLSL"};
  const events = {pull_request: "Pull request", merge_group: "Merge queue", workflow_dispatch: "Manual run"};
  const timelineDate = (run) => run.kind === "replay"
    ? run.sample_date || run.tested_commit_date.slice(0, 10)
    : run.run_created;

  // Sample runs in timeline order, keeping the latest original CI run or the latest replay per UTC week.
  function sampleWeeks(runs) {
    const weeks = new Map();
    for (const run of runs) {
      // The Unix epoch is a Thursday, three days after the start of its week.
      const week = Math.floor((Date.parse(timelineDate(run)) + 3 * day) / (7 * day));
      if (run.kind === "original" || weeks.get(week)?.kind !== "original") weeks.set(week, run);
    }
    return [...weeks.values()];
  }

  // Draw points in date order. Each point has a UTC timestamp, run type, metric version, and values in OS order.
  // Missing values and metric version changes within a run type break the lines.
  function drawChart(canvas, points, {showPercent, focusIndex, largest, range}) {
    const {width, height} = canvas.getBoundingClientRect();
    if (!width || !height || !points.length) return;
    const resolution = window.devicePixelRatio || 1;
    canvas.width = Math.round(width * resolution);
    canvas.height = Math.round(height * resolution);
    const ctx = canvas.getContext("2d");
    ctx.scale(resolution, resolution);
    ctx.font = `12px ${getComputedStyle(canvas).fontFamily}`;
    const left = 54;
    const top = 14;
    const bottom = height - 31;
    const right = width - 18;
    const [start, end] = range;
    const magnitude = 10 ** Math.floor(Math.log10(largest));
    const step = Math.max(1, Math.ceil(largest / (magnitude * 4)) * magnitude);
    const max = showPercent ? 100 : Math.ceil(largest / step) * step;
    const ticks = showPercent ? 4 : Math.min(4, max < 4 ? max : Math.max(2, max / step));
    const x = (date) => start === end ? (left + right) / 2 : left + (date - start) / (end - start) * (right - left);
    const y = (value) => bottom - value / max * (bottom - top);

    ctx.textAlign = "right";
    ctx.textBaseline = "middle";
    ctx.fillStyle = "#495057";
    ctx.strokeStyle = "#dee2e6";
    for (let index = 0; index <= ticks; index++) {
      const value = index / ticks * max;
      const position = y(value);
      ctx.beginPath();
      ctx.moveTo(left, position);
      ctx.lineTo(right, position);
      ctx.stroke();
      ctx.fillText(showPercent ? `${value}%` : formatCount.format(Math.round(value)), left - 8, position);
    }
    const maxLabels = width < 500 ? 3 : 6;
    const labelCount = Math.min(maxLabels, Math.floor((end - start) / day) + 1);
    const formatTick = end - start >= 180 * day ? formatMonth : formatDay;
    ctx.textAlign = "center";
    for (let index = 0; index < labelCount; index++) {
      const position = labelCount === 1 ? 0 : index / (labelCount - 1);
      const time = start + position * (end - start);
      const label = formatTick.format(time);
      const margin = ctx.measureText(label).width / 2 + 4;
      ctx.fillText(label, Math.max(margin, Math.min(width - margin, x(time))), bottom + 16);
    }

    if (points[focusIndex]) {
      const position = x(points[focusIndex].date);
      ctx.strokeStyle = "#6c757d";
      ctx.setLineDash([3, 3]);
      ctx.beginPath();
      ctx.moveTo(position, top);
      ctx.lineTo(position, bottom);
      ctx.stroke();
    }

    for (let series = 0; series < points[0].values.length; series++) {
      const {color, dash} = seriesStyles[series];
      ctx.strokeStyle = color;
      ctx.fillStyle = color;
      ctx.lineWidth = 2;
      ctx.setLineDash(dash);
      ctx.beginPath();
      for (const kind of ["replay", "original"]) {
        let previousVersion;
        for (const point of points) {
          const value = point.values[series];
          // A missing value breaks both lines, even when it came from the other run type.
          if (!Number.isFinite(value)) {
            previousVersion = undefined;
            continue;
          }
          if (point.kind !== kind) continue;
          if (previousVersion === point.version) ctx.lineTo(x(point.date), y(value));
          else ctx.moveTo(x(point.date), y(value));
          previousVersion = point.version;
        }
      }
      ctx.stroke();
      ctx.setLineDash([]);
      for (const [index, point] of points.entries()) {
        const value = point.values[series];
        if (!Number.isFinite(value)) continue;
        const replay = point.kind === "replay";
        ctx.beginPath();
        ctx.arc(x(point.date), y(value), index === focusIndex ? 5 : 3, 0, Math.PI * 2);
        ctx.fillStyle = replay ? "#fff" : color;
        ctx.fill();
        if (replay) ctx.stroke();
      }
    }
  }

  function tableRow(target, cells) {
    const row = target.insertRow();
    for (const cell of cells) {
      const td = row.insertCell();
      if (cell instanceof Node) td.append(cell);
      else td.textContent = cell;
    }
  }

  function link(label, url) {
    const node = document.createElement("a");
    node.textContent = label;
    const destination = new URL(url);
    if (destination.origin === "https://github.com") node.href = destination.href;
    return node;
  }

  function withNote(node, note) {
    const wrapper = document.createElement("span");
    const caption = document.createElement("small");
    caption.className = "ci-run-event";
    caption.append(note);
    wrapper.append(node, caption);
    return wrapper;
  }

  // Replace one table group. Runs arrive in timeline order with matrix rows by OS and API.
  // Write newest-first totals from the all-OS, all-API row alongside the run and tested commit links.
  function renderRuns({key, title, runs}) {
    const table = el(`runs-${key}`);
    table.replaceChildren();
    if (!runs.length) return;
    const heading = document.createElement("th");
    heading.scope = "rowgroup";
    heading.colSpan = 6;
    heading.textContent = title;
    table.insertRow().append(heading);
    for (const run of runs.slice().reverse()) {
      const metrics = run.matrix.find((row) => row.os === "ALL" && row.backend === "ALL");
      const attemptUrl = `${run.run_url}/attempts/${run.attempt}`;
      const commit = link(run.tested_revision.slice(0, 10), `https://github.com/${run.repo}/commit/${run.tested_revision}`);
      const outcome = run.conclusion === "failure" ? " · CI failed outside slang-test" : "";
      const sample = document.createDocumentFragment();
      if (run.kind === "replay") {
        sample.append(`Sample ${timelineDate(run)}`);
        if (run.base_revision) {
          sample.append(" · Original commit ", link(run.base_revision.slice(0, 10),
            `https://github.com/${run.repo}/commit/${run.base_revision}`));
        }
      }
      const toolset = run.windows_arm64_toolset ? ` · Windows ARM64 MSVC ${run.windows_arm64_toolset}` : "";
      const ciNote = document.createDocumentFragment();
      ciNote.append(`${events[run.event] || run.event}, attempt ${run.attempt}${outcome}${toolset}`);
      if (run.windows_arm64_llvm_revision) {
        ciNote.append(" · ", link("LLVM prebuilt",
          `https://github.com/${run.repo}/commit/${run.windows_arm64_llvm_revision}`));
      }
      tableRow(table, [run.run_created.replace("T", " ").replace("Z", ""),
        withNote(link(`#${run.run_id}`, attemptUrl), ciNote),
        run.kind === "replay" ? withNote(commit, sample) : commit,
        metrics ? formatCount.format(metrics.executed_cases) : "—",
        metrics ? formatCount.format(metrics.observed_case_universe) : "—",
        Number.isFinite(metrics?.case_coverage_pct) ? `${metrics.case_coverage_pct.toFixed(2)}%` : "—"]);
    }
  }

  function populateRunPicker(picker, runs) {
    picker.replaceChildren();
    picker.disabled = !runs.length;
    if (!runs.length) picker.add(new Option("No archived runs"));
    for (const [index, run] of runs.entries()) {
      const date = formatRunDate.format(Date.parse(timelineDate(run)));
      const attempt = run.attempt > 1 ? `, attempt ${run.attempt}` : "";
      const kind = run.kind === "replay" ? "Replay" : "Original CI";
      picker.add(new Option(`${date} · ${kind} #${run.run_id}${attempt}`, index));
    }
    picker.selectedIndex = Math.max(0, runs.length - 1);
  }

  // Update the canvas, legend, and empty state from rows indexed by timeline run and OS.
  // observed_case_universe counts distinct cases reported across all OSes for the run and selected API.
  function renderChart(panel, period, metrics, api, showPercent, largest) {
    const hasData = metrics.some((entries) => entries.some(Boolean));
    panel.empty.textContent = period.runs.length
      ? "No cases reported for this render API in this period."
      : "No archived runs in this period.";
    panel.empty.hidden = hasData;
    panel.figure.hidden = !hasData;
    if (!hasData) return;

    const focusIndex = panel.inspect.selectedIndex;
    const axis = showPercent ? "Percent executed" : "Executed cases";
    const caption = api === "ALL" ? axis : `${axis} · ${apiNames[api] || api}`;
    panel.axis.textContent = caption;
    const legend = operatingSystems.map(([, label], series) => {
      const node = document.createElement("span");
      node.className = seriesStyles[series].legend;
      node.style.setProperty("--ci-series-color", seriesStyles[series].color);
      const row = metrics[focusIndex]?.[series];
      let detail = "No cases reported";
      if (row) {
        const executed = formatCount.format(row.executed_cases);
        detail = api === "ALL"
          ? `${executed} / ${formatCount.format(row.observed_case_universe)} (${row.case_coverage_pct.toFixed(2)}%)`
          : executed;
      }
      node.textContent = `${label} ${detail}`;
      return node;
    });
    panel.legend.replaceChildren(...legend);
    const points = period.runs.map((run, index) => ({
      date: Date.parse(timelineDate(run)), kind: run.kind, version: run.metric_version,
      values: metrics[index].map((row) => showPercent ? row?.case_coverage_pct : row?.executed_cases),
    }));
    drawChart(panel.canvas, points, {showPercent, focusIndex, largest, range: period.range});
  }

  // Append a chart per period, using its ordered runs and UTC range. Redraw on resize, run selection,
  // or changes to the shared metric or API control. Missing rows leave gaps on the timeline.
  function mountCharts(host, periods, control, getOptions) {
    const panels = periods.map((period) => {
      const fragment = el("panel-template").content.cloneNode(true);
      const panel = Object.fromEntries([...fragment.querySelectorAll("[data-part]")]
        .map((node) => [node.dataset.part, node]));
      panel.title.textContent = period.title;
      panel.time.textContent = period.timeLabel;
      panel.inspect.setAttribute("aria-label", `Inspect run for ${period.title.toLowerCase()}`);
      populateRunPicker(panel.inspect, period.runs);
      host.append(fragment);
      return panel;
    });
    const draw = () => {
      const {api, showPercent = false} = getOptions();
      const metrics = periods.map((period) => period.runs.map((run) => operatingSystems.map(([os]) =>
        run.matrix.find((row) => row.backend === api && row.os === os && row.observed_case_universe > 0))));
      const counts = metrics.flat(2).filter(Boolean).map((row) => row.executed_cases);
      const largest = Math.max(1, ...counts);
      panels.forEach((panel, index) => renderChart(panel, periods[index], metrics[index], api, showPercent, largest));
    };
    const observer = new ResizeObserver(draw);
    panels.forEach((panel) => {
      panel.inspect.addEventListener("change", draw);
      observer.observe(panel.canvas);
    });
    control.addEventListener("change", draw);
    draw();
  }

  // Load run records from the version 1 history index and populate both chart periods and the run table.
  // Show the load error on the page if the history is unavailable or incompatible.
  async function load() {
    try {
      const response = await fetch(root.dataset.history, {cache: "no-cache"});
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      const {schema_version: version, runs} = await response.json();
      if (version !== 1 || !runs?.length) throw new Error("History data is empty or incompatible");
      const today = Math.floor(Date.now() / day) * day;
      const recentRange = [today - 29 * day, today + day - 1];
      const byDate = (a, b) => Date.parse(timelineDate(a)) - Date.parse(timelineDate(b));
      const allRuns = runs.sort(byDate);
      const replays = allRuns.filter((run) => run.kind === "replay");
      const originals = allRuns.filter((run) => run.kind === "original");
      const recent = originals.filter((run) => {
        const time = Date.parse(run.run_created);
        return time >= recentRange[0] && time <= recentRange[1];
      });
      const fullRange = [Date.parse(timelineDate(allRuns[0])), Date.parse(timelineDate(allRuns.at(-1)))];
      const periods = [
        {title: "Full history", timeLabel: "Replay sample or CI run date (UTC)",
          runs: sampleWeeks(allRuns), range: fullRange},
        {title: "Last 30 days", timeLabel: "CI run date (UTC)", runs: recent, range: recentRange},
      ];
      const [firstDate, lastDate] = fullRange.map((time) => formatRunDate.format(time));
      el("range").textContent = firstDate === lastDate ? firstDate : `${firstDate} – ${lastDate}`;
      const APIs = new Set(allRuns.flatMap((run) => run.matrix.map((row) => row.backend)));
      APIs.delete("ALL");
      for (const api of [...APIs].sort()) el("api").add(new Option(apiNames[api] || api, api));
      if (APIs.has("vk")) el("api").value = "vk";
      el("api").disabled = !APIs.size;
      el("loaded").hidden = false;
      mountCharts(el("os-panels"), periods, el("mode"), () => ({
        api: "ALL", showPercent: el("mode").value === "percentage",
      }));
      mountCharts(el("api-panels"), periods, el("api"), () => ({api: el("api").value}));
      renderRuns({key: "replay", title: "Historical replays", runs: replays});
      renderRuns({key: "original", title: "Original CI runs", runs: originals});
    } catch (error) {
      el("range").textContent = "CI history unavailable";
      el("error").textContent = `The history could not be loaded. ${error.message}`;
      el("error").hidden = false;
    }
  }

  load();
})();
