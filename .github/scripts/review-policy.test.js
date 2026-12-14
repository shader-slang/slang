// Unit tests for the review policy in review-policy.js.
// No deps; run with: node .github/scripts/review-policy.test.js
"use strict";

const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const {
  POLICY,
  COMMENT_MARKER,
  componentOf,
  isCompilerComponent,
  parseQualified,
  renderQualified,
  parseHistory,
  countCommitsPerComponent,
  addQualified,
  describeProgress,
  describeReview,
  summarizeReviews,
  formatJson,
  renderUpdate,
  classifyFile,
  isCommentLine,
  countAddedCodeLines,
  findStandingApprovers,
  evaluate,
  renderComment,
  renderNotApplicable,
  planApproval,
} = require("./review-policy.js");

const tests = [];
const test = (name, fn) => tests.push([name, fn]);

function qualifiedFor(login, components) {
  return new Map(components.map((component) => [component, new Set([login])]));
}

// A pull request by a committer who is qualified for `source/slang/ir-passes`
// and `tests` only, changing one file in each. Tests override single fields.
function input(overrides) {
  return {
    author: "dev",
    isCommitter: true,
    files: [
      { filename: "source/slang/ir-passes/slang-ir-foo.cpp", status: "modified", patch: "@@\n+int x;" },
      { filename: "tests/foo.slang", status: "modified", patch: "@@\n+int y;" },
    ],
    qualified: qualifiedFor("dev", ["source/slang/ir-passes", "tests"]),
    ...overrides,
  };
}

function failedRules(result) {
  return result.rules.filter((rule) => !rule.ok).map((rule) => rule.name);
}

test("componentOf names a component by its leading directories", () => {
  assert.strictEqual(componentOf("source/slang/ir-passes/slang-ir-foo.cpp"), "source/slang/ir-passes");
  assert.strictEqual(componentOf("source/slang/ir-passes/sub/x.cpp"), "source/slang/ir-passes");
  assert.strictEqual(componentOf("source/slang/hlsl.meta.slang"), "source/slang");
  assert.strictEqual(componentOf("source/core/slang-string.cpp"), "source/core");
  assert.strictEqual(componentOf("tools/slang-test/main.cpp"), "tools/slang-test");
  assert.strictEqual(componentOf("tests/bugs/a/b.slang"), "tests");
  assert.strictEqual(componentOf(".github/workflows/ci.yml"), ".github");
  assert.strictEqual(componentOf("CMakeLists.txt"), "(root)");
});

test("componentOf puts a grouped file into the group with the longest matching entry", () => {
  const inPasses = (name) => componentOf(`source/slang/ir-passes/${name}`);
  assert.strictEqual(inPasses("slang-ir-autodiff.h"), "source/slang/ir-passes/autodiff");
  assert.strictEqual(inPasses("slang-ir-autodiff-fwd.cpp"), "source/slang/ir-passes/autodiff");
  assert.strictEqual(inPasses("slang-ir-translate.cpp"), "source/slang/ir-passes/autodiff");
  assert.strictEqual(
    inPasses("slang-ir-translate-global-varying-var.cpp"),
    "source/slang/ir-passes/backend-legalization",
  );
  assert.strictEqual(inPasses("slang-ir-specialize-arrays.cpp"), "source/slang/ir-passes/specialization");
  assert.strictEqual(
    inPasses("slang-ir-specialize-resource-selections.cpp"),
    "source/slang/ir-passes/backend-legalization",
  );
  assert.strictEqual(inPasses("slang-ir-lower-com-methods.cpp"), "source/slang/ir-passes/cpu");
  assert.strictEqual(inPasses("slang-ir-ssa.cpp"), "source/slang/ir-passes/optimization");
  assert.strictEqual(inPasses("slang-ir-ssa-register-allocate.cpp"), "source/slang/ir-passes");
  assert.strictEqual(inPasses("slang-ir-link.cpp"), "source/slang/ir-passes");
});

test("isCompilerComponent covers source/slang and the components below it", () => {
  for (const component of ["source/slang", "source/slang/ir", "source/slang/ir-passes/autodiff"])
    assert.ok(isCompilerComponent(component), component);
  for (const component of [
    "source/slang/language-server",
    "source/core",
    "source/compiler-core",
    "source/slang-rt",
    "tools/slang-test",
    "tests",
  ])
    assert.ok(!isCompilerComponent(component), component);
});

test("the qualified list survives a render and parse round trip", () => {
  const qualified = new Map([
    ["tests", new Set(["zed", "Amy"])],
    ["source/slang/ir", new Set(["bob"])],
    ["docs", new Set()],
  ]);
  const text = renderQualified(qualified);
  assert.ok(text.indexOf("[source/slang/ir]") < text.indexOf("[tests]"), "components are sorted");
  assert.ok(text.indexOf("Amy") < text.indexOf("zed"), "logins are sorted without regard to case");
  assert.ok(!text.includes("[docs]"), "a component nobody is qualified for is left out");
  const parsed = parseQualified(text);
  assert.deepStrictEqual([...parsed.keys()], ["source/slang/ir", "tests"]);
  assert.deepStrictEqual([...parsed.get("tests")], ["Amy", "zed"]);
  assert.strictEqual(renderQualified(parsed), text);
});

