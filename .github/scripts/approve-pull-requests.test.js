// Unit tests for approve-pull-requests.js, the decision about which automatic
// approvals a pull request is due.
// No deps; run with: node .github/scripts/approve-pull-requests.test.js
"use strict";

const assert = require("node:assert");
const s = require("./approve-pull-requests.js");

const tests = [];
const test = (name, fn) => tests.push([name, fn]);

// Three commits of a pull request, oldest first.
const EARLIER = "earlier0";
const MIDDLE = "middle00";
const HEAD = "head000";
const APPROVERS = { first: "first-app[bot]", sticky: "sticky-app[bot]" };
const COMMITTERS = ["alice", "bob", "carol"];
const isCommitter = (login) => COMMITTERS.includes(String(login).toLowerCase());

// A pull request that `alice`, a committer, opened into master.
function pullRequest(overrides) {
  return {
    number: 1,
    state: "open",
    draft: false,
    baseRef: "master",
    author: "alice",
    authorType: "User",
    headSha: HEAD,
    ...overrides,
  };
}

let nextReviewId = 100;
function review(login, state, commit, type) {
  return { id: nextReviewId++, state, commit_id: commit || EARLIER, user: { login, type: type || "User" } };
}

function plan(pr, reviews, pushDismissed) {
  const ids = new Set((pushDismissed || []).map((dismissed) => dismissed.id));
  return s.planApprovals(pr, reviews, ids, isCommitter, APPROVERS);
}

// --- which pull requests get an approval -----------------------------------
test("a pull request that a person opened gets the first approval only", () => {
  assert.deepStrictEqual(plan(pullRequest(), []), { first: true, sticky: false, stickyFrom: [] });
});

test("an outside contributor's pull request gets the first approval", () => {
  assert.strictEqual(plan(pullRequest({ author: "mallory" }), []).first, true);
});

test("a pull request that a bot opened gets no approval", () => {
  const pr = pullRequest({ author: "nv-slang-bot[bot]", authorType: "Bot" });
  assert.strictEqual(s.findSkipReason(pr), "its author nv-slang-bot[bot] is not a person");
  // A committer approved an earlier commit, and that does not carry over.
  const earlier = review("bob", "DISMISSED");
  assert.deepStrictEqual(plan(pr, [earlier], [earlier]), { first: false, sticky: false, stickyFrom: [] });
});

test("a pull request that a machine account opened gets no approval", () => {
  // The account is of type User, so only its login tells that it is no person.
  for (const author of ["nv-slang-bot", "slangbot", "NV-Slang-Bot"]) {
    const pr = pullRequest({ author });
    assert.strictEqual(s.findSkipReason(pr), `its author ${author} is not a person`);
    assert.deepStrictEqual(plan(pr, []), { first: false, sticky: false, stickyFrom: [] });
  }
});

test("a draft, a closed pull request and one into another branch get no approval", () => {
  assert.strictEqual(s.findSkipReason(pullRequest({ draft: true })), "it is a draft");
  assert.strictEqual(s.findSkipReason(pullRequest({ state: "closed" })), "it is closed");
  assert.strictEqual(s.findSkipReason(pullRequest({ baseRef: "h-slang" })), "it merges into h-slang");
  assert.strictEqual(s.findSkipReason(pullRequest()), null);
});

// --- the first approval ----------------------------------------------------
test("the first approval is not given twice for one commit", () => {
  const own = review(APPROVERS.first, "APPROVED", HEAD, "Bot");
  assert.strictEqual(plan(pullRequest(), [own]).first, false);
});

test("the first approval is given again after a push", () => {
  // GitHub dismisses the approval of the earlier commit; whether it has done
  // so already makes no difference.
  for (const state of ["APPROVED", "DISMISSED"]) {
    const own = review(APPROVERS.first, state, EARLIER, "Bot");
    assert.strictEqual(plan(pullRequest(), [own]).first, true, state);
  }
});

// --- the sticky approval --------------------------------------------------
test("a committer's approval that a push dismissed carries over", () => {
  const earlier = review("bob", "DISMISSED");
  assert.deepStrictEqual(plan(pullRequest(), [earlier], [earlier]), {
    first: true,
    sticky: true,
    stickyFrom: ["bob"],
  });
});

test("nothing carries over on an outside contributor's pull request", () => {
  const earlier = review("bob", "DISMISSED");
  const result = plan(pullRequest({ author: "mallory" }), [earlier], [earlier]);
  assert.deepStrictEqual(result, { first: true, sticky: false, stickyFrom: [] });
});

test("an approval that a person dismissed does not carry over", () => {
  const withdrawn = review("bob", "DISMISSED");
  assert.deepStrictEqual(plan(pullRequest(), [withdrawn], []).stickyFrom, []);
});

test("a person who dismisses the sticky approval withdraws it", () => {
  const earlier = review("bob", "DISMISSED");
  // Whether the sticky approval was given to the head or to a commit before
  // it makes no difference.
  for (const commit of [HEAD, MIDDLE]) {
    const withdrawn = review(APPROVERS.sticky, "DISMISSED", commit, "Bot");
    const result = plan(pullRequest(), [earlier, withdrawn], [earlier]);
    assert.deepStrictEqual(result, { first: true, sticky: false, stickyFrom: [] }, commit);
  }
});

