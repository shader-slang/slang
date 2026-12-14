// Review policy: decides whether a pull request could merge without a human
// review, and reports the decision as one comment on the pull request.
//
// The rules and the reasons for them are in
// .github/workflows/check-review-policy.md. By default the script only
// reports. With --approve-as it also approves a pull request that needs no
// review, as the given account, and dismisses that account's approval of a
// pull request that needs one. It never blocks a pull request.
//
// Usage:
//   node .github/scripts/review-policy.js --repo <owner/name> --pr <number>
//       [--approve-as <login>] [--new-comment] [--dry-run]
//   node .github/scripts/review-policy.js --repo <owner/name> --update-qualified
//       [--progress <file> [--approver <login>]]
//
// The first form evaluates a pull request against the checked-in list of who is
// qualified for which component. It keeps one comment and updates it in place;
// with --new-comment it replaces that comment with one at the end of the
// conversation. The second form adds to that list everyone the
// history of HEAD now qualifies, and prints the description of the pull request
// that proposes the additions. With --progress it also writes, to the given
// file, the JSON that the progress page shows: how far each committer is from
// qualifying for more components, and how long the committers' pull requests
// wait for a review and for an approval. --approver names the account that
// approves for the policy, so that its approvals are told apart from a
// committer's. The second form needs a full clone of the default branch.
// --approve-as needs the token of that account in REVIEW_POLICY_APPROVE_TOKEN.
//
// No deps. `gh` supplies the API, authenticated by GH_TOKEN, and `git` supplies
// the history. The members of the committers team are read with the token in
// REVIEW_POLICY_MEMBERS_TOKEN when it is set, because a workflow's own token
// may not read the teams of an organization.
"use strict";

const { execFileSync } = require("node:child_process");
const fs = require("node:fs");
const path = require("node:path");

const POLICY = {
  // The committers are the members of this team, in the organization that owns
  // the repository. Write access does not make a committer: every member of
  // the organization has it.
  committersTeam: "dev",
  // The page that shows each committer's progress toward more components, where
  // `#<login>` selects one committer. It renders the data that the weekly
  // workflow publishes.
  progressPage: "https://shader-slang.org/approval-bot-sandbox/",
  // The progress page reports how the committers' pull requests were reviewed
  // in each of the last `reviewWeeks` whole weeks, and compares the latest
  // `reviewTrendWeeks` of them with the ones before. It lists the open pull
  // requests that have waited for a review for at most `reviewQueueDays` days
  // and only counts the ones that have waited longer, because most of those
  // are abandoned.
  reviewWeeks: 52,
  reviewTrendWeeks: 4,
  reviewQueueDays: 30,
  // Who is qualified for which component, relative to the repository root.
  qualifiedFile: ".github/review-policy/qualified.txt",
  // A committer qualifies for a component once this many of their own commits
  // on the default branch have touched it. The components named in
  // `qualifyingCommitsFor` hold more than 50,000 lines, where 20 commits cover
  // too little, so they ask for more.
  qualifyingCommits: 20,
  qualifyingCommitsFor: {
    "source/slang": 50,
    "source/slang/semantic-checking": 50,
  },
  // A commit that touches more files than this is a mechanical change, such as
  // a mass rename, and does not count toward qualification.
  mechanicalCommitFiles: 150,
  // Directories whose children are components of their own. Any other path
  // belongs to the component named by its first directory.
  componentParents: ["source/slang", "source", "tools"],
  // `source/slang/ir-passes` holds too much unrelated code to know as a whole,
  // so its files are divided into groups by what they do, and each group is a
  // component of its own, such as `source/slang/ir-passes/autodiff`. An entry
  // names a file without its extension, and an entry ending in `*` names every
  // file that starts with it. The longest matching entry decides, and a file
  // that no entry matches stays in the component of its directory.
  groups: {
    "source/slang/ir-passes": {
      autodiff: [
        "slang-ir-autodiff*",
        "slang-ir-addr-inst-elimination",
        "slang-ir-check-differentiability",
        "slang-ir-expand-autodiff-parameter-contexts",
        "slang-ir-translate",
      ],
      "dynamic-dispatch": [
        "slang-ir-any-value*",
        "slang-ir-bind-existentials",
        "slang-ir-check-specialize-generic-with-existential",
        "slang-ir-lower-dynamic-dispatch-insts",
        "slang-ir-typeflow*",
      ],
      specialization: [
        "slang-ir-specialize*",
        "slang-ir-deduplicate-generic-children",
        "slang-ir-defunctionalization",
        "slang-ir-lower-expand-type",
        "slang-ir-remove-unused-generic-param",
      ],
      "type-legalization": [
        "slang-ir-legalize-types",
        "slang-legalize-types",
        "slang-ir-byte-address-legalize",
        "slang-ir-cleanup-void",
        "slang-ir-legalize-array-return-type",
        "slang-ir-legalize-empty-array",
        "slang-ir-legalize-local-resource-arrays",
        "slang-ir-legalize-matrix-types",
        "slang-ir-legalize-resource-globals",
        "slang-ir-legalize-vector-types",
        "slang-ir-lower-bit-cast",
        "slang-ir-lower-buffer-element-type",
        "slang-ir-lower-conditional-type",
        "slang-ir-lower-enum-type",
        "slang-ir-lower-optional-type",
        "slang-ir-lower-reinterpret",
        "slang-ir-lower-result-type",
        "slang-ir-lower-tuple-types",
        "slang-ir-extract-value-from-type",
        "slang-ir-strip-legalization-insts",
        "slang-ir-wrap-cbuffer-element",
        "slang-ir-wrap-structured-buffers",
      ],
      optimization: [
        "slang-ir-call-graph",
        "slang-ir-dce",
        "slang-ir-defer-buffer-load",
        "slang-ir-dominators",
        "slang-ir-fold-fieldwise-initialization",
        "slang-ir-inline",
        "slang-ir-liveness",
        "slang-ir-loop-inversion",
        "slang-ir-loop-unroll",
        "slang-ir-peephole",
        "slang-ir-propagate-func-properties",
        "slang-ir-reachability",
        "slang-ir-redundancy-removal",
        "slang-ir-sccp",
        "slang-ir-simplify-cfg",
        "slang-ir-ssa",
        "slang-ir-ssa-simplification",
        "slang-ir-thread-switch-on-constant-phi",
      ],
      cpu: [
        "slang-ir-check-class-reference-initialization",
        "slang-ir-com-interface",
        "slang-ir-dll-export",
        "slang-ir-dll-import",
        "slang-ir-explicit-ownership",
        "slang-ir-fold-retain-release",
        "slang-ir-lower-com-methods",
        "slang-ir-lower-cpu-resource-types",
        "slang-ir-marshal-native-call",
      ],
      "backend-legalization": [
        "slang-ir-collect-global-uniforms",
        "slang-ir-cuda-immutable-load",
        "slang-ir-early-raytracing-intrinsic-simplification",
        "slang-ir-entry-point*",
        "slang-ir-explicit-global-context",
        "slang-ir-explicit-global-init",
        "slang-ir-fix-entrypoint-callsite",
        "slang-ir-float-non-uniform-resource-index",
        "slang-ir-glsl-legalize",
        "slang-ir-glsl-liveness",
        "slang-ir-hlsl-legalize",
        "slang-ir-legalize-binary-operator",
        "slang-ir-legalize-composite-select",
        "slang-ir-legalize-global-values",
        "slang-ir-legalize-image-subscript",
        "slang-ir-legalize-mesh-outputs",
        "slang-ir-legalize-uniform-buffer-load",
        "slang-ir-legalize-varying-params",
        "slang-ir-lower-append-consume-structured-buffer",
        "slang-ir-lower-combined-texture-sampler",
        "slang-ir-lower-coopvec",
        "slang-ir-lower-cuda-builtin-types",
        "slang-ir-lower-dynamic-resource-heap",
        "slang-ir-lower-glsl-ssbo-types",
        "slang-ir-lower-out-parameters",
        "slang-ir-mesh-output-reads",
        "slang-ir-metal-legalize",
        "slang-ir-optix-entry-point-uniforms",
        "slang-ir-pytorch-cpp-binding",
        "slang-ir-ray-tracing-legalize",
        "slang-ir-resolve-texture-format",
        "slang-ir-resolve-varying-input-ref",
        "slang-ir-resource-selection-diagnostics",
        "slang-ir-specialize-resource-selections",
        "slang-ir-spirv-legalize",
        "slang-ir-translate-global-varying-var",
        "slang-ir-undo-param-copy",
        "slang-ir-util-hlsl",
        "slang-ir-vk-invert-y",
        "slang-ir-wgsl-legalize",
      ],
    },
  },
  // The components of the compiler itself are `source/slang` and the components
  // below it, other than the ones in `notCompiler`. Being qualified for
  // `generalistComponents` of them, with every one of `generalistRequired`
  // among them, makes an author a generalist, who counts as qualified for
  // every component except the ones in `specialistComponents`.
  compilerRoot: "source/slang",
  notCompiler: ["source/slang/language-server"],
  generalistComponents: 8,
  generalistRequired: ["source/slang/semantic-checking"],
  specialistComponents: [".github"],
  // Only a generalist is qualified for these components, whoever else is
  // listed for them. The emitters are where a wrong result shows, so they are
  // where a symptom gets patched while its cause sits in an earlier pass, and
  // judging such a fix takes knowledge of those passes.
  generalistOnly: ["source/slang/emission"],
  // A change to one of these paths always needs a review: the public API, the
  // pinned dependencies, and this policy itself.
  alwaysReviewed: [
    "include/",
    "external/",
    ".gitmodules",
    ".github/review-policy/",
    ".github/scripts/review-policy",
    ".github/workflows/check-review-policy",
    ".github/workflows/update-review-policy",
  ],
  // The largest number of added code lines a pull request may have. Tests,
  // docs, comments and blank lines do not count, and neither do removed lines.
  maxAddedCodeLines: 1000,
};