test("parseQualified rejects a login outside any component", () => {
  assert.throws(() => parseQualified("# header\ndev\n[tests]\n"), /before any \[component\]/);
});

test("the checked-in qualified list is in the form the script writes", () => {
  const text = fs.readFileSync(path.join(__dirname, "..", "..", POLICY.qualifiedFile), "utf8");
  assert.strictEqual(renderQualified(parseQualified(text)), text.replace(/\r\n/g, "\n"));
});

test("parseHistory gives an older commit the path its file has today", () => {
  const history = parseHistory(
    [
      "@c3",
      "M\tsource/slang/ir/slang-ir.cpp",
      "@c2",
      "R099\tsource/slang/slang-ir.cpp\tsource/slang/ir/slang-ir.cpp",
      "@c1",
      "R090\tsource/slang/ir.cpp\tsource/slang/slang-ir.cpp",
      "@c0",
      "A\tsource/slang/ir.cpp",
      "",
    ].join("\n"),
  );
  assert.deepStrictEqual(history.map((commit) => commit.sha), ["c3", "c2", "c1", "c0"]);
  for (const commit of history) assert.deepStrictEqual(commit.paths, ["source/slang/ir/slang-ir.cpp"]);
});

test("parseHistory keeps a path that a newer file reuses after a rename", () => {
  const history = parseHistory(["@c2", "A\ta/x.cpp", "@c1", "R100\ta/x.cpp\tb/x.cpp", "@c0", "M\ta/x.cpp"].join("\n"));
  assert.deepStrictEqual(history.map((commit) => commit.paths[0]), ["a/x.cpp", "b/x.cpp", "b/x.cpp"]);
});

test("countCommitsPerComponent counts each of the author's commits once per component", () => {
  const history = [
    { sha: "a", paths: ["source/slang/ir/x.cpp", "source/slang/ir/y.cpp", "tests/t.slang"] },
    { sha: "b", paths: ["source/slang/ir/x.cpp"] },
    { sha: "other", paths: ["source/slang/ir/x.cpp"] },
  ];
  const counts = countCommitsPerComponent(history, new Set(["a", "b"]));
  assert.strictEqual(counts.get("source/slang/ir"), 2);
  assert.strictEqual(counts.get("tests"), 1);
});

test("countCommitsPerComponent ignores a mechanical commit", () => {
  const paths = Array.from({ length: POLICY.mechanicalCommitFiles + 1 }, (_, i) => `source/core/f${i}.cpp`);
  assert.strictEqual(countCommitsPerComponent([{ sha: "a", paths }], new Set(["a"])).size, 0);
});

test("addQualified lists a login once its commits reach the threshold", () => {
  const commits = (prefix, count, file) =>
    Array.from({ length: count }, (_, i) => ({ sha: `${prefix}${i}`, paths: [file] }));
  const history = [
    ...commits("ir", POLICY.qualifyingCommits, "source/slang/ir/x.cpp"),
    ...commits("ast", POLICY.qualifyingCommits - 1, "source/slang/ast/x.h"),
    ...commits("gone", POLICY.qualifyingCommits, "tools/removed/x.cpp"),
  ];
  const shas = new Map([["dev", new Set(history.map((commit) => commit.sha))]]);
  const existing = new Set(["source/slang/ir", "source/slang/ast"]);
  const qualified = addQualified(new Map(), history, shas, existing);
  assert.deepStrictEqual([...qualified.keys()], ["source/slang/ir"]);
  assert.deepStrictEqual([...qualified.get("source/slang/ir")], ["dev"]);
});

test("addQualified asks a large component for more commits", () => {
  const component = "source/slang/semantic-checking";
  const needed = POLICY.qualifyingCommitsFor[component];
  assert.ok(needed > POLICY.qualifyingCommits);
  const history = Array.from({ length: needed }, (_, i) => ({ sha: `s${i}`, paths: [`${component}/x.cpp`] }));
  const allShas = history.map((commit) => commit.sha);
  const listed = (shas) =>
    addQualified(new Map(), history, new Map([["dev", new Set(shas)]]), new Set([component])).has(component);
  assert.strictEqual(listed(allShas.slice(1)), false);
  assert.strictEqual(listed(allShas), true);
});