test("a sticky approval that a push dismissed is given again", () => {
  const earlier = review("bob", "DISMISSED");
  const previous = review(APPROVERS.sticky, "DISMISSED", MIDDLE, "Bot");
  const result = plan(pullRequest(), [earlier, previous], [earlier, previous]);
  assert.deepStrictEqual(result, { first: true, sticky: true, stickyFrom: ["bob"] });
});

test("only an approval given after the withdrawal carries over", () => {
  const byBob = review("bob", "DISMISSED");
  const byCarol = review("carol", "DISMISSED");
  const withdrawn = review(APPROVERS.sticky, "DISMISSED", MIDDLE, "Bot");
  // `bob` approved again after the withdrawal, and `carol` did not.
  const again = review("bob", "DISMISSED", MIDDLE);
  const all = [byBob, byCarol, withdrawn, again];
  assert.deepStrictEqual(plan(pullRequest(), all, [byBob, byCarol, again]).stickyFrom, ["bob"]);
});

test("the withdrawal leaves an approval of the sticky approval's own commit", () => {
  // `carol` approved the commit that the sticky approval was given to, so it
  // stood for the approval of `bob` only.
  const byBob = review("bob", "DISMISSED");
  const byCarol = review("carol", "DISMISSED", MIDDLE);
  const withdrawn = review(APPROVERS.sticky, "DISMISSED", MIDDLE, "Bot");
  const all = [byBob, byCarol, withdrawn];
  assert.deepStrictEqual(plan(pullRequest(), all, [byBob, byCarol]).stickyFrom, ["carol"]);
});

test("a withdrawn sticky approval whose commit is gone withdraws every approval", () => {
  const byBob = review("bob", "DISMISSED");
  const withdrawn = { ...review(APPROVERS.sticky, "DISMISSED", MIDDLE, "Bot"), commit_id: null };
  const lost = { ...byBob, commit_id: null };
  assert.deepStrictEqual(plan(pullRequest(), [lost, withdrawn], [lost]).stickyFrom, []);
});

test("a later change request ends the sticky approval", () => {
  const earlier = review("bob", "DISMISSED");
  const changes = review("bob", "CHANGES_REQUESTED", HEAD);
  assert.deepStrictEqual(plan(pullRequest(), [earlier, changes], [earlier]).stickyFrom, []);
});

test("a comment after the approval leaves it sticky", () => {
  const earlier = review("bob", "DISMISSED");
  const comment = review("bob", "COMMENTED", HEAD);
  assert.deepStrictEqual(plan(pullRequest(), [earlier, comment], [earlier]).stickyFrom, ["bob"]);
});

test("only another committer's approval carries over", () => {
  const byAuthor = review("alice", "DISMISSED");
  const byOutsider = review("mallory", "DISMISSED");
  const byBot = review("bob", "DISMISSED", EARLIER, "Bot");
  const all = [byAuthor, byOutsider, byBot];
  assert.deepStrictEqual(plan(pullRequest(), all, all).stickyFrom, []);
});

test("an approval of an earlier commit carries over before GitHub dismisses it", () => {
  const earlier = review("bob", "APPROVED", EARLIER);
  assert.deepStrictEqual(plan(pullRequest(), [earlier], []).stickyFrom, ["bob"]);
});

test("an approval of the head commit needs no carrying", () => {
  const current = review("bob", "APPROVED", HEAD);
  assert.deepStrictEqual(plan(pullRequest(), [current], []), { first: true, sticky: false, stickyFrom: [] });
});

test("a new approval of the head replaces a sticky one", () => {
  const earlier = review("bob", "DISMISSED");
  const current = review("bob", "APPROVED", HEAD);
  assert.deepStrictEqual(plan(pullRequest(), [earlier, current], [earlier]).stickyFrom, []);
});

test("the sticky approval is not given twice for one commit", () => {
  const earlier = review("bob", "DISMISSED");
  const own = review(APPROVERS.sticky, "APPROVED", HEAD, "Bot");
  const result = plan(pullRequest(), [earlier, own], [earlier]);
  assert.deepStrictEqual(result, { first: true, sticky: false, stickyFrom: ["bob"] });
});

test("the approvals of several committers carry over, sorted", () => {
  const byCarol = review("carol", "DISMISSED");
  const byBob = review("bob", "DISMISSED");
  const all = [byCarol, byBob];
  assert.deepStrictEqual(plan(pullRequest(), all, all).stickyFrom, ["bob", "carol"]);
  assert.strictEqual(
    s.describeStickyApproval(["bob", "carol"]),
    "Sticky approval: `bob`, `carol` approved an earlier commit of this pull request." +
      " The approval stays through the new commits, because the author is a committer.",
  );
});

test("logins compare without regard to case", () => {
  const earlier = review("Bob", "DISMISSED");
  const own = review("First-App[bot]", "APPROVED", HEAD, "Bot");
  const result = plan(pullRequest({ author: "Alice" }), [earlier, own], [earlier]);
  assert.deepStrictEqual(result, { first: false, sticky: true, stickyFrom: ["Bob"] });
});

(async () => {
  let passed = 0, failed = 0;
  for (const [name, fn] of tests) {
    try { await fn(); passed++; }
    catch (e) { failed++; console.error(`FAIL: ${name}\n  ${(e && e.stack) || e}`); }
  }
  console.log(`${passed} passed, ${failed} failed`);
  process.exit(failed ? 1 : 0);
})();