const COMMENT_MARKER = "<!-- review-policy -->";
const POLICY_DOC = ".github/workflows/check-review-policy.md";
const REPO_ROOT = path.join(__dirname, "..", "..");

const QUALIFIED_HEADER = `# Who is qualified to change each component without a review.
#
# Each [component] is followed by the GitHub logins qualified for it, one per
# line. .github/workflows/check-review-policy.md explains how the list is used
# and how a committer qualifies.
#
# \`node .github/scripts/review-policy.js --repo <owner/name> --update-qualified\`
# adds the logins that the history now qualifies. It never removes a line, so
# the list can also be edited by hand. A line \`!login\` keeps the update from
# adding that login to the component. Every change to this file needs a review.
`;

const C_STYLE_COMMENTS = [
  ".c", ".cc", ".cpp", ".h", ".hpp", ".inl", ".slang", ".hlsl", ".glsl", ".metal", ".wgsl",
  ".cs", ".java", ".js", ".ts", ".m", ".mm", ".cu", ".capdef",
];
const HASH_COMMENTS = [".py", ".sh", ".yml", ".yaml", ".cmake", ".toml", ".ps1"];

// Returns the component a path belongs to, for example `source/slang/ir-passes`
// for a file below that directory and `tests` for any test.
function componentOf(filePath) {
  const parts = filePath.split("/");
  const dirs = parts.slice(0, -1);
  if (dirs.length === 0) return "(root)";
  let depth = 1;
  for (const parent of POLICY.componentParents) {
    const parentDepth = parent.split("/").length;
    if (dirs.slice(0, parentDepth).join("/") === parent) depth = Math.max(depth, parentDepth + 1);
  }
  const directory = dirs.slice(0, depth).join("/");
  const group = groupOf(POLICY.groups[directory], parts[parts.length - 1].split(".")[0]);
  return group ? `${directory}/${group}` : directory;
}

// Returns the group whose longest entry matches the file name `stem`, if any.
function groupOf(groups, stem) {
  let best = null;
  let bestLength = 0;
  for (const [group, entries] of Object.entries(groups || {})) {
    for (const entry of entries) {
      const matches = entry.endsWith("*") ? stem.startsWith(entry.slice(0, -1)) : stem === entry;
      if (matches && entry.length > bestLength) [best, bestLength] = [group, entry.length];
    }
  }
  return best;
}

