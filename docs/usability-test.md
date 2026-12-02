# Usability Test

Four usability sessions on the final build, following the Final Project
requirements: two interviewers in each session where possible, every group member
an interviewer at least once, and every participant signs the consent sheet.

## Method

- Session 1 (P1): 2026-12-01, about 20 minutes, think-aloud, run by Tianbin Liu,
  who carried out both the lead and the note-taking role (recorded on the sheet).
- Session 2 (P2, Harmony Su): 2026-12-01, 5 PM, about 15 minutes, think-aloud,
  run by Jayden Su, who carried out both roles (recorded on the sheet).
- Sessions 3 and 4 (P3, P4): 2026-12-01, 8 PM, run by Zhaorong Chen. The session
  notes are in this folder; their signed consent sheets are still being collected
  and are not yet in the repository (see "Consent", below).
- The app was the desktop build from `master`, starting from a clean database,
  with the sample term: money received, an amount set aside, and the term dates.
- Tasks: set up the term (T1); record purchases and correct one (T2); record
  extra income as spending and as saving and set a goal (T3); quick add and undo
  (T4).
- After the tasks: short interview questions and the ten SUS items.

## Participant results

| Code | Date | T1 | T2 | T3 | T4 | Ease (1-7) | SUS |
|---|---|---|---|---|---|---|---|
| P1 | 2026-12-01 | done alone | done alone | done alone | done alone | 3.0 | 42.5 |
| P2 | 2026-12-01 | done alone, 0:42 | done alone, 2:10 | done alone, 2:02 | done alone, 0:31 | 4.5 (6, 2, 3, 7) | 55.0 |
| P3 | 2026-12-01 | done alone, 0:10 | done alone, 1:30 | done alone, 1:25 | done alone, 0:12 | 6.75 (7, 6, 7, 7) | 80.0 |
| P4 | 2026-12-01 | done alone, 0:30 | done alone, 1:35 | done alone, 2:17 | done alone, 0:24 | 4.0 (3, 5, 2, 6) | 67.5 |

All four participants completed every task without a hint: **16 of 16 task
attempts succeeded**. The mean ease is **4.6 of 7** and the mean SUS is **61.3**
(42.5, 55.0, 80.0, 67.5). P1 gave the correct numbers ($1,300 to spend, $225 still
missing from the $500 goal).

### What the participants said and did

- **P1**: T1, T2, T4 were fine. T3 was awkward because Extra money "is not the
  third tab on the left"; P1 expected step-by-step guidance that moves on by
  itself and ends on one working page. When unsure, P1 clicked through the top
  tabs one by one. P1 checks the bank app instead of tracking spending, judged the
  UI and guidance unsatisfactory, and said they would not use it.
- **P2 (Harmony Su)**: T1 and T4 were quick; T2 took 2:10 because P2 clicked the
  grocery row expecting to edit there, then looked for the Edit button; T3 took
  2:02 to tell the term's set-aside from the Extra money saving. Quotes: "You
  should make the UI look nicer"; "I like how you can add a category".
- **P3**: very fast and comfortable (0:10, 1:30, 1:25, 0:12; ease 7, 6, 7, 7).
  Quote: "The functions are simple and easy to understand." Date selection was
  the slowest part and easy to get wrong; P3 wanted to change the amount in Quick
  Add, because the price of the same purchase (coffee) varies.
- **P4**: quick on T1, T2 and T4, slower on T3 (2:17) because the Extra Money
  labels were hard to find and the page had a lot to read. Quote: "I didn't
  understand what the Extra Money label meant." P4 wanted one page with just the
  basic entry and recording functions, spending and saving together.

## Summary paragraph

Across four sessions the tasks were never the obstacle: all sixteen attempts were
finished without a hint, and the slow moments were about knowing where to look,
not about entering amounts. Everyone could record a purchase; what varied was how
quickly they found the edit control and whether they understood Extra money. The
strongest split was between P3, who called the functions "simple and easy to
understand" (ease 7, 6, 7, 7), and P1, who judged the app against their bank app
and said they would not use it. Three changes went into the final build: the
detailed working now includes extra spending money, the date fields are English
and easier to hit, and Quick add no longer requires a trip to Expenses. Two more
changes are planned for the next iteration and are not claimed as done: opening
the edit form on a row double-click, and a guided first-run order that explains
Extra money and the two savings in one line. We kept the findings as observed
rather than rounding them up, because the two low scores came from real
participants, not from the build breaking.

## Interview questions

The sessions used the same short guide:

1. Which step felt slower or more awkward than it should? What did you expect?
2. Was there anything you expected to find but did not?
3. When you were not sure what to press, what did you do?
4. Compared with how you track money now, what is better and what is worse?
5. Would you use this app? Why or why not?
6. Overall, how easy was it, from 1 (hard) to 7 (easy)?

P1 answered all six. P2, P3 and P4 answered the first five and then rated the four
tasks and the ten SUS items; their answers are recorded in the session notes.

## Processed notes