test("addQualified keeps the entries that are already listed", () => {
  const qualified = new Map([["source/slang/ir", new Set(["Byhand"])]]);
  const history = Array.from({ length: POLICY.qualifyingCommits }, (_, i) => ({
    sha: `s${i}`,
    paths: ["source/slang/ir/x.cpp"],
  }));
  const shas = new Map([["byhand", new Set(history.map((commit) => commit.sha))]]);
  addQualified(qualified, history, shas, new Set(["source/slang/ir"]));
  assert.deepStrictEqual([...qualified.get("source/slang/ir")], ["Byhand"]);
});

test("addQualified leaves out a login that the component excludes", () => {
  const component = "source/slang/ir";
  const qualified = new Map([[component, new Set(["!Dev"])]]);
  const history = Array.from({ length: POLICY.qualifyingCommits }, (_, i) => ({
    sha: `s${i}`,
    paths: [`${component}/x.cpp`],
  }));
  const shas = new Map([["dev", new Set(history.map((commit) => commit.sha))]]);
  addQualified(qualified, history, shas, new Set([component]));
  assert.deepStrictEqual([...qualified.get(component)], ["!Dev"]);

  // The excluding line does not list the login either.
  const files = [{ filename: `${component}/x.cpp`, status: "modified", patch: "@@\n+int x;" }];
  assert.strictEqual(evaluate(input({ files, qualified })).rules[1].reason, `not listed for \`${component}\``);
});

test("describeProgress gives the commits in the components that list the login and in the rest", () => {
  const qualified = new Map([
    ["source/slang/ir", new Set(["Dev"])],
    ["tests", new Set(["dev"])],
    ["docs", new Set(["!dev"])],
  ]);
  const counts = new Map([["source/slang/ir", 25], ["source/slang/ast", 12], ["docs", 40]]);
  assert.deepStrictEqual(describeProgress(qualified, "dev", counts), {
    login: "dev",
    generalist: false,
    compilerComponents: 1,
    requiredComponents: [{ name: "source/slang/semantic-checking", listed: false }],
    // `tests` lists the login without a commit of theirs, and `docs` excludes
    // the login.
    components: [
      { name: "source/slang/ast", compiler: true, commits: 12, needed: 20, listed: false },
      { name: "source/slang/ir", compiler: true, commits: 25, needed: 20, listed: true },
      { name: "tests", compiler: false, commits: 0, needed: 20, listed: true },
    ],
  });
});

test("describeProgress gives a generalist the requirements it meets and the same components", () => {
  const others = Array.from({ length: POLICY.generalistComponents }, (_, i) => `source/slang/c${i}`);
  const [required] = POLICY.generalistRequired;
  const qualified = qualifiedFor("dev", [...POLICY.generalistRequired, ...others]);
  const progress = describeProgress(qualified, "dev", new Map([[required, 60], ["docs", 3]]));
  assert.strictEqual(progress.generalist, true);
  assert.strictEqual(progress.compilerComponents, POLICY.generalistComponents + 1);
  assert.deepStrictEqual(progress.requiredComponents, [{ name: required, listed: true }]);
  assert.deepStrictEqual(
    progress.components.find((component) => component.name === required),
    { name: required, compiler: true, commits: 60, needed: POLICY.qualifyingCommitsFor[required], listed: true },
  );
  assert.deepStrictEqual(
    progress.components.find((component) => component.name === "docs"),
    { name: "docs", compiler: false, commits: 3, needed: POLICY.qualifyingCommits, listed: false },
  );
});

// Returns the time `hours` after `start`, in the form GitHub gives times in.
function hoursAfter(start, hours) {
  return new Date(Date.parse(start) + hours * 3600 * 1000).toISOString().replace(".000Z", "Z");
}

// A pull request by the committer `dev` as the script reads it from GitHub,
// created on a Monday. Tests override single fields.
const CREATED = "2026-03-02T00:00:00Z";
function pullRequest(overrides) {
  return {
    number: 1,
    title: "Change",
    isDraft: false,
    author: { login: "dev" },
    createdAt: CREATED,
    mergedAt: null,
    timelineItems: { nodes: [] },
    reviews: { nodes: [] },
    ...overrides,
  };
}

// A review that `login` submitted `hours` after the pull request was created.
function reviewAfter(hours, login, state, id = `${login}-${hours}`) {
  return { id, author: { login }, state, submittedAt: hoursAfter(CREATED, hours) };
}

const isTeamMember = (login) => ["dev", "amy", "bob"].includes(login.toLowerCase());

test("describeReview measures the wait for another committer's first review and first approval", () => {
  const pr = pullRequest({
    mergedAt: hoursAfter(CREATED, 36),
    reviews: {
      nodes: [
        reviewAfter(30, "bob", "APPROVED"),
        reviewAfter(1, "some-bot", "COMMENTED"),
        reviewAfter(2, "dev", "COMMENTED"),
        reviewAfter(3, "policy-app", "APPROVED"),
        reviewAfter(6, "Amy", "COMMENTED"),
      ],
    },
  });
  assert.deepStrictEqual(describeReview(pr, isTeamMember, "policy-app[bot]"), {
    ready: CREATED,
    firstReviewHours: 6,
    firstApprovalHours: 30,
    mergeHours: 36,
    approvedByPolicy: true,
  });
});