function isCompilerComponent(component) {
  const root = POLICY.compilerRoot;
  return (component === root || component.startsWith(root + "/")) && !POLICY.notCompiler.includes(component);
}

// Parses the qualified list into a map from each component to its logins.
function parseQualified(text) {
  const qualified = new Map();
  let logins = null;
  for (const raw of text.split("\n")) {
    const line = raw.trim();
    if (!line || line.startsWith("#")) continue;
    const section = /^\[(.+)\]$/.exec(line);
    if (section) {
      if (!qualified.has(section[1])) qualified.set(section[1], new Set());
      logins = qualified.get(section[1]);
    } else if (logins) {
      logins.add(line);
    } else {
      throw new Error(`qualified list: "${line}" comes before any [component]`);
    }
  }
  return qualified;
}

// Orders logins without regard to case, as GitHub compares them.
function byName(a, b) {
  return a.toLowerCase() < b.toLowerCase() ? -1 : a.toLowerCase() > b.toLowerCase() ? 1 : 0;
}

// Renders the qualified list with components and logins in a stable order, so
// that an update changes only the lines it adds.
function renderQualified(qualified) {
  let text = QUALIFIED_HEADER;
  for (const component of [...qualified.keys()].sort()) {
    const logins = [...qualified.get(component)].sort(byName);
    if (logins.length) text += `\n[${component}]\n${logins.join("\n")}\n`;
  }
  return text;
}

// Tells whether `login` is listed for `component`. GitHub logins are not case
// sensitive.
function isListed(qualified, component, login) {
  const logins = qualified.get(component);
  return !!logins && [...logins].some((entry) => entry.toLowerCase() === login.toLowerCase());
}

// Renders the description of the pull request that updates the qualified list
// from `before` to `after`. It names the added logins of each component, and
// is empty when nothing was added.
function renderUpdate(before, after) {
  const additions = [];
  for (const component of [...after.keys()].sort()) {
    const added = [...after.get(component)].filter((login) => !isListed(before, component, login));
    if (added.length) additions.push(`- \`${component}\`: ${codeList(added.sort(byName))}`);
  }
  if (!additions.length) return "";
  return [
    `This update of \`${POLICY.qualifiedFile}\` adds the committers whose commits on the ` +
      "default branch have come to qualify them for a component:",
    "",
    ...additions,
    "",
    "Merging this lets each of them change those components without a review, so this pull " +
      "request needs a review itself. To keep someone off a component, replace their line with " +
      `\`!<login>\` in this pull request, and later updates leave that login out. \`${POLICY_DOC}\` ` +
      "describes how a committer qualifies.",
    "",
  ].join("\n");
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
    const touched = fields[fields.length - 1];
    const current = currentPath.get(touched) || touched;
    if (fields[0].startsWith("R")) currentPath.set(fields[1], current);
    history[history.length - 1].paths.push(current);
  }
  return history;
}

// Counts, per component, the commits of one author that touched it.
function countCommitsPerComponent(history, authorShas) {
  const counts = new Map();
  for (const { sha, paths } of history) {
    if (!authorShas.has(sha) || paths.length > POLICY.mechanicalCommitFiles) continue;
    for (const component of new Set(paths.map(componentOf)))
      counts.set(component, (counts.get(component) || 0) + 1);
  }
  return counts;
}

// Adds to `qualified` every login whose commits now qualify it for a component
// that still exists. Nothing is removed, so an entry made by hand stays, and a
// login that a component excludes with `!login` is not added to it.
function addQualified(qualified, history, shasByLogin, existingComponents) {
  for (const [login, shas] of shasByLogin) {
    for (const [component, count] of countCommitsPerComponent(history, shas)) {
      if (count < commitsNeeded(component) || !existingComponents.has(component)) continue;
      if (isListed(qualified, component, login) || isListed(qualified, component, `!${login}`)) continue;
      if (!qualified.has(component)) qualified.set(component, new Set());
      qualified.get(component).add(login);
    }
  }
  return qualified;
}

// Returns the number of an author's commits that qualifies them for `component`.
function commitsNeeded(component) {
  return POLICY.qualifyingCommitsFor[component] || POLICY.qualifyingCommits;
}

// Describes how `login` stands against the policy, as data for the page that
// shows the committers' progress. The description has the same parts for
// every login: whether the login is a generalist and which requirements of one
// it meets, and its commits in every component next to the number that the
// component needs, whether the component lists the login or not. A component
// that excludes the login is left out. `counts` maps a component to the number
// of the login's commits that touched it.
function describeProgress(qualified, login, counts) {
  const listed = [...qualified.keys()].filter((component) => isListed(qualified, component, login));
  const components = [...new Set([...counts.keys(), ...listed])]
    .filter((component) => !isListed(qualified, component, `!${login}`))
    .sort()
    .map((component) => ({
      name: component,
      compiler: isCompilerComponent(component),
      commits: counts.get(component) || 0,
      needed: commitsNeeded(component),
      listed: listed.includes(component),
    }));
  return {
    login,
    generalist: isGeneralist(qualified, login),
    compilerComponents: countCompilerComponents(qualified, login),
    requiredComponents: POLICY.generalistRequired.map((component) => ({
      name: component,
      listed: listed.includes(component),
    })),
    components,
  };
}

const HOUR = 3600 * 1000;
const DAY = 24 * HOUR;

// Tells whether two logins name the same account. An App's login ends in
// `[bot]` in some of GitHub's APIs and not in others.
function isSameLogin(a, b) {
  const plain = (login) => String(login).toLowerCase().replace(/\[bot\]$/, "");
  return plain(a) === plain(b);
}

