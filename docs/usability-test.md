# Usability Test

Two usability sessions on the final build, following the Final Project
requirements: two interviewers in each session where possible, every group member
an interviewer at least once, and every participant signs the consent sheet.

## Method

- Session 1 (P1): one participant, 2026-12-01, about 20 minutes, think-aloud.
  One interviewer (Tianbin Liu) carried out both the lead and the note-taking
  role; this is recorded on the consent sheet.
- The app was the desktop build from `master`, starting from a clean database,
  with the sample term: $1,500 received, $200 set aside, November 1 to
  December 15.
- Tasks: set up the term; record three purchases and correct one; record extra
  income as spending and as saving and set a $500 goal; quick add and undo.
- After the tasks: six short questions and the ten SUS items.

## Participant results

| Code | Date | T1 set up | T2 purchases | T3 extra money | T4 quick add | Ease (1-7) | SUS |
|---|---|---|---|---|---|---|---|
| P1 | 2026-12-01 | done alone | done alone | done alone | done alone | 3 | 42.5 |

All four tasks were completed without a hint. The answers were correct: P1 said
$1,300 can be spent (the app said the same), and $225 was still missing from the
$500 goal.

### What P1 said

- **T1-T2-T4** were finished without trouble.
- **T3 was awkward because of the tab order.** In P1's words, Extra money "is not
  the third tab on the left"; after Term setup (first) and Expenses (second),
  Extra money sits two tabs away. P1 expected the app to guide the user step by
  step, move on by itself when a step is finished, and end on one working page
  with the daily spending, the table, the extra income, and the term settings.
- When unsure where to press, P1 "went through the tabs at the top one by one"
  until the right page appeared.
- P1 does not track spending today: they check the bank account balance and the
  monthly summary in the bank app. They judged the app's UI and guidance
  unsatisfactory and said they would not use it, because it is hard to compete
  with what the bank app already shows, let alone with the budgeting apps that
  already exist.
- Overall ease: **3 out of 7**. SUS: **42.5**.

### SUS answers (1 = strongly disagree, 5 = strongly agree)

| # | Statement | Answer |
|---|---|---|
| 1 | I think that I would like to use this system frequently. | 1 |
| 2 | I found the system unnecessarily complex. | 3 |
| 3 | I thought the system was easy to use. | 2 |
| 4 | I think that I would need the support of a technical person. | 2 |
| 5 | I found the various functions well integrated. | 2 |
| 6 | I thought there was too much inconsistency. | 2 |
| 7 | I would imagine most people would learn it very quickly. | 3 |
| 8 | I found the system very cumbersome to use. | 4 |
| 9 | I felt very confident using the system. | 3 |
| 10 | I needed to learn a lot before I could get going. | 3 |

Score: odd answers minus 1 (0 + 1 + 1 + 2 + 2 = 6), even answers subtracted from
5 (2 + 3 + 3 + 1 + 2 = 11), total 17, times 2.5 = **42.5**.

## Findings and what we will change

1. **Navigation costs the user time.** P1 completed every task but had to sweep
   the tabs to find each page, and called the Extra money tab's position
   awkward. Change: after Save term, point to the next step (a Next hint or a
   guided first-run order), and put the daily work (expenses, extra income,
   weekly amount) in front of the setup pages. A guided step-by-step flow with
   automatic advance was P1's suggested fix; we will not rebuild the app before
   the deadline, so we will add a short "what to do next" line on Where I stand
   and keep the tab order matching the workflow.
2. **The value over a bank app was not visible.** P1's bank app already shows the
   balance, past spending and a monthly summary, so the app must show what the
   bank app does not: what is safe to spend this week, whether the money lasts
   until the next transfer, and what a purchase does to that. Change: make those
   three answers the first screen (they already are on Where I stand) and say
   them in one sentence at the top instead of below the fold.
3. **Completing a task is not the same as wanting the app.** All four tasks were
   done unaided, yet ease was 3/7 and SUS 42.5. Change: treat findings 1 and 2 as
   the next iteration's work; do not claim satisfaction from task completion.

## Consent and signatures

- P1: [usability/P1-consent.pdf](usability/P1-consent.pdf) (participant, lead and
  notes signature; signed on paper and photographed), original photographs in
  `docs/usability/`.

## Raw notes

Kept per participant in `docs/usability/` together with the consent sheets.

## What is still open

- P1 is a single pilot participant. More participants are being scheduled; the
  table and the findings above will be updated with their results, and the deck
  will report the final count honestly.