test("describeReview counts from the last time the pull request left the draft state before its review", () => {
  const pr = pullRequest({
    timelineItems: { nodes: [{ createdAt: hoursAfter(CREATED, 10) }, { createdAt: hoursAfter(CREATED, 20) }] },
    reviews: { nodes: [reviewAfter(12, "amy", "CHANGES_REQUESTED")] },
  });
  const review = describeReview(pr, isTeamMember, undefined);
  assert.strictEqual(review.ready, hoursAfter(CREATED, 10));
  assert.strictEqual(review.firstReviewHours, 2);
  assert.strictEqual(review.firstApprovalHours, null);
  assert.strictEqual(review.mergeHours, null);
});

test("describeReview takes an approval that a push dismissed for an approval", () => {
  const pr = pullRequest({
    timelineItems: {
      nodes: [
        { previousReviewState: "CHANGES_REQUESTED", review: { id: "withdrawn" } },
        { previousReviewState: "APPROVED", review: { id: "stale" } },
      ],
    },
    reviews: {
      nodes: [
        reviewAfter(4, "amy", "DISMISSED", "withdrawn"),
        reviewAfter(8, "bob", "DISMISSED", "stale"),
        reviewAfter(50, "bob", "APPROVED"),
      ],
    },
  });
  const review = describeReview(pr, isTeamMember, undefined);
  assert.strictEqual(review.firstReviewHours, 4);
  assert.strictEqual(review.firstApprovalHours, 8);
});

test("describeReview ignores a review after the merge and a policy approval that was dismissed", () => {
  const pr = pullRequest({
    mergedAt: hoursAfter(CREATED, 5),
    reviews: { nodes: [reviewAfter(1, "policy-app", "DISMISSED"), reviewAfter(9, "amy", "APPROVED")] },
  });
  assert.deepStrictEqual(describeReview(pr, isTeamMember, "policy-app"), {
    ready: CREATED,
    firstReviewHours: null,
    firstApprovalHours: null,
    mergeHours: 5,
    approvedByPolicy: false,
  });
});

// A pull request that merged `hours` after it was created at `created`, which
// `approver`, when there is one, approved `approvalHours` after its creation.
function mergedPullRequest(author, created, hours, approver, approvalHours) {
  const approval = () => ({
    id: "r",
    author: { login: approver },
    state: "APPROVED",
    submittedAt: hoursAfter(created, approvalHours),
  });
  return pullRequest({
    author: { login: author },
    createdAt: created,
    mergedAt: hoursAfter(created, hours),
    reviews: { nodes: approver ? [approval()] : [] },
  });
}

test("summarizeReviews summarizes the committers' merged pull requests by week and by author", () => {
  // The Wednesday of the week that starts on 2026-03-16, so the last whole
  // week starts on 2026-03-09.
  const now = new Date("2026-03-18T12:00:00Z");
  const merged = [
    mergedPullRequest("dev", "2026-03-09T00:00:00Z", 20, "amy", 10),
    mergedPullRequest("dev", "2026-03-09T06:00:00Z", 120, "amy", 100),
    mergedPullRequest("amy", "2026-03-12T00:00:00Z", 2, "policy-app", 1),
    mergedPullRequest("amy", "2026-03-13T00:00:00Z", 3),
    mergedPullRequest("outsider", "2026-03-12T00:00:00Z", 4, "amy", 1),
    mergedPullRequest("dev", "2026-03-16T00:00:00Z", 5, "amy", 1),
    mergedPullRequest("bob", "2026-02-10T00:00:00Z", 30, "dev", 24),
  ];
  const reviews = summarizeReviews(merged, [], isTeamMember, "policy-app[bot]", now);

  assert.strictEqual(reviews.weeks.length, POLICY.reviewWeeks);
  assert.strictEqual(reviews.weeks[reviews.weeks.length - 1], "2026-03-09");
  assert.strictEqual(reviews.trendWeeks, POLICY.reviewTrendWeeks);
  const lastWeek = (all) =>
    Object.fromEntries(Object.entries(all.weekly).map(([key, values]) => [key, values[values.length - 1]]));
  const week = {
    merged: 4,
    approved: 2,
    exempt: 1,
    unapproved: 1,
    firstReviewAverageHours: 55,
    firstApprovalAverageHours: 55,
    approvedWithin1Day: 1,
    approvedAfter3Days: 1,
    readyToMergeAverageHours: 70,
  };
  assert.deepStrictEqual(reviews.team.latest, week);
  assert.deepStrictEqual(lastWeek(reviews.team), { ...week, trailingFirstApprovalAverageHours: 55 });
  // The pull request of five weeks ago stays in the trailing average for the
  // four weeks that its week is part of.
  assert.deepStrictEqual(reviews.team.weekly.trailingFirstApprovalAverageHours.slice(-6), [null, 24, 24, 24, 24, 55]);
  assert.strictEqual(reviews.team.previous.merged, 1);
  assert.strictEqual(reviews.team.previous.firstApprovalAverageHours, 24);
  assert.strictEqual(reviews.team.total.merged, 5);
  assert.strictEqual(reviews.team.total.firstApprovalAverageHours, 44.7);

  assert.deepStrictEqual(Object.keys(reviews.authors), ["amy", "bob", "dev"]);
  assert.deepStrictEqual(reviews.authors.dev.total, {
    ...week,
    merged: 2,
    exempt: 0,
    unapproved: 0,
  });
  assert.deepStrictEqual(
    { merged: reviews.authors.amy.latest.merged, average: reviews.authors.amy.latest.firstApprovalAverageHours },
    { merged: 2, average: null },
  );
});