// Describes how a pull request was reviewed: the hours from ready for review
// to the first review and the first approval by a committer other than the
// author, and to the merge. The hours are null for what did not happen.
function describeReview(pr, isCommitter, approver) {
  const author = pr.author ? pr.author.login : "";
  const events = pr.timelineItems.nodes;
  // A push dismisses the approvals of a pull request, and GitHub then reports
  // those reviews as `DISMISSED`. The dismissal records what the review was.
  const dismissedApprovals = new Set(
    events.filter((event) => event.previousReviewState === "APPROVED" && event.review).map((event) => event.review.id),
  );
  // A review after the merge did not hold the pull request up.
  const reviews = pr.reviews.nodes
    .filter((review) => review.author && review.submittedAt && !(pr.mergedAt && review.submittedAt > pr.mergedAt))
    .sort((a, b) => a.submittedAt.localeCompare(b.submittedAt));
  const byCommitters = reviews.filter(
    (review) => isCommitter(review.author.login) && !isSameLogin(review.author.login, author),
  );
  const first = byCommitters[0];
  const approval = byCommitters.find((review) => review.state === "APPROVED" || dismissedApprovals.has(review.id));
  // A pull request is ready from its creation, or from the last time it left
  // the draft state before its first review.
  const leftDraft = events
    .map((event) => event.createdAt)
    .filter((time) => time && (!first || time <= first.submittedAt));
  const ready = [pr.createdAt, ...leftDraft].sort().pop();
  const hoursAfterReady = (time) => (time ? (new Date(time) - new Date(ready)) / HOUR : null);
  return {
    ready,
    firstReviewHours: hoursAfterReady(first && first.submittedAt),
    firstApprovalHours: hoursAfterReady(approval && approval.submittedAt),
    mergeHours: hoursAfterReady(pr.mergedAt),
    // The approval of `approver`, the account that approves for the policy,
    // counts only while it stands. The policy dismisses it when the pull
    // request comes to need a human review.
    approvedByPolicy:
      !!approver && reviews.some((review) => review.state === "APPROVED" && isSameLogin(review.author.login, approver)),
  };
}

// Returns the Mondays, at 00:00 UTC, that start the whole weeks the review
// statistics cover, followed by the Monday of the week that `now` is in.
function listReviewWeeks(now) {
  const monday = new Date(Date.UTC(now.getUTCFullYear(), now.getUTCMonth(), now.getUTCDate()));
  monday.setUTCDate(monday.getUTCDate() - ((monday.getUTCDay() + 6) % 7));
  const weeks = [];
  for (let i = POLICY.reviewWeeks; i >= 0; i--) weeks.push(new Date(monday.getTime() - i * 7 * DAY));
  return weeks;
}

// Returns the average of `values` rounded to one decimal, or null when there
// are none.
function average(values) {
  if (values.length === 0) return null;
  return Math.round((values.reduce((sum, value) => sum + value, 0) / values.length) * 10) / 10;
}

// Summarizes `reviews`, the `describeReview` results of the pull requests that
// merged in one period: who approved them, and the average waits for the first
// review and for the first approval by a committer.
function summarizePeriod(reviews) {
  const approved = reviews.filter((review) => review.firstApprovalHours !== null);
  const exempt = reviews.filter((review) => review.firstApprovalHours === null && review.approvedByPolicy);
  const waits = approved.map((review) => review.firstApprovalHours);
  // We report averages and not medians, so that a pull request that waited
  // very long shows in the number of its period.
  return {
    merged: reviews.length,
    approved: approved.length,
    exempt: exempt.length,
    unapproved: reviews.length - approved.length - exempt.length,
    firstReviewAverageHours: average(reviews.map((review) => review.firstReviewHours).filter((wait) => wait !== null)),
    firstApprovalAverageHours: average(waits),
    approvedWithin1Day: waits.filter((wait) => wait <= 24).length,
    approvedAfter3Days: waits.filter((wait) => wait > 72).length,
    readyToMergeAverageHours: average(approved.map((review) => review.mergeHours)),
  };
}

// Summarizes, as data for the progress page, how the committers' pull requests
// are reviewed: week by week over the whole weeks before `now`, for the team
// and for each author, and the open pull requests that wait for a first review.
function summarizeReviews(merged, open, isCommitter, approver, now) {
  const byCommitter = (pr) => pr.author && isCommitter(pr.author.login);
  const starts = listReviewWeeks(now);
  const end = starts.length - 1;
  const span = POLICY.reviewTrendWeeks;
  const described = merged
    .filter(byCommitter)
    .map((pr) => {
      const review = describeReview(pr, isCommitter, approver);
      return { ...review, author: pr.author.login, merged: new Date(pr.mergedAt) };
    })
    .filter((review) => review.merged >= starts[0] && review.merged < starts[end]);
  // Summarizes `reviews`, which are all of them or the ones of one author.
  const summarizeAll = (reviews) => {
    const between = (from, to) =>
      summarizePeriod(reviews.filter((review) => review.merged >= starts[from] && review.merged < starts[to]));
    const weeks = starts.slice(0, -1).map((_, index) => between(index, index + 1));
    // One week has too few pull requests for a steady average, so each week
    // also gets the average over itself and the weeks before it, as many of
    // `span - 1` as there are.
    const trailing = weeks.map((_, index) => between(Math.max(0, index + 1 - span), index + 1));
    return {
      // Each number of `summarizePeriod` as the list of its weekly values,
      // which is far shorter in the file than a record per week.
      weekly: {
        ...Object.fromEntries(Object.keys(weeks[0]).map((key) => [key, weeks.map((week) => week[key])])),
        trailingFirstApprovalAverageHours: trailing.map((period) => period.firstApprovalAverageHours),
      },
      latest: between(end - span, end),
      previous: between(end - 2 * span, end - span),
      total: between(0, end),
    };
  };
  const authors = [...new Set(described.map((review) => review.author))].sort(byName);

  // The pull requests that wait are open and ready, and neither has a
  // committer reviewed them nor has the policy approved them.
  const queue = open
    .filter((pr) => byCommitter(pr) && !pr.isDraft)
    .map((pr) => ({ pr, review: describeReview(pr, isCommitter, approver) }))
    .filter(({ review }) => review.firstReviewHours === null && !review.approvedByPolicy)
    .map(({ pr, review }) => ({
      number: pr.number,
      title: pr.title,
      author: pr.author.login,
      days: Math.round(((now - new Date(review.ready)) / DAY) * 10) / 10,
    }))
    .sort((a, b) => b.days - a.days || a.number - b.number);
  const recent = queue.filter((entry) => entry.days <= POLICY.reviewQueueDays);
  return {
    weeks: starts.slice(0, -1).map((start) => start.toISOString().slice(0, 10)),
    trendWeeks: span,
    team: summarizeAll(described),
    authors: Object.fromEntries(
      authors.map((login) => [login, summarizeAll(described.filter((review) => review.author === login))]),
    ),
    waiting: { queueDays: POLICY.reviewQueueDays, pullRequests: recent, older: queue.length - recent.length },
  };
}

