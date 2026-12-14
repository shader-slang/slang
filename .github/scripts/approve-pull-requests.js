#!/usr/bin/env node
// Gives a pull request into master the approvals that no person has to give.
//
//   node .github/scripts/approve-pull-requests.js --repo <owner/name>
//     --first-approver <login> --carried-approver <login> [--pr <number>]
//     [--dry-run]
//
// master requires two approvals, and the rule they serve is that somebody
// other than the person who started a pull request approves it before it
// merges. Two accounts approve here, because GitHub counts the approvals of
// one account on a pull request once:
//
//   - The first approver approves every pull request that a person opened.
//     That leaves the pull request one approval short, and GitHub does not let
//     its author give it. A pull request that a bot opened gets no approval
//     here and needs two people.
//   - The carried approver approves a committer's pull request again after a
//     push, when another committer approved an earlier commit. GitHub dismisses
//     the approvals of a pull request at every push, so that nobody can change
//     a pull request after its review and merge it on that review. We carry
//     the approval over only for an author who is a committer.
//
// Without --pr, every open pull request into master is handled. --dry-run
// prints the approvals and gives none.
//
// No deps. `gh` supplies the API. GH_TOKEN is the token of the first approver:
// it reads the pull requests and gives the first approval. The token in
// CARRIED_APPROVAL_TOKEN gives the carried approval, as the other account.
// MEMBERS_TOKEN, when set, reads the committers team, which a token that is
// limited to pull requests may not do.
"use strict";

const { execFileSync } = require("node:child_process");

const POLICY = {
  // The branch whose protection requires two approvals. An approval given here
  // on a branch that requires one would let a pull request merge by itself.
  branch: "master",
  // The members of this team of the repository's organization are the
  // committers.
  committersTeam: "dev",
};

const FIRST_APPROVAL_TEXT =
  "Automatic first approval for a pull request that a person opened." +
  " It is not a review: the pull request still needs the approval of a reviewer.";

// GitHub logins are not case sensitive.
function isSameLogin(a, b) {
  return String(a).toLowerCase() === String(b).toLowerCase();
}

// Tells whether `login` approved the commit `headSha`, in an approval that
// still stands.
function hasApproved(reviews, login, headSha) {
  // An approval of an earlier commit does not count, even while it stands:
  // GitHub is about to dismiss it, or did so already.
  return reviews.some(
    (review) =>
      review.state === "APPROVED" && review.commit_id === headSha && review.user && isSameLogin(review.user.login, login),
  );
}

// Returns the committers whose approval of an earlier commit carries over to
// `headSha`, sorted by login.
//
// `reviews` are the pull request's reviews in the order they were submitted,
// `pushDismissedIds` holds the ids of the approvals that a push dismissed, and
// `isCommitter` tells whether a login is a committer.
function findCarriedApprovers(reviews, pushDismissedIds, author, headSha, isCommitter) {
  // A reviewer's last approval or change request is their opinion of the pull
  // request. A comment does not change it.
  const opinions = new Map();
  for (const review of reviews) {
    if (!["APPROVED", "CHANGES_REQUESTED", "DISMISSED"].includes(review.state)) continue;
    if (!review.user || review.user.type !== "User") continue;
    const login = String(review.user.login);
    if (isSameLogin(login, author) || !isCommitter(login)) continue;
    opinions.set(login.toLowerCase(), review);
  }
  return [...opinions.values()]
    .filter((review) => {
      // Only an approval that a push dismissed carries over. A person who
      // dismisses an approval withdraws it, and a dismissed change request
      // has the same state.
      if (review.state === "DISMISSED") return pushDismissedIds.has(review.id);
      // GitHub dismisses the approval of an earlier commit a moment after the
      // push. A run that reads the reviews before that sees it standing.
      return review.state === "APPROVED" && review.commit_id !== headSha;
    })
    .map((review) => String(review.user.login))
    .sort();
}

// Returns the reason why the pull request `pr` gets no automatic approval, or
// null when it can get one.
function findSkipReason(pr) {
  if (pr.state !== "open") return `it is ${pr.state}`;
  if (pr.baseRef !== POLICY.branch) return `it merges into ${pr.baseRef}`;
  if (pr.draft) return "it is a draft";
  // Only an account of type User is a person. Any other author, such as a
  // GitHub App, gets no approval, and the pull request needs two people.
  if (pr.authorType !== "User") return `its author ${pr.author} is not a person`;
  return null;
}

// Decides which of the two automatic approvals the pull request `pr` is due.
//
// `first` and `carried` tell whether to give each approval now, and
// `carriedFrom` holds the committers whose approval carries over.
function planApprovals(pr, reviews, pushDismissedIds, isCommitter, approvers) {
  if (findSkipReason(pr)) return { first: false, carried: false, carriedFrom: [] };
  const carriedFrom = isCommitter(pr.author)
    ? findCarriedApprovers(reviews, pushDismissedIds, pr.author, pr.headSha, isCommitter)
    : [];
  return {
    first: !hasApproved(reviews, approvers.first, pr.headSha),
    carried: carriedFrom.length > 0 && !hasApproved(reviews, approvers.carried, pr.headSha),
    carriedFrom,
  };
}

// Formats logins as a comma-separated list of Markdown code spans, which do
// not notify the accounts as a mention would.
function codeList(logins) {
  return logins.map((login) => `\`${login}\``).join(", ");
}

function describeCarriedApproval(carriedFrom) {
  return (
    `${codeList(carriedFrom)} approved an earlier commit of this pull request.` +
    " The approval carries over to the new commits, because the author is a committer."
  );
}