test("summarizeReviews lists the open pull requests that wait for a first review", () => {
  const now = new Date("2026-03-18T12:00:00Z");
  const openSince = (number, days, overrides) =>
    pullRequest({ number, createdAt: hoursAfter(now.toISOString(), -24 * days), ...overrides });
  const reviewedBy = (login, state) => ({
    reviews: { nodes: [{ id: "r", author: { login }, state, submittedAt: now.toISOString() }] },
  });
  const open = [
    openSince(1, 2),
    openSince(2, 5, reviewedBy("some-bot", "COMMENTED")),
    openSince(3, 3, { isDraft: true }),
    openSince(4, 3, reviewedBy("amy", "COMMENTED")),
    openSince(5, 3, reviewedBy("policy-app", "APPROVED")),
    openSince(6, 3, { author: { login: "outsider" } }),
    openSince(7, POLICY.reviewQueueDays + 10),
  ];
  const { waiting } = summarizeReviews([], open, isTeamMember, "policy-app[bot]", now);
  assert.deepStrictEqual(waiting, {
    queueDays: POLICY.reviewQueueDays,
    pullRequests: [
      { number: 2, title: "Change", author: "dev", days: 5 },
      { number: 1, title: "Change", author: "dev", days: 2 },
    ],
    older: 1,
  });
});

test("formatJson puts a list of numbers on one line and changes nothing else", () => {
  const value = { weekly: { merged: [1, null, 2.5], empty: [] }, names: ["a", "b"], title: "Fix [\n1\n]" };
  const text = formatJson(value);
  assert.deepStrictEqual(JSON.parse(text), value);
  assert.ok(text.includes('"merged": [1, null, 2.5]'), text);
  assert.ok(text.includes('"names": [\n    "a",\n    "b"\n  ]'), text);
});

test("renderUpdate names the logins that an update adds to each component", () => {
  const before = new Map([["tests", new Set(["amy"])]]);
  const after = new Map([
    ["tests", new Set(["amy", "zed", "Bob"])],
    ["source/slang/ir", new Set(["amy"])],
  ]);
  const body = renderUpdate(before, after);
  assert.match(body, /\n- `source\/slang\/ir`: `amy`\n- `tests`: `Bob`, `zed`\n/);
  assert.strictEqual(renderUpdate(after, after), "");
});

test("classifyFile separates tests and docs from code", () => {
  assert.strictEqual(classifyFile("tests/bugs/x.slang"), "test");
  assert.strictEqual(classifyFile("tools/slang-unit-test/unit-test-foo.cpp"), "test");
  assert.strictEqual(classifyFile("source/x.slang.expected"), "test");
  assert.strictEqual(classifyFile(".github/scripts/foo.test.js"), "test");
  assert.strictEqual(classifyFile("docs/user-guide/01.md"), "doc");
  assert.strictEqual(classifyFile("README.md"), "doc");
  assert.strictEqual(classifyFile("source/slang/slang.cpp"), "code");
  assert.strictEqual(classifyFile(".github/workflows/ci.yml"), "code");
});

test("isCommentLine recognizes the comment syntax of the file's language", () => {
  assert.ok(isCommentLine("a.cpp", "// note"));
  assert.ok(isCommentLine("a.h", "/* note"));
  assert.ok(isCommentLine("a.slang", "* continued"));
  assert.ok(!isCommentLine("a.cpp", "*p = 1;"));
  assert.ok(!isCommentLine("a.cpp", "#include <x>"));
  assert.ok(isCommentLine("a.lua", "-- note"));
  assert.ok(isCommentLine("ci.yml", "# note"));
  assert.ok(isCommentLine("CMakeLists.txt", "# note"));
  assert.ok(!isCommentLine("data.txt", "# not a known language"));
});

test("countAddedCodeLines counts added code only", () => {
  const patch = ["@@ -1,3 +1,6 @@", " int a;", "-int removed;", "+int b;", "+", "+// a comment", "+int c;"].join("\n");
  const files = [
    { filename: "source/a.cpp", status: "modified", patch },
    { filename: "tests/a.slang", status: "added", patch },
    { filename: "docs/a.md", status: "modified", patch },
  ];
  assert.strictEqual(countAddedCodeLines(files), 2);
});