// Formats `value` as indented JSON in which a list of numbers takes one line.
// The progress data has a list of 52 weekly values for each number it tracks,
// and one value per line would make the file many times longer.
function formatJson(value) {
  const number = String.raw`(?:-?\d[\d.e+-]*|null)`;
  const list = new RegExp(String.raw`\[\n\s*(${number}(?:,\n\s*${number})*)\n\s*\]`, "g");
  return JSON.stringify(value, null, 2).replace(list, (_, items) => `[${items.replace(/\s+/g, " ")}]`);
}

// Counts the compiler components that list `login`.
function countCompilerComponents(qualified, login) {
  return [...qualified.keys()]
    .filter(isCompilerComponent)
    .filter((component) => isListed(qualified, component, login)).length;
}

// Tells whether `login` is a generalist: listed for enough compiler components,
// with every required one among them.
function isGeneralist(qualified, login) {
  return (
    countCompilerComponents(qualified, login) >= POLICY.generalistComponents &&
    POLICY.generalistRequired.every((component) => isListed(qualified, component, login))
  );
}

// Returns "test", "doc" or "code" for a changed path.
function classifyFile(filePath) {
  if (
    filePath.startsWith("tests/") || filePath.includes("unit-test") ||
    filePath.endsWith(".expected") || filePath.endsWith(".test.js")
  )
    return "test";
  if (filePath.startsWith("docs/") || filePath.endsWith(".md")) return "doc";
  return "code";
}

