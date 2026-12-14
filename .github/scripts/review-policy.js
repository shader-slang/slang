// Review policy: decides whether a pull request could merge without a human
// review, and reports the decision as one comment on the pull request.
//
// The rules and the reasons for them are in
// .github/workflows/check-review-policy.md. This script only reports. It never
// approves, blocks or changes a pull request.
//
// Usage:
//   node .github/scripts/review-policy.js --repo <owner/name> --pr <number> [--ref <ref>] [--dry-run]
//
// No deps. `gh` supplies the API, authenticated by GH_TOKEN, and `git` supplies
// the history of <ref>, which defaults to HEAD and must be the default branch.
"use strict";

const { execFileSync } = require("node:child_process");
const fs = require("node:fs");

const POLICY = {
  // An author is familiar with a component once this many of their own commits
  // on the default branch have touched it.
  familiarCommits: 20,
  // A commit that touches more files than this is a mechanical change, such as
  // a mass rename, and earns no familiarity.
  mechanicalCommitFiles: 150,
  // Directories whose children are components of their own. Any other path
  // belongs to the component named by its first directory.
  componentParents: ["source/slang", "source", "tools"],
  // The components that make up the compiler.
  compilerRoots: ["source/slang", "source/core", "source/compiler-core"],
  // An author familiar with this many compiler components counts as familiar
  // with every component, except the ones in `specialistComponents`.
  generalistComponents: 8,
  specialistComponents: [".github"],
  // A change to one of these paths always needs a review: the public API, the
  // pinned dependencies, and this policy itself.
  alwaysReviewed: [
    "include/",
    "external/",
    ".gitmodules",
    ".github/scripts/review-policy",
    ".github/workflows/check-review-policy",
  ],
  // The largest number of added code lines a pull request may have. Tests,
  // docs, comments and blank lines do not count, and neither do removed lines.
  maxAddedCodeLines: 1000,
};

const COMMENT_MARKER = "<!-- review-policy -->";
const POLICY_DOC = ".github/workflows/check-review-policy.md";

const C_STYLE_COMMENTS = [
  ".c", ".cc", ".cpp", ".h", ".hpp", ".inl", ".slang", ".hlsl", ".glsl", ".metal", ".wgsl",
  ".cs", ".java", ".js", ".ts", ".m", ".mm", ".cu", ".capdef",
];
const HASH_COMMENTS = [".py", ".sh", ".yml", ".yaml", ".cmake", ".toml", ".ps1"];

// Returns the component a path belongs to, for example `source/slang/ir-passes`
// for a file below that directory and `tests` for any test.
function componentOf(path) {
  const dirs = path.split("/").slice(0, -1);
  if (dirs.length === 0) return "(root)";
  let depth = 1;
  for (const parent of POLICY.componentParents) {
    const parentDepth = parent.split("/").length;
    if (dirs.slice(0, parentDepth).join("/") === parent) depth = Math.max(depth, parentDepth + 1);
  }
  return dirs.slice(0, depth).join("/");
}

// Returns the compiler components that exist in the tree.
function compilerComponentsOf(treePaths) {
  const result = new Set();
  for (const path of treePaths) {
    const component = componentOf(path);
    if (POLICY.compilerRoots.some((root) => component === root || component.startsWith(root + "/")))
      result.add(component);
  }
  return result;
}

// Parses `git log -M --name-status --format=@%H`, newest commit first, into a
// list of commits with the paths each touched. Every path is given as the file
// is named today, so that a commit counts toward the component its file has
// now: a rename maps each older mention of the file to its current path.
function parseHistory(log) {
  const history = [];
  const currentPath = new Map();
  for (const line of log.split("\n")) {
    if (line.startsWith("@")) {
      history.push({ sha: line.slice(1), paths: [] });
      continue;
    }
    if (!line || !history.length) continue;
    const fields = line.split("\t");
    const path = fields[fields.length - 1];
    const current = currentPath.get(path) || path;
    if (fields[0].startsWith("R")) currentPath.set(fields[1], current);
    history[history.length - 1].paths.push(current);
  }
  return history;
}

// Counts, per component, the author's commits that touched it.
function countFamiliarity(history, authorShas) {
  const counts = new Map();
  for (const { sha, paths } of history) {
    if (!authorShas.has(sha) || paths.length > POLICY.mechanicalCommitFiles) continue;
    for (const component of new Set(paths.map(componentOf)))
      counts.set(component, (counts.get(component) || 0) + 1);
  }
  return counts;
}