test("countAddedCodeLines counts every added line of a file without a patch", () => {
  assert.strictEqual(countAddedCodeLines([{ filename: "source/a.cpp", status: "modified", additions: 5000 }]), 5000);
});

test("a qualified committer's small change is exempt", () => {
  const result = evaluate(input());
  assert.strictEqual(result.exempt, true);
  assert.deepStrictEqual(failedRules(result), []);
});

test("a login is matched without regard to case", () => {
  assert.strictEqual(evaluate(input({ author: "DEV" })).exempt, true);
});

test("an author who is not a committer needs a review", () => {
  const result = evaluate(input({ isCommitter: false }));
  assert.strictEqual(result.exempt, false);
  assert.deepStrictEqual(failedRules(result), ["The author is a committer"]);
});

test("a modified component the author is not listed for needs a review", () => {
  const files = [{ filename: "source/slang/ast/slang-ast-decl.h", status: "modified", patch: "@@\n+int x;" }];
  const result = evaluate(input({ files }));
  assert.deepStrictEqual(failedRules(result), ["The author is qualified for every modified component"]);
  assert.strictEqual(result.rules[1].reason, "not listed for `source/slang/ast`");
});

test("a file the pull request adds needs no qualification", () => {
  const files = [{ filename: "source/slang/ast/slang-ast-new.h", status: "added", patch: "@@\n+int x;" }];
  assert.strictEqual(evaluate(input({ files })).exempt, true);
});

test("a renamed file is judged by the component it comes from", () => {
  const files = [
    {
      filename: "source/slang/ir-passes/slang-ir-foo.cpp",
      previous_filename: "source/slang/ast/slang-ir-foo.cpp",
      status: "renamed",
    },
  ];
  assert.match(evaluate(input({ files })).rules[1].reason, /source\/slang\/ast/);
});

test("a generalist is qualified for every component except a specialist one", () => {
  const others = Array.from({ length: POLICY.generalistComponents }, (_, i) => `source/slang/c${i}`);
  const components = [...POLICY.generalistRequired, ...others].slice(0, POLICY.generalistComponents);
  const qualified = qualifiedFor("dev", components);
  const tool = [{ filename: "tools/slang-fiddle/main.cpp", status: "modified", patch: "@@\n+int x;" }];
  assert.strictEqual(evaluate(input({ files: tool, qualified })).exempt, true);

  const workflow = [{ filename: ".github/workflows/ci.yml", status: "modified", patch: "@@\n+x: 1" }];
  const result = evaluate(input({ files: workflow, qualified }));
  assert.deepStrictEqual(failedRules(result), ["The author is qualified for every modified component"]);

  const fewer = qualifiedFor("dev", components.slice(0, -1));
  assert.strictEqual(evaluate(input({ files: tool, qualified: fewer })).exempt, false);

  const withoutRequired = qualifiedFor("dev", others);
  assert.strictEqual(evaluate(input({ files: tool, qualified: withoutRequired })).exempt, false);
});

test("only a generalist is qualified for a generalist-only component", () => {
  const component = POLICY.generalistOnly[0];
  const files = [{ filename: `${component}/slang-emit-glsl.cpp`, status: "modified", patch: "@@\n+int x;" }];
  const listed = evaluate(input({ files, qualified: qualifiedFor("dev", [component]) }));
  assert.deepStrictEqual(failedRules(listed), ["The author is qualified for every modified component"]);
  assert.strictEqual(listed.rules[1].reason, `only a generalist is qualified for \`${component}\``);

  // A generalist needs no listing for the component.
  const others = Array.from({ length: POLICY.generalistComponents }, (_, i) => `source/slang/c${i}`);
  const generalist = qualifiedFor("dev", [...POLICY.generalistRequired, ...others]);
  assert.strictEqual(evaluate(input({ files, qualified: generalist })).exempt, true);

  // The two reasons of the rule are reported side by side.
  const mixed = [...files, { filename: "source/slang/ast/slang-ast-decl.h", status: "modified", patch: "@@\n+int x;" }];
  assert.strictEqual(
    evaluate(input({ files: mixed })).rules[1].reason,
    `not listed for \`source/slang/ast\`; only a generalist is qualified for \`${component}\``,
  );
});

test("an always-reviewed path needs a review, even when it is added", () => {
  const paths = [
    "include/slang.h",
    "external/foo/x.h",
    ".gitmodules",
    POLICY.qualifiedFile,
    ".github/scripts/review-policy.js",
    ".github/workflows/check-review-policy.yml",
    ".github/workflows/update-review-policy.yml",
  ];
  for (const filename of paths) {
    const result = evaluate(input({ files: [{ filename, status: "added", patch: "@@\n+x" }] }));
    assert.deepStrictEqual(failedRules(result), ["No always-reviewed path is changed"], filename);
  }
});