// Tells whether a non-blank line is a comment, judged from the line alone. A
// line inside a block comment that has no leading `*` therefore counts as code.
function isCommentLine(filePath, text) {
  const name = filePath.slice(filePath.lastIndexOf("/") + 1);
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

function isAlwaysReviewed(filePath) {
  return POLICY.alwaysReviewed.some((entry) => filePath.startsWith(entry));
}

// Returns the reviewers whose approval of an earlier commit still stands. A
// reviewer's last approval or change request is their standing opinion, and an
// approval that a later push dismissed stands like one that was not dismissed.
// Nobody's approval stands while a reviewer requests changes.
//
// `reviews` are the pull request's reviews in the order they were submitted,
// `staleApprovalIds` holds the ids of the approvals that a push dismissed, and
// `canApprove` tells whether a login is a committer.
function findStandingApprovers(reviews, staleApprovalIds, author, canApprove) {
  const standing = new Map();
  for (const review of reviews) {
    if (!["APPROVED", "CHANGES_REQUESTED", "DISMISSED"].includes(review.state)) continue;
    if (!review.user || review.user.type !== "User") continue;
    const login = String(review.user.login);
    if (login.toLowerCase() === author.toLowerCase() || !canApprove(login)) continue;
    standing.set(login.toLowerCase(), review);
  }
  const opinions = [...standing.values()];
  if (opinions.some((review) => review.state === "CHANGES_REQUESTED")) return [];
  return opinions
    .filter((review) => review.state === "APPROVED" || staleApprovalIds.has(review.id))
    .map((review) => review.user.login)
    .sort();
}

// Formats names as a comma-separated list of Markdown code spans.
function codeList(names) {
  return names.map((name) => `\`${name}\``).join(", ");
}

// Applies the four rules to a pull request and returns one entry per rule, each
// with `ok` and, when it fails, the `reason` a review is needed. `changedFiles`
// is the number of files the pull request changes, which is larger than
// `files.length` when GitHub does not list them all.
//
// `standingApprovers` are the reviewers who approved an earlier commit. Their
// review carries over to the later commits of a committer, so `carriedFrom`
// names them when the pull request fails a rule but needs no new review. A pull
// request that changes an always-reviewed path gets no such carry-over: each of
// its pushes needs a reviewer.
function evaluate({
  author,
  isCommitter,
  files,
  changedFiles = files.length,
  qualified,
  standingApprovers = [],
}) {
  const isQualified = (component) => isListed(qualified, component, author);
  const generalist = isGeneralist(qualified, author);

  // A file the pull request adds has no earlier state to know. A renamed file
  // is judged by the component it comes from.
  const modified = new Set();
  for (const file of files) {
    if (file.status === "added" || file.status === "copied") continue;
    modified.add(componentOf(file.previous_filename || file.filename));
  }
  // A generalist is qualified for every component but a specialist one. Anyone
  // else is qualified for the components that list them, except the ones that
  // only a generalist is qualified for.
  const needsGeneralist = [...modified]
    .filter((c) => !generalist && POLICY.generalistOnly.includes(c))
    .sort();
  const unlisted = [...modified]
    .filter((c) => !isQualified(c) && !needsGeneralist.includes(c))
    .filter((c) => !generalist || POLICY.specialistComponents.includes(c))
    .sort();
  // Moving a file out of an always-reviewed path changes that path too.
  const alwaysReviewed = [
    ...new Set(files.flatMap((file) => [file.previous_filename, file.filename])),
  ]
    .filter((filePath) => filePath && isAlwaysReviewed(filePath))
    .sort();
  const addedCodeLines = countAddedCodeLines(files);
  // The rules cannot be applied to a file that GitHub does not list, so a pull
  // request with such files needs a review.
  const allFilesListed = files.length >= changedFiles;

  const rules = [
    {
      name: "The author is a committer",
      ok: isCommitter,
      reason: `\`${author}\` is not a member of the \`${POLICY.committersTeam}\` team`,
    },
    {
      name: "The author is qualified for every modified component",
      ok: unlisted.length === 0 && needsGeneralist.length === 0,
      reason: [
        unlisted.length ? `not listed for ${codeList(unlisted)}` : "",
        needsGeneralist.length ? `only a generalist is qualified for ${codeList(needsGeneralist)}` : "",
      ]
        .filter(Boolean)
        .join("; "),
    },
    {
      name: "No always-reviewed path is changed",
      ok: alwaysReviewed.length === 0,
      reason: codeList(alwaysReviewed),
    },
    {
      name: `At most ${POLICY.maxAddedCodeLines} code lines are added, not counting comments, tests and docs`,
      ok: allFilesListed && addedCodeLines <= POLICY.maxAddedCodeLines,
      reason: allFilesListed
        ? `${addedCodeLines} added code lines`
        : `GitHub lists only ${files.length} of the ${changedFiles} changed files`,
    },
  ];
  const exempt = rules.every((rule) => rule.ok);
  const carries = !exempt && isCommitter && allFilesListed && alwaysReviewed.length === 0;
  const carriedFrom = carries ? standingApprovers : [];
  return {
    exempt,
    carriedFrom,
    needsReview: !exempt && carriedFrom.length === 0,
    rules,
    addedCodeLines,
    compilerComponents: countCompilerComponents(qualified, author),
    // Only a committer has a progress page.
    progressPage: isCommitter ? `${POLICY.progressPage}#${author}` : "",
  };
}

// Renders the decision as the body of the pull request comment. `approver` is
// the account that approves for the policy, when one is configured.
function renderComment(result, approver) {
  // The comment says that the policy approves the pull request, and not that
  // the pull request needs no review, which would tell people not to look at
  // it. The policy's approval lets a pull request merge without waiting for a
  // reviewer; a review of it is as welcome as of any other.
  const approval = approver
    ? "Auto-approved based on the review policy"
    : "Eligible for auto-approval based on the review policy";
  let verdict = "**This pull request needs a human review.**";
  if (result.exempt) {
    verdict = `**${approval}.**`;
  } else if (!result.needsReview) {
    const reviewers = codeList(result.carriedFrom);
    verdict = `**${approval}: ${reviewers} approved an earlier commit, and the approval carries over to the new commits.**`;
  }
  const lines = [
    COMMENT_MARKER,
    approver ? "### Review policy" : "### Review policy (report only)",
    "",
    verdict,
    "",
    "| Rule | Result |",
    "| --- | --- |",
  ];
  for (const rule of result.rules) lines.push(`| ${rule.name} | ${rule.ok ? "yes" : "no: " + rule.reason} |`);
  lines.push(
    "",
    `The author is listed for ${result.compilerComponents} compiler components in ` +
      `\`${POLICY.qualifiedFile}\`, and the pull request adds ${result.addedCodeLines} code lines.` +
      (result.progressPage
        ? ` [The author's progress page](${result.progressPage}) has their commits in each component.`
        : ""),
    "",
    (approver ? "" : "This check only reports. It does not approve or block the pull request. ") +
      `The rules are in \`${POLICY_DOC}\`.`,
  );
  return lines.join("\n") + "\n";
}

// Renders the comment for a pull request against a branch other than the
// default one, which the policy does not evaluate.
function renderNotApplicable(baseRef, defaultBranch) {
  return [
    COMMENT_MARKER,
    "### Review policy",
    "",
    `The review policy applies to pull requests against \`${defaultBranch}\`. This pull request is ` +
      `against \`${baseRef}\`, so it is not evaluated.`,
    "",
  ].join("\n");
}

// Decides how the approver's reviews must change to match the decision: whether
// to approve `headSha`, and which of its earlier approvals to dismiss.
function planApproval(reviews, approver, headSha, needsReview) {
  const own = reviews.filter(
    (review) =>
      review.state === "APPROVED" &&
      review.user &&
      String(review.user.login).toLowerCase() === approver.toLowerCase(),
  );
  if (needsReview) return { approve: false, dismiss: own.map((review) => review.id) };
  return { approve: !own.some((review) => review.commit_id === headSha), dismiss: [] };
}

function run(command, args, input, env) {
  return execFileSync(command, args, { cwd: REPO_ROOT, input, env, encoding: "utf8", maxBuffer: 1 << 30 });
}

// Returns the lines that `jq` prints for every page of a GitHub API list.
function ghLines(apiPath, jq, env) {
  return run("gh", ["api", apiPath, "--paginate", "--jq", jq], undefined, env).split("\n").filter(Boolean);
}

// Returns the logins of the committers, who are the members of the committers
// team. A token that cannot read the team makes this fail, which is what we
// want: the policy must not take a failed lookup for "nobody is a committer".
function readCommitters(repo) {
  const token = process.env.REVIEW_POLICY_MEMBERS_TOKEN;
  const env = token ? { ...process.env, GH_TOKEN: token } : undefined;
  const organization = repo.split("/")[0];
  return ghLines(`orgs/${organization}/teams/${POLICY.committersTeam}/members?per_page=100`, ".[].login", env);
}

function readQualified() {
  return parseQualified(fs.readFileSync(path.join(REPO_ROOT, POLICY.qualifiedFile), "utf8"));
}

function readPullRequest(repo, number) {
  return JSON.parse(run("gh", [
    "api", `repos/${repo}/pulls/${number}`,
    "--jq",
    "{author: .user.login, authorType: .user.type, changedFiles: .changed_files, headSha: .head.sha," +
      " baseRef: .base.ref, defaultBranch: .base.repo.default_branch}",
  ]));
}

// Gathers everything `evaluate` needs for the pull request `pr`, as
// `readPullRequest` gives it. `superseded` is set when the pull request got a
// push or another base branch while its files and reviews were read. They may
// then not be the ones of `headSha`, or the rules may no longer apply, and the
// decision must be left to a newer run.
function loadInput(repo, number, pr) {
  const files = ghLines(
    `repos/${repo}/pulls/${number}/files?per_page=100`,
    ".[] | {filename, previous_filename, status, additions, patch}",
  ).map((line) => JSON.parse(line));
  const reviews = ghLines(
    `repos/${repo}/pulls/${number}/reviews?per_page=100`,
    ".[] | {id, state, commit_id, user: {login: .user.login, type: .user.type}}",
  ).map((line) => JSON.parse(line));
  // A push that dismisses an approval records the commit that caused it. A
  // dismissal by a person has no such commit, and is a withdrawn approval.
  const staleApprovalIds = new Set(
    ghLines(
      `repos/${repo}/issues/${number}/events?per_page=100`,
      '.[] | select(.event == "review_dismissed") | .dismissed_review' +
        ' | select(.state == "approved" and .dismissal_commit_id != null) | .review_id',
    ).map(Number),
  );
  // GitHub logins are not case sensitive.
  const committers = new Set(readCommitters(repo).map((login) => login.toLowerCase()));
  const isCommitter = (login) => committers.has(login.toLowerCase());
  const latest = readPullRequest(repo, number);
  return {
    author: pr.author,
    // A bot account is not a committer, whatever team lists it.
    isCommitter: pr.authorType === "User" && isCommitter(pr.author),
    files,
    changedFiles: pr.changedFiles,
    qualified: readQualified(),
    standingApprovers: findStandingApprovers(reviews, staleApprovalIds, pr.author, isCommitter),
    reviews,
    headSha: pr.headSha,
    superseded: latest.headSha !== pr.headSha || latest.baseRef !== pr.baseRef,
  };
}

// Makes the approver's reviews of the pull request match the decision. The
// approver acts through its own token, REVIEW_POLICY_APPROVE_TOKEN.
function syncApproval(repo, number, input, result, approver) {
  const token = process.env.REVIEW_POLICY_APPROVE_TOKEN;
  if (!token) throw new Error("--approve-as needs REVIEW_POLICY_APPROVE_TOKEN");
  const env = { ...process.env, GH_TOKEN: token };
  const plan = planApproval(input.reviews, approver, input.headSha, result.needsReview);
  const reviewsPath = `repos/${repo}/pulls/${number}/reviews`;
  if (plan.approve) {
    // The approval has no text of its own. The policy comment says why the
    // pull request is approved, and a text here would show as a second message
    // that repeats it.
    const payload = JSON.stringify({ commit_id: input.headSha, event: "APPROVE" });
    run("gh", ["api", "-X", "POST", reviewsPath, "--input", "-"], payload, env);
  }
  for (const id of plan.dismiss) {
    const message = "The review policy now finds that this pull request needs a human review.";
    const payload = JSON.stringify({ message, event: "DISMISS" });
    run("gh", ["api", "-X", "PUT", `${reviewsPath}/${id}/dismissals`, "--input", "-"], payload, env);
  }
}

// Creates the policy comment, or updates the one an earlier run left. With
// `asNewComment`, the earlier comment is deleted and the new one goes to the
// end of the conversation, where the person who asked for the run sees it.
function postComment(repo, number, body, asNewComment) {
  const ids = ghLines(
    `repos/${repo}/issues/${number}/comments?per_page=100`,
    `.[] | select(.user.type == "Bot" and (.body | startswith("${COMMENT_MARKER}"))) | .id`,
  );
  const payload = JSON.stringify({ body });
  if (ids.length && !asNewComment) {
    run("gh", ["api", "-X", "PATCH", `repos/${repo}/issues/comments/${ids[0]}`, "--input", "-"], payload);
    return;
  }
  // The new comment is posted before the earlier ones are deleted, so that a
  // failure leaves the pull request with a comment.
  run("gh", ["api", "-X", "POST", `repos/${repo}/issues/${number}/comments`, "--input", "-"], payload);
  for (const id of ids) run("gh", ["api", "-X", "DELETE", `repos/${repo}/issues/comments/${id}`]);
}

// Reads the history of HEAD in the form `parseHistory` gives it, and the
// components that exist in HEAD.
function readHistory() {
  const history = parseHistory(run("git", [
    "-c", "core.quotePath=false", "log", "--no-merges", "-M", "--name-status", "--format=@%H", "HEAD",
  ]));
  const existingComponents = new Set(
    run("git", ["-c", "core.quotePath=false", "ls-tree", "-r", "--name-only", "HEAD"])
      .split("\n")
      .filter(Boolean)
      .map(componentOf),
  );
  return { history, existingComponents };
}

function readDefaultBranch(repo) {
  return run("gh", ["api", `repos/${repo}`, "--jq", ".default_branch"]).trim();
}

// Returns the commits on `branch` that GitHub attributes to the account
// `login`, which it does by the e-mail addresses registered on the account.
function readAuthorShas(repo, branch, login) {
  return new Set(ghLines(`repos/${repo}/commits?author=${login}&sha=${branch}&per_page=100`, ".[].sha"));
}

const PULL_REQUESTS_QUERY = `
  query ($owner: String!, $name: String!, $branch: String!, $state: PullRequestState!, $cursor: String) {
    repository(owner: $owner, name: $name) {
      pullRequests(
        first: 50, after: $cursor, states: [$state], baseRefName: $branch,
        orderBy: { field: UPDATED_AT, direction: DESC }
      ) {
        pageInfo { hasNextPage endCursor }
        nodes {
          number title isDraft createdAt updatedAt mergedAt
          author { login }
          timelineItems(first: 100, itemTypes: [READY_FOR_REVIEW_EVENT, REVIEW_DISMISSED_EVENT]) {
            nodes {
              ... on ReadyForReviewEvent { createdAt }
              ... on ReviewDismissedEvent { previousReviewState review { id } }
            }
          }
          reviews(first: 100) { nodes { id author { login } state submittedAt } }
        }
      }
    }
  }`.replace(/\s+/g, " ");

// Runs `gh` like `run`, and tries again after a pause when it fails. GitHub's
// GraphQL endpoint now and then fails a query that succeeds seconds later, and
// the weekly update makes a few dozen of them.
function runWithRetries(args) {
  for (let attempt = 1; ; attempt++) {
    try {
      return run("gh", args);
    } catch (error) {
      if (attempt === 3) throw error;
      Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 5000 * attempt);
    }
  }
}