// Returns "test", "doc" or "code" for a changed path.
function classifyFile(path) {
  if (path.startsWith("tests/") || path.includes("unit-test") || path.endsWith(".expected"))
    return "test";
  if (path.startsWith("docs/") || path.endsWith(".md")) return "doc";
  return "code";
}

// Tells whether a non-blank line is a comment, judged from the line alone. A
// line inside a block comment that has no leading `*` therefore counts as code.
function isCommentLine(path, text) {
  const name = path.slice(path.lastIndexOf("/") + 1);
  if (C_STYLE_COMMENTS.some((ext) => name.endsWith(ext)))
    return text.startsWith("//") || text.startsWith("/*") || text.startsWith("*/") ||
      text === "*" || text.startsWith("* ");
  if (name.endsWith(".lua")) return text.startsWith("--");
  if (name === "CMakeLists.txt" || HASH_COMMENTS.some((ext) => name.endsWith(ext)))
    return text.startsWith("#");
  return false;
}

// Counts the added code lines of a pull request from the patches of its files.
function countAddedCodeLines(files) {
  let total = 0;
  for (const file of files) {
    if (classifyFile(file.filename) !== "code") continue;
    // GitHub leaves the patch out for a very large diff, so every added line of
    // such a file counts.
    if (typeof file.patch !== "string") {
      total += file.additions || 0;
      continue;
    }
    for (const line of file.patch.split("\n")) {
      if (!line.startsWith("+")) continue;
      const text = line.slice(1).trim();
      if (text && !isCommentLine(file.filename, text)) total++;
    }
  }
  return total;
}

function isAlwaysReviewed(path) {
  return POLICY.alwaysReviewed.some((entry) => path === entry || path.startsWith(entry));
}

// Applies the four rules to a pull request and returns one entry per rule, each
// with `ok` and, when it fails, the `reason` a review is needed.
function evaluate({ author, hasWriteAccess, files, familiarity, compilerComponents }) {
  const isFamiliar = (component) => (familiarity.get(component) || 0) >= POLICY.familiarCommits;
  const familiarCompilerComponents = [...compilerComponents].filter(isFamiliar).length;
  const generalist = familiarCompilerComponents >= POLICY.generalistComponents;

  // A file the pull request adds has no earlier state to be familiar with. A
  // renamed file is judged by the component it comes from.
  const modified = new Set();
  for (const file of files) {
    if (file.status === "added" || file.status === "copied") continue;
    modified.add(componentOf(file.previous_filename || file.filename));
  }
  const unfamiliar = [...modified]
    .filter((c) => !isFamiliar(c) && !(generalist && !POLICY.specialistComponents.includes(c)))
    .sort();
  const alwaysReviewed = files.map((file) => file.filename).filter(isAlwaysReviewed).sort();
  const addedCodeLines = countAddedCodeLines(files);

  const rules = [
    {
      name: "The author has write access",
      ok: hasWriteAccess,
      reason: `\`${author}\` has no write access to this repository`,
    },
    {
      name: "The author is familiar with every modified component",
      ok: unfamiliar.length === 0,
      reason: unfamiliar
        .map((c) => `\`${c}\` (${familiarity.get(c) || 0} of ${POLICY.familiarCommits} commits)`)
        .join(", "),
    },
    {
      name: "No always-reviewed path is changed",
      ok: alwaysReviewed.length === 0,
      reason: alwaysReviewed.map((path) => `\`${path}\``).join(", "),
    },
    {
      name: `At most ${POLICY.maxAddedCodeLines} code lines are added`,
      ok: addedCodeLines <= POLICY.maxAddedCodeLines,
      reason: `${addedCodeLines} added code lines`,
    },
  ];
  return {
    exempt: rules.every((rule) => rule.ok),
    rules,
    addedCodeLines,
    familiarCompilerComponents,
    compilerComponentCount: compilerComponents.size,
  };
}

// Renders the decision as the body of the pull request comment.
function renderComment(result) {
  const lines = [
    COMMENT_MARKER,
    "### Review policy (report only)",
    "",
    result.exempt
      ? "**This pull request could merge without a human review.**"
      : "**This pull request needs a human review.**",
    "",
    "| Rule | Result |",
    "| --- | --- |",
  ];
  for (const rule of result.rules) lines.push(`| ${rule.name} | ${rule.ok ? "yes" : "no: " + rule.reason} |`);
  lines.push(
    "",
    `The author is familiar with ${result.familiarCompilerComponents} of ` +
      `${result.compilerComponentCount} compiler components, and the pull request adds ` +
      `${result.addedCodeLines} code lines.`,
    "",
    `This check only reports. It does not approve or block the pull request. The rules are in \`${POLICY_DOC}\`.`,
  );
  return lines.join("\n") + "\n";
}

