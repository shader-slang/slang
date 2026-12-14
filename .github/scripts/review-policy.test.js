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
  listProgress,
  renderProgressPage,
  renderProgressIndex,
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

test("listProgress orders the components that do not list the login by how near they are", () => {
  const qualified = new Map([
    ["tests", new Set(["Dev"])],
    ["docs", new Set(["!dev"])],
  ]);
  const large = "source/slang/semantic-checking";
  const counts = new Map([
    ["tests", 40],
    ["docs", 40],
    ["source/slang/ir", 5],
    [large, POLICY.qualifyingCommitsFor[large] / 2],
  ]);
  assert.deepStrictEqual(listProgress(qualified, "dev", counts), [
    { component: large, commits: POLICY.qualifyingCommitsFor[large] / 2, needed: POLICY.qualifyingCommitsFor[large] },
    { component: "source/slang/ir", commits: 5, needed: POLICY.qualifyingCommits },
  ]);
});

test("renderProgressPage shows the commits in the components that list the login and in the rest", () => {
  const qualified = qualifiedFor("dev", ["source/slang/ir", "tests"]);
  const counts = new Map([["source/slang/ir", 25], ["tests", 20], ["source/slang/ast", 12], ["docs", 3]]);
  const page = renderProgressPage(qualified, "dev", counts, "Updated.");
  assert.match(page, /^# Review policy: progress of `dev`\n/);
  assert.match(page, /only a generalist is qualified for `source\/slang\/emission`\./);
  assert.match(page, /\n\| Listed for at least 8 compiler components \| listed for 1 \| not met \|\n/);
  assert.match(page, /\n\| Listed for `source\/slang\/semantic-checking` \| not listed \| not met \|\n/);
  assert.match(page, /\n`dev` is not a generalist\.\n/);
  assert.match(page, /list the account\n\n(\|.*\n){2}\| `source\/slang\/ir` \| yes \| 25 \| 20 \|\n\| `tests` \| no \| 20 \| 20 \|\n/);
  assert.match(page, /\n\| `source\/slang\/ast` \| yes \| 12 \| 20 \|\n\| `docs` \| no \| 3 \| 20 \|\n/);
  assert.doesNotMatch(page, /edited by hand/);
  assert.match(page, /\nUpdated\.\n$/);
  assert.doesNotMatch(renderProgressPage(new Map(), "new", new Map(), "Updated."), /Components that list/);
});

test("renderProgressPage gives a generalist the same tables and the requirements it meets", () => {
  const others = Array.from({ length: POLICY.generalistComponents }, (_, i) => `source/slang/c${i}`);
  const [required] = POLICY.generalistRequired;
  const qualified = qualifiedFor("dev", [...POLICY.generalistRequired, ...others]);
  const counts = new Map([[required, 60], [".github", 4], ["docs", 3]]);
  const page = renderProgressPage(qualified, "dev", counts, "Updated.");
  assert.match(page, /\n\| Listed for at least 8 compiler components \| listed for 9 \| met \|\n/);
  assert.match(page, /\n\| Listed for `source\/slang\/semantic-checking` \| listed \| met \|\n/);
  assert.match(page, /\n`dev` is a generalist\.\n/);
  assert.match(page, /\n\| `source\/slang\/semantic-checking` \| yes \| 60 \| 50 \|\n/);
  assert.match(page, /\n\| `\.github` \| no \| 4 \| 20 \|\n\| `docs` \| no \| 3 \| 20 \|\n/);
});

test("renderProgressPage explains a listed component that has fewer commits than it needs", () => {
  const page = renderProgressPage(qualifiedFor("dev", ["tests"]), "dev", new Map([["tests", 3]]), "Updated.");
  assert.match(page, /\n\| `tests` \| no \| 3 \| 20 \|\n\nA component can list an account that has fewer commits/);
});

test("renderProgressIndex links the page of every login", () => {
  const index = renderProgressIndex(["zed", "Amy"], "Updated.");
  assert.match(index, /\n- \[`Amy`\]\(Amy\.md\)\n- \[`zed`\]\(zed\.md\)\n/);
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
  assert.deepStrictEqual(failedRules(result), [`At most ${POLICY.maxAddedCodeLines} code lines are added`]);
  assert.match(renderComment(result), /GitHub lists only 2 of the 3001 changed files/);
});

test("more added code lines than the limit needs a review", () => {
  const patch = "@@\n" + "+int x;\n".repeat(POLICY.maxAddedCodeLines + 1);
  const files = [{ filename: "source/slang/ir-passes/slang-ir-foo.cpp", status: "modified", patch }];
  const result = evaluate(input({ files }));
  assert.deepStrictEqual(failedRules(result), [`At most ${POLICY.maxAddedCodeLines} code lines are added`]);

  const testFiles = [{ filename: "tests/big.slang", status: "modified", patch }];
  assert.strictEqual(evaluate(input({ files: testFiles })).exempt, true);
});

test("renderComment states the verdict and every failed rule's reason", () => {
  const exempt = renderComment(evaluate(input()));
  assert.ok(exempt.startsWith(COMMENT_MARKER));
  assert.match(exempt, /could merge without a human review/);

  const needsReview = renderComment(evaluate(input({ isCommitter: false })));
  assert.match(needsReview, /needs a human review/);
  assert.match(needsReview, /\| The author is a committer \| no: `dev` is not a member of the `dev` team/);
});

test("renderNotApplicable names the branch that the policy applies to", () => {
  const body = renderNotApplicable("h-slang", "master");
  assert.ok(body.startsWith(COMMENT_MARKER));
  assert.match(body, /applies to pull requests against `master`\. This pull request is against `h-slang`/);
});

test("renderComment names the approver only when one is configured", () => {
  const reportOnly = renderComment(evaluate(input()));
  assert.match(reportOnly, /report only/);
  assert.match(reportOnly, /does not approve or block/);

  const approving = renderComment(evaluate(input()), "policy[bot]");
  assert.match(approving, /needs no human review, and `policy\[bot\]` approves it/);
  assert.doesNotMatch(approving, /report only|does not approve/);

  const needsReview = renderComment(evaluate(input({ isCommitter: false })), "policy[bot]");
  assert.match(needsReview, /needs a human review/);
  assert.doesNotMatch(needsReview, /approves it/);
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
  assert.match(renderComment(result), /`alice` approved an earlier commit, so the new commits could merge/);
  assert.match(renderComment(result, "policy[bot]"), /`policy\[bot\]` carries that approval over/);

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