// Reads the pull requests against `branch` that are in `state`, which is
// `OPEN` or `MERGED`, with what `describeReview` needs. GitHub gives them most
// recently updated first, so with `since` the reading stops at the first page
// that reaches a pull request last updated before that time.
function readPullRequests(repo, branch, state, since) {
  const [owner, name] = repo.split("/");
  const fields = { query: PULL_REQUESTS_QUERY, owner, name, branch, state };
  // A pull request that is updated while the pages are read shows up twice.
  const pullRequests = new Map();
  for (;;) {
    const args = ["api", "graphql"];
    for (const [key, value] of Object.entries(fields)) args.push("-f", `${key}=${value}`);
    const page = JSON.parse(runWithRetries(args)).data.repository.pullRequests;
    for (const pr of page.nodes) pullRequests.set(pr.number, pr);
    const last = page.nodes[page.nodes.length - 1];
    if (!page.pageInfo.hasNextPage || (since && new Date(last.updatedAt) < since)) break;
    fields.cursor = page.pageInfo.endCursor;
  }
  return [...pullRequests.values()];
}

// Reads and summarizes how the committers' pull requests against `branch` are
// reviewed, as `summarizeReviews` describes it.
function readReviews(repo, branch, committers, approver) {
  const now = new Date();
  const logins = new Set(committers.map((login) => login.toLowerCase()));
  const merged = readPullRequests(repo, branch, "MERGED", listReviewWeeks(now)[0]);
  const open = readPullRequests(repo, branch, "OPEN");
  return summarizeReviews(merged, open, (login) => logins.has(login.toLowerCase()), approver, now);
}