function run(command, args, input) {
  return execFileSync(command, args, { input, encoding: "utf8", maxBuffer: 1 << 30 });
}

// Returns the lines that `jq` prints for every page of a GitHub API list.
function ghLines(path, jq) {
  return run("gh", ["api", path, "--paginate", "--jq", jq]).split("\n").filter(Boolean);
}

function readHistory(ref) {
  return parseHistory(run("git", [
    "-c", "core.quotePath=false",
    "log", "--no-merges", "-M", "--name-status", "--format=@%H", ref,
  ]));
}

// Tells whether a user can push to the repository. A bot account or a user the
// API does not know cannot.
function readWriteAccess(repo, author, authorType) {
  if (authorType !== "User") return false;
  try {
    return run("gh", [
      "api", `repos/${repo}/collaborators/${author}/permission`, "--jq", ".user.permissions.push",
    ]).trim() === "true";
  } catch (error) {
    if (String(error.stderr || "").includes("HTTP 404")) return false;
    throw error;
  }
}

// Gathers everything `evaluate` needs for one pull request.
function loadInput(repo, number, ref) {
  const pr = JSON.parse(run("gh", [
    "api", `repos/${repo}/pulls/${number}`,
    "--jq", "{author: .user.login, authorType: .user.type, base: .base.ref}",
  ]));
  const files = ghLines(
    `repos/${repo}/pulls/${number}/files?per_page=100`,
    ".[] | {filename, previous_filename, status, additions, patch}",
  ).map((line) => JSON.parse(line));
  const hasWriteAccess = readWriteAccess(repo, pr.author, pr.authorType);
  // GitHub attributes commits to an account by its registered e-mail addresses,
  // so this list also covers commits made under an older name or address.
  const authorShas = new Set(
    pr.authorType === "User"
      ? ghLines(`repos/${repo}/commits?author=${pr.author}&sha=${pr.base}&per_page=100`, ".[].sha")
      : [],
  );
  const treePaths = run("git", ["ls-tree", "-r", "--name-only", ref, "--", ...POLICY.compilerRoots])
    .split("\n")
    .filter(Boolean);
  return {
    author: pr.author,
    hasWriteAccess,
    files,
    familiarity: countFamiliarity(readHistory(ref), authorShas),
    compilerComponents: compilerComponentsOf(treePaths),
  };
}

// Creates the policy comment, or updates the one an earlier run left.
function postComment(repo, number, body) {
  const ids = ghLines(
    `repos/${repo}/issues/${number}/comments?per_page=100`,
    `.[] | select(.user.type == "Bot" and (.body | startswith("${COMMENT_MARKER}"))) | .id`,
  );
  const payload = JSON.stringify({ body });
  if (ids.length)
    run("gh", ["api", "-X", "PATCH", `repos/${repo}/issues/comments/${ids[0]}`, "--input", "-"], payload);
  else run("gh", ["api", "-X", "POST", `repos/${repo}/issues/${number}/comments`, "--input", "-"], payload);
}

function main(argv) {
  const options = { ref: "HEAD", dryRun: false };
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === "--repo") options.repo = argv[++i];
    else if (argv[i] === "--pr") options.pr = argv[++i];
    else if (argv[i] === "--ref") options.ref = argv[++i];
    else if (argv[i] === "--dry-run") options.dryRun = true;
    else throw new Error(`unknown argument: ${argv[i]}`);
  }
  if (!options.repo || !/^\d+$/.test(options.pr || ""))
    throw new Error("usage: review-policy.js --repo <owner/name> --pr <number> [--ref <ref>] [--dry-run]");

  const body = renderComment(evaluate(loadInput(options.repo, options.pr, options.ref)));
  process.stdout.write(body);
  if (process.env.GITHUB_STEP_SUMMARY) fs.appendFileSync(process.env.GITHUB_STEP_SUMMARY, body);
  if (!options.dryRun) postComment(options.repo, options.pr, body);
}

module.exports = {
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
};

if (require.main === module) main(process.argv.slice(2));