test("moving a file out of an always-reviewed path needs a review", () => {
  const files = [
    { filename: "source/core/slang.h", previous_filename: "include/slang.h", status: "renamed", patch: "" },
  ];
  const result = evaluate(input({ files, qualified: qualifiedFor("dev", ["include"]) }));
  assert.deepStrictEqual(failedRules(result), ["No always-reviewed path is changed"]);
  assert.match(renderComment(result), /no: `include\/slang.h` \|/);
});

test("a pull request with files GitHub does not list needs a review", () => {
  const result = evaluate(input({ changedFiles: 3001 }));
  assert.deepStrictEqual(failedRules(result), [`At most ${POLICY.maxAddedCodeLines} code lines are added, not counting comments, tests and docs`]);
  assert.match(renderComment(result), /GitHub lists only 2 of the 3001 changed files/);
});

test("more added code lines than the limit needs a review", () => {
  const patch = "@@\n" + "+int x;\n".repeat(POLICY.maxAddedCodeLines + 1);
  const files = [{ filename: "source/slang/ir-passes/slang-ir-foo.cpp", status: "modified", patch }];
  const result = evaluate(input({ files }));
  assert.deepStrictEqual(failedRules(result), [`At most ${POLICY.maxAddedCodeLines} code lines are added, not counting comments, tests and docs`]);

  const testFiles = [{ filename: "tests/big.slang", status: "modified", patch }];
  assert.strictEqual(evaluate(input({ files: testFiles })).exempt, true);
});

test("renderComment states the verdict and every failed rule's reason", () => {
  const exempt = renderComment(evaluate(input()));
  assert.ok(exempt.startsWith(COMMENT_MARKER));
  assert.match(exempt, /\*\*Eligible for auto-approval based on the review policy\.\*\*/);

  const needsReview = renderComment(evaluate(input({ isCommitter: false })));
  assert.match(needsReview, /needs a human review/);
  assert.match(needsReview, /\| The author is a committer \| no: `dev` is not a member of the `dev` team/);
});

test("renderComment links the progress page of an author who is a committer", () => {
  const link = `[The author's progress page](${POLICY.progressPage}#dev)`;
  assert.ok(renderComment(evaluate(input())).includes(link));
  assert.doesNotMatch(renderComment(evaluate(input({ isCommitter: false }))), /progress page/);
});

test("renderNotApplicable names the branch that the policy applies to", () => {
  const body = renderNotApplicable("h-slang", "master");
  assert.ok(body.startsWith(COMMENT_MARKER));
  assert.match(body, /applies to pull requests against `master`\. This pull request is against `h-slang`/);
});

test("renderComment says that the policy approves only when an approver is configured", () => {
  const reportOnly = renderComment(evaluate(input()));
  assert.match(reportOnly, /report only/);
  assert.match(reportOnly, /does not approve or block/);
  assert.doesNotMatch(reportOnly, /Auto-approved/);

  const approving = renderComment(evaluate(input()), "policy[bot]");
  assert.match(approving, /\*\*Auto-approved based on the review policy\.\*\*/);
  assert.doesNotMatch(approving, /report only|does not approve/);

  const needsReview = renderComment(evaluate(input({ isCommitter: false })), "policy[bot]");
  assert.match(needsReview, /needs a human review/);
  assert.doesNotMatch(needsReview, /auto-approv/i);
});

test("renderComment does not tell people that an approved pull request needs no review", () => {
  const files = [{ filename: "source/slang/ast/slang-ast-decl.h", status: "modified", patch: "@@\n+int x;" }];
  const results = [evaluate(input()), evaluate(input({ files, standingApprovers: ["alice"] }))];
  for (const result of results)
    for (const approver of [undefined, "policy[bot]"])
      assert.doesNotMatch(renderComment(result, approver), /no human review|without a(nother)? (human )?review/);
});

test("planApproval approves the head commit of an exempt pull request once", () => {
  const review = (id, login, state, commit) => ({ id, state, commit_id: commit, user: { login } });
  const reviews = [
    review(1, "someone", "APPROVED", "head"),
    review(2, "Policy[bot]", "COMMENTED", "head"),
    review(3, "policy[bot]", "APPROVED", "old"),
    { id: 4, state: "APPROVED", commit_id: "head", user: { login: null } },
  ];
  assert.deepStrictEqual(planApproval(reviews, "policy[bot]", "head", false), { approve: true, dismiss: [] });

  const approved = [...reviews, review(5, "Policy[bot]", "APPROVED", "head")];
  assert.deepStrictEqual(planApproval(approved, "policy[bot]", "head", false), { approve: false, dismiss: [] });
});