// Writes to `file`, as JSON, the progress of every committer, the numbers of
// the policy that the progress page needs to explain it, and `reviews`, the
// summary of how the committers' pull requests are reviewed. The page itself
// is in the repository that the weekly workflow publishes this file to, so
// this script holds no HTML. The file describes `qualified`, the list as it is
// checked in, so a component that the update is about to propose still shows
// as not listing the committer.
function writeProgress(file, repo, branch, qualified, history, shasByLogin, existingComponents, reviews) {
  const committers = [...shasByLogin.keys()].sort(byName).map((login) => {
    const counts = [...countCommitsPerComponent(history, shasByLogin.get(login))].filter(([component]) =>
      existingComponents.has(component),
    );
    return describeProgress(qualified, login, new Map(counts));
  });
  const progress = {
    updated: new Date().toISOString().slice(0, 10),
    commit: run("git", ["rev-parse", "--short", "HEAD"]).trim(),
    repository: `https://github.com/${repo}`,
    rules: `https://github.com/${repo}/blob/${branch}/${POLICY_DOC}`,
    generalist: {
      compilerComponents: POLICY.generalistComponents,
      notQualifiedFor: POLICY.specialistComponents,
      onlyGeneralists: POLICY.generalistOnly,
    },
    committers,
    reviews,
  };
  fs.mkdirSync(path.dirname(path.resolve(file)), { recursive: true });
  fs.writeFileSync(file, formatJson(progress) + "\n");
}

// Rewrites the qualified list with everyone the history of HEAD now qualifies,
// and prints the description of the pull request that proposes the additions.
// With `progressFile`, it also writes there the committers' progress and how
// their pull requests are reviewed, where `approver` is the account that
// approves for the policy.
function updateQualified(repo, progressFile, approver) {
  const { history, existingComponents } = readHistory();
  const branch = readDefaultBranch(repo);
  // Only a committer can be exempt from review, so only committers are added
  // to the list.
  const shasByLogin = new Map();
  for (const login of readCommitters(repo)) shasByLogin.set(login, readAuthorShas(repo, branch, login));
  const file = path.join(REPO_ROOT, POLICY.qualifiedFile);
  const text = fs.existsSync(file) ? fs.readFileSync(file, "utf8") : "";
  if (progressFile) {
    const reviews = readReviews(repo, branch, [...shasByLogin.keys()], approver);
    writeProgress(progressFile, repo, branch, parseQualified(text), history, shasByLogin, existingComponents, reviews);
  }
  const qualified = addQualified(parseQualified(text), history, shasByLogin, existingComponents);
  fs.mkdirSync(path.dirname(file), { recursive: true });
  fs.writeFileSync(file, renderQualified(qualified));
  process.stdout.write(renderUpdate(parseQualified(text), qualified));
}

function main(argv) {
  const options = { dryRun: false, update: false };
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === "--repo") options.repo = argv[++i];
    else if (argv[i] === "--pr") options.pr = argv[++i];
    else if (argv[i] === "--dry-run") options.dryRun = true;
    else if (argv[i] === "--new-comment") options.newComment = true;
    else if (argv[i] === "--update-qualified") options.update = true;
    else if (argv[i] === "--progress") options.progress = argv[++i];
    else if (argv[i] === "--approve-as") options.approver = argv[++i];
    else if (argv[i] === "--approver") options.policyApprover = argv[++i];
    else throw new Error(`unknown argument: ${argv[i]}`);
  }
  const valid = options.update
    ? !options.pr && (options.progress || !options.policyApprover)
    : /^\d+$/.test(options.pr || "") && !options.progress && !options.policyApprover;
  if (!options.repo || !valid)
    throw new Error(
      "usage: review-policy.js --repo <owner/name> " +
        "(--pr <number> [--approve-as <login>] [--new-comment] [--dry-run] | " +
        "--update-qualified [--progress <file> [--approver <login>]])",
    );
  if (options.update) return updateQualified(options.repo, options.progress, options.policyApprover);

  const pr = readPullRequest(options.repo, options.pr);
  // The rules and the qualified list describe the default branch. A run that
  // someone asks for can name a pull request against another branch.
  const applies = pr.baseRef === pr.defaultBranch;
  const input = applies && loadInput(options.repo, options.pr, pr);
  if (input && input.superseded) {
    console.log("The pull request changed while it was evaluated. A newer run decides.");
    return;
  }
  const result = input && evaluate(input);
  const body = result ? renderComment(result, options.approver) : renderNotApplicable(pr.baseRef, pr.defaultBranch);
  process.stdout.write(body);
  if (process.env.GITHUB_STEP_SUMMARY) fs.appendFileSync(process.env.GITHUB_STEP_SUMMARY, body);
  if (options.dryRun) return;
  // The approval comes first, so that the comment never claims an approval
  // that failed.
  if (result && options.approver) syncApproval(options.repo, options.pr, input, result, options.approver);
  postComment(options.repo, options.pr, body, options.newComment);
}

module.exports = {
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
};

if (require.main === module) main(process.argv.slice(2));