- **P1** (Tianbin Liu): completed every task and gave the right amounts. Found T3
  awkward because Extra money sits two tabs from Expenses; wanted step-by-step
  guidance that ends on one working page; checked the bank app instead of tracking
  spending and would not adopt the app. Ease 3/7, SUS 42.5.
- **P2** (Harmony Su, Jayden Su): all tasks done, but T2 (2:10) and T3 (2:02) were
  slow because P2 clicked the row expecting to edit it and because the two savings
  were easy to confuse. Liked adding categories, asked for a nicer UI. Ease 4.5/7,
  SUS 55.0.
- **P3** (Zhaorong Chen): fastest of the four (0:10, 1:30, 1:25, 0:12) and found
  the functions simple. The only friction was date selection, which was slow and
  easy to get wrong, and P3 wanted the amount editable in Quick add. Ease 6.75/7,
  SUS 80.0.
- **P4** (Zhaorong Chen): all tasks done; T3 (2:17) was slower because the Extra
  Money label was unclear and the page had a lot to read. P4 wanted one page with
  the basic entry and recording functions, spending and saving together. Ease
  4.0/7, SUS 67.5.

Raw notes: [usability/P2-session-notes.pdf](usability/P2-session-notes.pdf),
[usability/P3-session-notes.pdf](usability/P3-session-notes.pdf),
[usability/P4-session-notes.pdf](usability/P4-session-notes.pdf), and the P1 notes
in this document.

## SUS answers and scores

1 = strongly disagree, 5 = strongly agree.

| # | Statement | P1 | P2 | P3 | P4 |
|---|---|---|---|---|---|
| 1 | I think that I would like to use this system frequently. | 1 | 3 | 3 | 2 |
| 2 | I found the system unnecessarily complex. | 3 | 3 | 2 | 2 |
| 3 | I thought the system was easy to use. | 2 | 3 | 5 | 5 |
| 4 | I think that I would need the support of a technical person. | 2 | 3 | 1 | 3 |
| 5 | I found the various functions well integrated. | 2 | 2 | 3 | 3 |
| 6 | I thought there was too much inconsistency. | 2 | 2 | 2 | 2 |
| 7 | I would imagine most people would learn it very quickly. | 3 | 4 | 5 | 4 |
| 8 | I found the system very cumbersome to use. | 4 | 3 | 3 | 3 |
| 9 | I felt very confident using the system. | 3 | 3 | 5 | 5 |
| 10 | I needed to learn a lot before I could get going. | 3 | 2 | 1 | 2 |

Scores (odd answers minus 1, even answers subtracted from 5, times 2.5):

- P1: 17, times 2.5 = **42.5**.
- P2: 22, times 2.5 = **55.0**.
- P3: 32, times 2.5 = **80.0**.
- P4: 27, times 2.5 = **67.5**.
- Mean of the four: **61.3**.

P2's sheet had been scored 70 by adding the raw answers and multiplying by 2.5;
the standard reverse scoring gives 55.0. P3's and P4's sheets were re-scored the
same way, to 80.0 and 67.5.

## Findings and what we will change

1. **Finding and editing a purchase is not where users look.** P2 and P4 clicked
   the row or the amount first and then had to find the edit control; P1 clicked
   through the top tabs to find pages. Change: open the edit form on double-click
   (keeping Edit selected), and add a short what-to-do-next hint after Save term.
2. **Extra money is unclear and split across sections.** P2 took a while to tell
   the term set-aside from the Extra money saving; P4 did not understand the
   Extra Money label and wanted spending and saving on one page; P1 wanted one
   guided flow. Change: rename or explain Extra money in one line, explain the two
   savings, and plan a guided first-run order that ends on one working page.
3. **Small frictions in the daily loop add up.** P3 found date selection slow and
   error-prone and wanted to change the amount in Quick Add; P1 saw no advantage
   over the bank app. Change: make Quick Add's amount editable and make the date
   picker easier to hit; lead with this week's amount and the will-it-last answer,
   above the fold.

## Consent and signatures

- P1: [usability/P1-consent.pdf](usability/P1-consent.pdf) (participant, lead and
  notes signature; signed on paper and photographed).
- P2: [usability/P2-consent.pdf](usability/P2-consent.pdf) (Harmony Su; lead and
  notes signature by Jayden Su, scanned).
- P3 and P4: [usability/P3-P4-consent.pdf](usability/P3-P4-consent.pdf). The P1
  sheet is for Tom Chen and carries his handwritten signature; the P2 sheet
  carries a handwritten signature but its printed-name line is blank in the file
  the interviewer supplied. Both sheets name Zhaorong Chen as the interviewer and
  carry his signature, because each session was run by one person.
- Interviewer notes used: P2 session notes
  [usability/P2-session-notes.pdf](usability/P2-session-notes.pdf).

## What is still open

- The P2 sheet in [usability/P3-P4-consent.pdf](usability/P3-P4-consent.pdf) has
  a handwritten signature but the printed-name line is blank in the supplied file;
  the name is being confirmed with the interviewer.
- Each of the four sessions was run by one person, who covered both the lead and
  the note-taking role. The signed sheets say so rather than listing a second
  interviewer who was not in the room.