test("planApproval dismisses the approver's approvals when a review is needed", () => {
  const reviews = [
    { id: 1, state: "APPROVED", commit_id: "head", user: { login: "someone" } },
    { id: 2, state: "APPROVED", commit_id: "old", user: { login: "policy[bot]" } },
    { id: 3, state: "APPROVED", commit_id: "head", user: { login: "policy[bot]" } },
    { id: 4, state: "DISMISSED", commit_id: "head", user: { login: "policy[bot]" } },
  ];
  assert.deepStrictEqual(planApproval(reviews, "policy[bot]", "head", true), { approve: false, dismiss: [2, 3] });
});

// Reviews of a pull request by `dev`, in the order they were submitted.
function reviewBy(id, login, state, type = "User") {
  return { id, state, commit_id: "old", user: { login, type } };
}

test("findStandingApprovers keeps an approval that a push dismissed", () => {
  const reviews = [
    reviewBy(1, "alice", "DISMISSED"),
    reviewBy(2, "bob", "DISMISSED"),
    reviewBy(3, "carol", "APPROVED"),
    reviewBy(4, "alice", "COMMENTED"),
  ];
  // Review 1 was dismissed by a push. Review 2 was dismissed by a person, or
  // was a change request, so `bob` has no standing opinion.
  const approvers = findStandingApprovers(reviews, new Set([1]), "dev", () => true);
  assert.deepStrictEqual(approvers, ["alice", "carol"]);
});

test("findStandingApprovers ignores reviewers who cannot approve", () => {
  const reviews = [
    reviewBy(1, "outsider", "APPROVED"),
    reviewBy(2, "policy[bot]", "APPROVED", "Bot"),
    reviewBy(3, "DEV", "APPROVED"),
    { id: 4, state: "APPROVED", commit_id: "old", user: null },
  ];
  const canApprove = (login) => login !== "outsider";
  assert.deepStrictEqual(findStandingApprovers(reviews, new Set(), "dev", canApprove), []);
});

test("findStandingApprovers goes by each reviewer's last opinion", () => {
  const withdrawn = [reviewBy(1, "alice", "APPROVED"), reviewBy(2, "alice", "CHANGES_REQUESTED")];
  assert.deepStrictEqual(findStandingApprovers(withdrawn, new Set(), "dev", () => true), []);

  const resolved = [reviewBy(1, "alice", "CHANGES_REQUESTED"), reviewBy(2, "alice", "APPROVED")];
  assert.deepStrictEqual(findStandingApprovers(resolved, new Set(), "dev", () => true), ["alice"]);

  // Nobody's approval stands while another reviewer requests changes.
  const blocked = [reviewBy(1, "alice", "APPROVED"), reviewBy(2, "bob", "CHANGES_REQUESTED")];
  assert.deepStrictEqual(findStandingApprovers(blocked, new Set(), "dev", () => true), []);
});

test("an earlier approval carries over to a committer's later commits", () => {
  const files = [{ filename: "source/slang/ast/slang-ast-decl.h", status: "modified", patch: "@@\n+int x;" }];
  const result = evaluate(input({ files, standingApprovers: ["alice"] }));
  assert.strictEqual(result.exempt, false);
  assert.deepStrictEqual(result.carriedFrom, ["alice"]);
  assert.strictEqual(result.needsReview, false);
  const carried = /: `alice` approved an earlier commit, and the approval carries over to the new commits/;
  assert.match(renderComment(result), new RegExp("Eligible for auto-approval based on the review policy" + carried.source));
  assert.match(renderComment(result, "policy[bot]"), new RegExp("Auto-approved based on the review policy" + carried.source));

  assert.strictEqual(evaluate(input({ files })).needsReview, true);
  assert.strictEqual(evaluate(input({ standingApprovers: ["alice"] })).carriedFrom.length, 0, "exempt already");
});

test("an earlier approval does not carry over to a non-committer or to an always-reviewed path", () => {
  const outsider = evaluate(input({ isCommitter: false, standingApprovers: ["alice"] }));
  assert.strictEqual(outsider.needsReview, true);

  const files = [{ filename: "include/slang.h", status: "modified", patch: "@@\n+int x;" }];
  const publicApi = evaluate(
    input({ files, qualified: qualifiedFor("dev", ["include"]), standingApprovers: ["alice"] }),
  );
  assert.strictEqual(publicApi.needsReview, true);
  assert.deepStrictEqual(publicApi.carriedFrom, []);

  const unlisted = evaluate(input({ changedFiles: 3001, standingApprovers: ["alice"] }));
  assert.strictEqual(unlisted.needsReview, true);
});

(async () => {
  let passed = 0, failed = 0;
  for (const [name, fn] of tests) {
    try {
      await fn();
      passed++;
    } catch (error) {
      failed++;
      console.error(`FAIL: ${name}\n  ${(error && error.stack) || error}`);
    }
  }
  console.log(`${passed} passed, ${failed} failed`);
  process.exit(failed ? 1 : 0);
})();
