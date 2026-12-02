# Usability Test

Two usability sessions on the final build, following the Final Project
requirements: two interviewers in each session where possible, every group member
an interviewer at least once, and every participant signs the consent sheet.

## Method

- Session 1 (P1): 2026-12-01, about 20 minutes, think-aloud, run by Tianbin Liu,
  who carried out both the lead and the note-taking role (recorded on the sheet).
- Session 2 (P2, Harmony Su): 2026-12-01, 5 PM, about 15 minutes, think-aloud,
  run by Jayden Su, who carried out both the lead and the note-taking role
  (recorded on the sheet).
- The app was the desktop build from `master`, starting from a clean database,
  with the sample term: money received, an amount set aside, and November to
  December dates.
- Tasks: set up the term (T1); record purchases and correct one (T2); record
  extra income as spending and as saving and set a goal (T3); quick add and undo
  (T4).
- After the tasks: six short questions and the ten SUS items.

## Participant results

| Code | Date | T1 | T2 | T3 | T4 | Ease (1-7) | SUS |
|---|---|---|---|---|---|---|---|
| P1 | 2026-12-01 | done alone | done alone | done alone | done alone | 3 | 42.5 |
| P2 | 2026-12-01 | done alone, 0:42 | done alone, 2:10 | done alone, 2:02 | done alone, 0:31 | 4.5 (6, 2, 3, 7) | 55.0 |

Both participants completed all four tasks without a hint, so 8 of 8 task attempts
were successful. P1 gave the correct numbers ($1,300 to spend, $225 still missing
from the $500 goal).

### What P1 said and did

- **T1, T2, T4** were finished without trouble.
- **T3 was awkward because of the tab order.** Extra money "is not the third tab
  on the left"; after Term setup and Expenses it sits two tabs away. P1 expected
  the app to guide the user step by step, move on by itself when a step is
  finished, and end on one working page with daily spending, the table, extra
  income and term settings.
- When unsure where to press, P1 "went through the tabs at the top one by one".
- P1 does not track spending today: they check the bank balance and the monthly
  summary in the bank app, judged the app's UI and guidance unsatisfactory, and
  said they would not use it, because it is hard to compete with the bank app,
  let alone with existing budgeting apps.
- Overall ease: **3 out of 7**. SUS: **42.5**.

### What P2 said and did

- **T1 and T4** were quick (0:42 and 0:31) with no errors.
- **T2 took 2:10**: P2 clicked the grocery row first, expecting to change the
  amount there, then looked for the Edit button. The answer was correct once
  found.
- **T3 took 2:02**: it "took a while to realize the difference between this
  saving and the saving when setting the term", that is, between the term's
  set-aside amount and the extra money saving.
- Quotes: "You should make the UI look nicer"; "I like how you can add a
  category".
- What confused P2: the Edit selected button has to be pressed after clicking an
  item before a change can be made; P2 expected a click on the item to open it
  for editing.
- Ease per task: 6, 2, 3, 7 (mean **4.5**). SUS: **55.0**.

## SUS answers and scores

1 = strongly disagree, 5 = strongly agree.

| # | Statement | P1 | P2 |
|---|---|---|---|
| 1 | I think that I would like to use this system frequently. | 1 | 3 |
| 2 | I found the system unnecessarily complex. | 3 | 3 |
| 3 | I thought the system was easy to use. | 2 | 3 |
| 4 | I think that I would need the support of a technical person. | 2 | 3 |
| 5 | I found the various functions well integrated. | 2 | 2 |
| 6 | I thought there was too much inconsistency. | 2 | 2 |
| 7 | I would imagine most people would learn it very quickly. | 3 | 4 |
| 8 | I found the system very cumbersome to use. | 4 | 3 |
| 9 | I felt very confident using the system. | 3 | 3 |
| 10 | I needed to learn a lot before I could get going. | 3 | 2 |

Scores (odd answers minus 1, even answers subtracted from 5, times 2.5):

- P1: (0 + 2 + 1 + 3 + 1 + 3 + 2 + 1 + 2 + 2) = 17, times 2.5 = **42.5**.
- P2: (2 + 2 + 1 + 3 + 2 + 3 + 2 + 2 + 2 + 3) = 22, times 2.5 = **55.0**.
- Mean of the two: **48.8**.

## Findings and what we will change

1. **Editing a purchase is not where users look.** Both P1 and P2 tried to change
   a purchase by clicking it, and P2 then had to find the Edit selected button;
   P1 swept the top tabs to find pages. Change: open the edit form on
   double-click (keeping the Edit button) and add a short what-to-do-next hint
   after Save term.
2. **The two savings blur together.** P2 took a while to tell "Set aside for
   saving" from the Extra money saving, and P1 wanted one guided flow that ends
   on a working page. Change: explain the two savings in one line on the term
   setup, and plan a guided first-run order that points from setup to Expenses.
3. **The value and the look are not convincing yet.** P1 saw no advantage over
   their bank app and said they would not use it; P2 asked for a nicer UI while
   liking the category feature. Change: lead with this week's amount and the
   will-it-last answer, above the fold, and polish the visual design in the next
   iteration.

## Consent and signatures

- P1: [usability/P1-consent.pdf](usability/P1-consent.pdf) (participant, lead and
  notes signature; signed on paper and photographed).
- P2: [usability/P2-consent.pdf](usability/P2-consent.pdf) (Harmony Su; lead and
  notes signature by Jayden Su, scanned).
- Session notes: [usability/P2-session-notes.pdf](usability/P2-session-notes.pdf).

## What is still open

- A third session (P3) is being run by Zhaorong Chen; the slides and this page
  will be updated with its numbers when they arrive. If P3 does not arrive before
  the deadline, the project reports the two sessions above.