function run(args, input, token) {
  const env = token ? { ...process.env, GH_TOKEN: token } : process.env;
  return execFileSync("gh", args, { input, env, encoding: "utf8", maxBuffer: 1 << 28 });
}

// Returns the lines that `jq` prints for every page of a GitHub API list.
function ghLines(apiPath, jq, token) {
  return run(["api", apiPath, "--paginate", "--jq", jq], undefined, token).split("\n").filter(Boolean);
}

// Returns the test for a committer, a member of the committers team. A token
// that cannot read the team makes this fail, which is what we want: a failed
// lookup must not pass for "nobody is a committer".
function readCommitters(repo) {
  const organization = repo.split("/")[0];
  const logins = ghLines(
    `orgs/${organization}/teams/${POLICY.committersTeam}/members?per_page=100`,
    ".[].login",
    process.env.MEMBERS_TOKEN,
  );
  const committers = new Set(logins.map((login) => login.toLowerCase()));
  return (login) => committers.has(String(login).toLowerCase());
}

// The fields of a pull request that the decision reads, as a jq object.
const PULL_REQUEST_FIELDS =
  "{number, state, draft, baseRef: .base.ref, author: .user.login, authorType: .user.type, headSha: .head.sha}";

function readPullRequest(repo, number) {
  return JSON.parse(run(["api", `repos/${repo}/pulls/${number}`, "--jq", PULL_REQUEST_FIELDS]));
}

// Returns every open pull request into the branch that requires two approvals.
function listOpenPullRequests(repo) {
  return ghLines(
    `repos/${repo}/pulls?state=open&base=${POLICY.branch}&per_page=100`,
    `.[] | ${PULL_REQUEST_FIELDS}`,
  ).map((line) => JSON.parse(line));
}

function readReviews(repo, number) {
  return ghLines(
    `repos/${repo}/pulls/${number}/reviews?per_page=100`,
    ".[] | {id, state, commit_id, user: {login: .user.login, type: .user.type}}",
  ).map((line) => JSON.parse(line));
}

// Returns the ids of the approvals that a push dismissed. Such a dismissal
// records the commit that caused it; a dismissal by a person has no commit.
function readPushDismissedApprovals(repo, number) {
  return new Set(
    ghLines(
      `repos/${repo}/issues/${number}/events?per_page=100`,
      '.[] | select(.event == "review_dismissed") | .dismissed_review' +
        ' | select(.state == "approved" and .dismissal_commit_id != null) | .review_id',
    ).map(Number),
  );
}

// Approves the commit `headSha` of a pull request, as the account of `token`,
// or as the account of GH_TOKEN when `token` is not given.
function approve(repo, number, headSha, body, token) {
  const payload = JSON.stringify({ commit_id: headSha, event: "APPROVE", body });
  run(["api", "-X", "POST", `repos/${repo}/pulls/${number}/reviews`, "--input", "-"], payload, token);
  // GitHub asks for a pause between requests that create content.
  Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 1000);
}

// Gives the pull request `pr` the approvals it is due, and prints what it
// did. `options` are the parsed arguments.
function handlePullRequest(repo, pr, options, isCommitter) {
  const skipReason = findSkipReason(pr);
  if (skipReason) {
    console.log(`#${pr.number}: no approval, ${skipReason}`);
    return;
  }
  const approvers = { first: options.firstApprover, carried: options.carriedApprover };
  const plan = planApprovals(
    pr,
    readReviews(repo, pr.number),
    readPushDismissedApprovals(repo, pr.number),
    isCommitter,
    approvers,
  );
  const gives = options.dryRun ? "would give" : "gives";
  if (plan.first) {
    if (!options.dryRun) approve(repo, pr.number, pr.headSha, FIRST_APPROVAL_TEXT);
    console.log(`#${pr.number}: ${approvers.first} ${gives} the first approval`);
  }
  if (plan.carried) {
    if (!options.dryRun) {
      const text = describeCarriedApproval(plan.carriedFrom);
      approve(repo, pr.number, pr.headSha, text, process.env.CARRIED_APPROVAL_TOKEN);
    }
    const from = plan.carriedFrom.join(", ");
    console.log(`#${pr.number}: ${approvers.carried} ${gives} the carried approval, for the one of ${from}`);
  }
  if (!plan.first && !plan.carried) console.log(`#${pr.number}: nothing to do`);
}

function main(argv) {
  const options = { dryRun: false };
  const names = {
    "--repo": "repo",
    "--pr": "pr",
    "--first-approver": "firstApprover",
    "--carried-approver": "carriedApprover",
  };
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === "--dry-run") options.dryRun = true;
    else if (names[argv[i]] && i + 1 < argv.length) options[names[argv[i]]] = argv[++i];
    else throw new Error(`unknown or incomplete argument ${argv[i]}`);
  }
  for (const name of ["repo", "firstApprover", "carriedApprover"]) {
    if (!options[name]) throw new Error("--repo, --first-approver and --carried-approver are required");
  }
  if (!options.dryRun && !process.env.CARRIED_APPROVAL_TOKEN) {
    throw new Error("approving needs the token of the carried approver in CARRIED_APPROVAL_TOKEN");
  }

  const isCommitter = readCommitters(options.repo);
  const pullRequests = options.pr ? [readPullRequest(options.repo, options.pr)] : listOpenPullRequests(options.repo);
  for (const pr of pullRequests) handlePullRequest(options.repo, pr, options, isCommitter);
}

module.exports = {
  POLICY,
  hasApproved,
  findCarriedApprovers,
  findSkipReason,
  planApprovals,
  describeCarriedApproval,
};

if (require.main === module) {
  try {
    main(process.argv.slice(2));
  } catch (error) {
    console.error(error.stderr ? String(error.stderr) : error.message);
    process.exit(1);
  }
}
