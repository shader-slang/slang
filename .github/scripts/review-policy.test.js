// Unit tests for the review policy in review-policy.js.
// No deps; run with: node .github/scripts/review-policy.test.js
"use strict";

const assert = require("node:assert");
const {
  POLICY,
  COMMENT_MARKER,
  componentOf,
  compilerComponentsOf,
  parseHistory,
  countFamiliarity,
  classifyFile,
  isCommentLine,
  countAddedCodeLines,
  evaluate,
  renderComment,
} = require("./review-policy.js");

const tests = [];
const test = (name, fn) => tests.push([name, fn]);

// A pull request by a committer who is familiar with `source/slang/ir-passes`
// and `tests` only, changing one file in each. Tests override single fields.
function input(overrides) {
  return {
    author: "dev",
    hasWriteAccess: true,
    files: [
      { filename: "source/slang/ir-passes/slang-ir-foo.cpp", status: "modified", patch: "@@\n+int x;" },
      { filename: "tests/foo.slang", status: "modified", patch: "@@\n+int y;" },
    ],
    familiarity: new Map([
      ["source/slang/ir-passes", POLICY.familiarCommits],
      ["tests", POLICY.familiarCommits],
    ]),
    compilerComponents: new Set(["source/slang/ir-passes", "source/slang/ast", "source/core"]),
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

test("compilerComponentsOf keeps only the compiler's components", () => {
  const components = compilerComponentsOf([
    "source/slang/ir/slang-ir.cpp",
    "source/slang/slang.cpp",
    "source/core/slang-string.cpp",
    "source/slang-rt/slang-rt.cpp",
    "tools/slang-test/main.cpp",
  ]);
  assert.deepStrictEqual([...components].sort(), ["source/core", "source/slang", "source/slang/ir"]);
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

test("countFamiliarity counts each of the author's commits once per component", () => {
  const history = [
    { sha: "a", paths: ["source/slang/ir/x.cpp", "source/slang/ir/y.cpp", "tests/t.slang"] },
    { sha: "b", paths: ["source/slang/ir/x.cpp"] },
    { sha: "other", paths: ["source/slang/ir/x.cpp"] },
  ];
  const counts = countFamiliarity(history, new Set(["a", "b"]));
  assert.strictEqual(counts.get("source/slang/ir"), 2);
  assert.strictEqual(counts.get("tests"), 1);
});

test("countFamiliarity gives no credit for a mechanical commit", () => {
  const paths = Array.from({ length: POLICY.mechanicalCommitFiles + 1 }, (_, i) => `source/core/f${i}.cpp`);
  assert.strictEqual(countFamiliarity([{ sha: "a", paths }], new Set(["a"])).size, 0);
});

test("classifyFile separates tests and docs from code", () => {
  assert.strictEqual(classifyFile("tests/bugs/x.slang"), "test");
  assert.strictEqual(classifyFile("tools/slang-unit-test/unit-test-foo.cpp"), "test");
  assert.strictEqual(classifyFile("source/x.slang.expected"), "test");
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

test("a familiar committer's small change is exempt", () => {
  const result = evaluate(input());
  assert.strictEqual(result.exempt, true);
  assert.deepStrictEqual(failedRules(result), []);
});

test("an author without write access needs a review", () => {
  const result = evaluate(input({ hasWriteAccess: false }));
  assert.strictEqual(result.exempt, false);
  assert.deepStrictEqual(failedRules(result), ["The author has write access"]);
});

test("a modified component the author does not know needs a review", () => {
  const files = [{ filename: "source/slang/ast/slang-ast-decl.h", status: "modified", patch: "@@\n+int x;" }];
  const result = evaluate(input({ files, familiarity: new Map([["source/slang/ast", 3]]) }));
  assert.deepStrictEqual(failedRules(result), ["The author is familiar with every modified component"]);
  assert.match(result.rules[1].reason, /`source\/slang\/ast` \(3 of 20 commits\)/);
});

test("a file the pull request adds needs no familiarity", () => {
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

test("a generalist is familiar with every component except a specialist one", () => {
  const compilerComponents = new Set();
  const familiarity = new Map();
  for (let i = 0; i < POLICY.generalistComponents; i++) {
    compilerComponents.add(`source/slang/c${i}`);
    familiarity.set(`source/slang/c${i}`, POLICY.familiarCommits);
  }
  const tool = [{ filename: "tools/slang-fiddle/main.cpp", status: "modified", patch: "@@\n+int x;" }];
  assert.strictEqual(evaluate(input({ files: tool, familiarity, compilerComponents })).exempt, true);

  const workflow = [{ filename: ".github/workflows/ci.yml", status: "modified", patch: "@@\n+x: 1" }];
  const result = evaluate(input({ files: workflow, familiarity, compilerComponents }));
  assert.deepStrictEqual(failedRules(result), ["The author is familiar with every modified component"]);
});

test("an always-reviewed path needs a review, even when it is added", () => {
  for (const filename of ["include/slang.h", "external/foo/x.h", ".gitmodules", ".github/scripts/review-policy.js"]) {
    const familiarity = new Map([[componentOf(filename), POLICY.familiarCommits]]);
    const result = evaluate(input({ files: [{ filename, status: "added", patch: "@@\n+x" }], familiarity }));
    assert.deepStrictEqual(failedRules(result), ["No always-reviewed path is changed"], filename);
  }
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

  const needsReview = renderComment(evaluate(input({ hasWriteAccess: false })));
  assert.match(needsReview, /needs a human review/);
  assert.match(needsReview, /\| The author has write access \| no: `dev` has no write access/);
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
