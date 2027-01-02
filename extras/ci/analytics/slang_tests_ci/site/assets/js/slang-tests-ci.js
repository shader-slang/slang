/* SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
(() => {
  "use strict";
  const root = document.getElementById("ci-tracker");
  if (!root) return;
  const el = (id) => document.getElementById(`ci-${id}`);
  const names = {ALL: "Any OS", linux: "Linux", windows: "Windows", macos: "macOS"};
  const backendNames = {"No render API": "No render API", cpp: "C++ (cpp)", cpu: "CPU (cpu)", llvm: "LLVM (llvm)", cuda: "CUDA (cuda)", dx11: "DirectX 11 (dx11)", dx12: "DirectX 12 (dx12)", vk: "Vulkan (vk)", glsl: "GLSL (glsl)", metal: "Metal (metal)", mtl: "Metal (mtl)", wgpu: "WebGPU (wgpu)"};
  const number = (value) => Number(value).toLocaleString("en-US");
  const percent = (value) => value === null ? "—" : `${Number(value).toFixed(2)}%`;
  const safe = (value) => String(value).replace(/[&<>"']/g, (char) => ({"&":"&amp;", "<":"&lt;", ">":"&gt;", '"':"&quot;", "'":"&#39;"}[char]));
  let data, page = 0, casePage = 0;
  const pageSize = 25;
  const selected = () => ({os: el("os").value, backend: el("backend").value});
  const matrix = (os, backend) => data.summary.matrix.find((row) => row.os === os && row.backend === backend);
  const covered = (file) => {
    const selection = selected();
    return file.execution.some((entry) => {
      const slash = entry.indexOf("/");
      return (selection.os === "ALL" || entry.slice(0, slash) === selection.os) &&
        (selection.backend === "ALL" || entry.slice(slash + 1) === selection.backend);
    });
  };

  function renderMatrix() {
    const {os, backend} = selected();
    const systems = os === "ALL" ? ["linux", "windows", "macos", "ALL"] : [os, "ALL"];
    const backends = backend === "ALL" ? [...new Set(data.summary.matrix.map((row) => row.backend))].filter((b) => b !== "ALL") : [backend];
    el("matrix-head").innerHTML = `<tr><th scope="col">Render API / path</th>${systems.map((s) => `<th scope="col">${names[s]}</th>`).join("")}</tr>`;
    el("matrix").innerHTML = backends.map((b) => `<tr><th scope="row">${safe(backendNames[b] || b)}</th>${systems.map((s) => {
      const row = matrix(s, b);
      const {executed_cases: count, observed_case_universe: total, case_coverage_pct: percentExecuted} = row;
      return `<td class="ci-cell ci-number" data-level="${percentExecuted === 0 ? "zero" : percentExecuted >= 90 ? "high" : "some"}"><strong>${number(count)} / ${number(total)}</strong><span>${percent(percentExecuted)}</span></td>`;
    }).join("")}</tr>`).join("");
  }

  function renderJobs() {
    const {os, backend} = selected();
    const config = el("config").value;
    const arch = el("arch").value;
    const jobs = data.jobs.filter((job) => (os === "ALL" || job.os === os) &&
      (config === "ALL" || job.config === config) && (arch === "ALL" || job.arch === arch));
    el("jobs").innerHTML = jobs.map((job) => {
      const counts = backend === "ALL" ? {observed: job.observed_cases, executed: job.executed_cases} : job.backend_counts[backend];
      return `<tr><td><a href="${safe(job.job_url)}">${safe(job.job)}</a></td><td class="ci-number">${number(counts.executed)}</td><td class="ci-number">${number(counts.observed - counts.executed)}</td><td class="ci-number">${number(counts.observed)}</td><td class="ci-number">${percent(counts.observed ? 100 * counts.executed / counts.observed : null)}</td></tr>`;
    }).join("") || '<tr><td colspan="5">No jobs match these filters.</td></tr>';
  }

  // Filter the source inventory. Execution status uses the selected OS and API.
  // Clamp the current page and replace its rows and pagination controls.
  function renderFiles() {
    const query = el("search").value.trim().toLowerCase();
    const status = el("file-status").value;
    const files = data.files.filter((file) => {
      if (!file.path.toLowerCase().includes(query)) return false;
      if (status === "disabled") return !file.eligible;
      if (!file.eligible) return false;
      return status === "all" || (status === "executed" ? covered(file) : !covered(file));
    });
    const pageCount = Math.max(1, Math.ceil(files.length / pageSize));
    page = Math.min(page, pageCount - 1);
    el("file-count").textContent = `${number(files.length)} matching files. OS and API filters apply to execution status.`;
    el("files").innerHTML = files.slice(page * pageSize, (page + 1) * pageSize).map((file) => {
      const source = `https://github.com/${data.summary.repo}/blob/${data.summary.tested_revision}/${file.path.split("/").map(encodeURIComponent).join("/")}`;
      return `<tr><td><a href="${safe(source)}">${safe(file.path)}</a></td><td class="ci-number">${number(file.active_directives)}</td><td class="ci-number">${number(file.disabled_directives)}</td><td>${covered(file) ? "Executed" : file.eligible ? "No execution recorded" : file.ignore_file ? "TEST_IGNORE_FILE" : "Disabled"}</td></tr>`;
    }).join("") || '<tr><td colspan="4">No files match these filters.</td></tr>';
    el("page").textContent = `Page ${page + 1} of ${pageCount}`;
    el("prev").disabled = page === 0;
    el("next").disabled = page === pageCount - 1;
  }

  // Filter logged runner case names by the current search, OS, API, and execution status.
  // Each case's evidence indexes data.jobs. Rerendering replaces the rows for the current page.
  function renderCases() {
    const {os, backend} = selected();
    const query = el("case-search").value.trim().toLowerCase();
    const status = el("case-status").value;
    const cases = data.cases.filter((test) => {
      if (!test.name.toLowerCase().includes(query) || (backend !== "ALL" && test.backend !== backend)) return false;
      const executed = os === "ALL" ? ["linux", "windows", "macos"].some((s) => test[s] === "executed") : test[os] === "executed";
      return status === "all" || (status === "executed" ? executed : !executed);
    });
    const pages = Math.max(1, Math.ceil(cases.length / pageSize));
    casePage = Math.min(casePage, pages - 1);
    el("case-count").textContent = `${number(cases.length)} matching logged cases. The OS and API filters apply to this list.`;
    el("cases").innerHTML = cases.slice(casePage * pageSize, (casePage + 1) * pageSize).map((test) => {
      const evidence = test.jobs.map(([index, state]) => {
        const job = data.jobs[index];
        return `<li><a href="${safe(job.job_url)}">${safe(job.job)}</a>: ${safe(state)}</li>`;
      }).join("");
      return `<tr><td class="ci-case-name">${safe(test.name)}<details><summary>Job evidence</summary><ul>${evidence}</ul></details></td><td>${safe(test.backend)}</td>${["linux", "windows", "macos"].map((s) => `<td>${safe(test[s])}</td>`).join("")}</tr>`;
    }).join("") || '<tr><td colspan="5">No cases match these filters.</td></tr>';
    el("case-page").textContent = `Page ${casePage + 1} of ${pages}`;
    el("case-prev").disabled = casePage === 0;
    el("case-next").disabled = casePage === pages - 1;
  }

  // Redraw the snapshot from the current controls. Matrix denominators span all OSes.
  function renderSelection() {
    const selection = selected();
    const total = matrix(selection.os, selection.backend);
    el("stats").innerHTML = [
      [number(total.executed_cases), `Cases executed · ${names[selection.os]} · ${selection.backend === "ALL" ? "all APIs and paths" : backendNames[selection.backend] || selection.backend}`],
      [number(total.observed_case_universe), "Total test cases"],
      [number(data.summary.active_files), "Active test files in the inventory"],
      [number(data.summary.active_directives), "Enabled test directives"]
    ].map(([value, label]) => `<div class="ci-stat"><strong>${value}</strong><span>${safe(label)}</span></div>`).join("");
    const systems = selection.os === "ALL" ? ["linux", "windows", "macos"] : [selection.os];
    el("os-cards").innerHTML = systems.map((os) => {
      const row = matrix(os, selection.backend);
      return `<article class="ci-os-card"><h3>${names[os]}</h3><strong>${percent(row.case_coverage_pct)}</strong><div class="ci-progress" aria-hidden="true"><span style="width:${row.case_coverage_pct}%"></span></div><p>${number(row.executed_cases)} / ${number(row.observed_case_universe)} cases executed</p></article>`;
    }).join("");
    renderMatrix(); renderJobs(); renderCases(); renderFiles();
  }

  // Load the snapshot and bind its controls. An initialization error reveals the CSV fallback.
  async function load() {
    try {
      const response = await fetch(root.dataset.source, {cache: "no-cache"});
      if (!response.ok) throw new Error(`Data request returned HTTP ${response.status}`);
      data = await response.json();
      if (!data.summary?.matrix?.length || !data.files?.length || !data.jobs?.length) throw new Error("Coverage snapshot is incomplete");
      const s = data.summary;
      const runDate = new Date(s.run_created);
      const age = Math.floor((Date.now() - runDate.getTime()) / 86400000);
      el("provenance").innerHTML = `CI snapshot <a href="${safe(s.run_url)}">${safe(s.run_id)}</a> · ${safe(runDate.toLocaleString(undefined, {dateStyle: "medium", timeStyle: "short"}))}${age > 2 ? ` · Evidence is ${age} days old` : ""}`;
      el("revision").innerHTML = `Tested merge commit: <a href="https://github.com/${safe(s.repo)}/commit/${safe(s.tested_revision)}"><code>${safe(s.tested_revision.slice(0, 12))}</code></a>. ${number(s.disabled_or_ignored_files)} additional files contain only disabled directives or are ignored; ${number(s.disabled_directives)} disabled directives in the source inventory.`;
      const backends = [...new Set(s.matrix.map((row) => row.backend))].filter((b) => b !== "ALL");
      for (const backend of backends) {
        const option = document.createElement("option");
        option.value = backend;
        option.textContent = backendNames[backend] || backend;
        el("backend").appendChild(option);
      }
      el("history").innerHTML = [...data.history].sort((a,b) => b.run_created.localeCompare(a.run_created)).map((row) => `<tr><td><a href="https://github.com/${safe(s.repo)}/actions/runs/${safe(row.run_id)}">${safe(row.run_id)}</a></td><td>${safe(row.run_created.replace("T", " ").replace("Z", ""))}</td><td class="ci-number">${number(row.executed_cases)} / ${number(row.observed_cases)}</td><td class="ci-number">${percent(row.case_coverage_pct)}</td></tr>`).join("");
      for (const id of ["os", "backend"]) el(id).addEventListener("change", () => { page = 0; casePage = 0; renderSelection(); });
      for (const id of ["config", "arch"]) el(id).addEventListener("change", renderJobs);
      for (const id of ["search", "file-status"]) el(id).addEventListener(id === "search" ? "input" : "change", () => { page = 0; renderFiles(); });
      el("prev").addEventListener("click", () => { page--; renderFiles(); });
      el("next").addEventListener("click", () => { page++; renderFiles(); });
      for (const id of ["case-search", "case-status"]) el(id).addEventListener(id === "case-search" ? "input" : "change", () => { casePage = 0; renderCases(); });
      el("case-prev").addEventListener("click", () => { casePage--; renderCases(); });
      el("case-next").addEventListener("click", () => { casePage++; renderCases(); });
      renderSelection();
      el("loaded").hidden = false;
    } catch (error) {
      el("provenance").textContent = "Coverage snapshot unavailable";
      el("error-message").textContent = `The coverage data could not be loaded. ${error.message}. Try reloading or download the coverage CSV.`;
      el("error").hidden = false;
    }
  }
  load();
})();
