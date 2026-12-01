# Proposal and Interviews

This is the proposal we submitted in P0 and the summary of our first interviews.
The original documents are in this folder:

- [proposal.pdf](proposal.pdf) - the P0 project proposal as submitted (Group 6)
- [interviews.pdf](interviews.pdf) - the interview document: questions, raw notes,
  processed notes, and the consent signature table for each interview

## Proposal (summary)

College students who live away from home and receive money from their families
once a term or once a month manage their own money for the first time. They want
to see where the money goes, make it last until the next transfer, and save
something without giving up what they care about, such as eating out with
friends. Students who pay their own way with a part-time job are a secondary
group, because they are usually already more careful with money.

The team could reach 2 or 3 students through roommates and friends, interview
the same people more than once, and ask them to test the app during the project.
One example problem: people with several cards have to check each banking app
one by one, so it is hard to see where the money is going. A single place that
adds everything up gives that clarity. The same problem applies to worrying
about one kind of spending, such as food.

The professor approved the idea in P0 and suggested a direction we followed:
instead of connecting to real bank accounts (not covered in the course), build a
UI where the user enters each purchase directly after eating or buying
something, and make that entry very fast because it happens often. That is why
Budget Manager records purchases by hand and puts a quick-add page in front of
the most frequent ones.

## Interview summary

We did three face-to-face interviews on October 1, 2026: one with a half-time
student who works at a restaurant and is paid every two weeks, one with a junior
whose parents send money once per term, and one with an international junior who
receives about $2,500 a month from his parents. Each interview used the same
non-leading question guide (background, how the money works today, specific
stories, priorities, goals, other people), and each person signed the consent
table in [interviews.pdf](interviews.pdf).

What we heard, in short:

- **Nobody kept a budget.** All three said they had never used a budgeting app
  or a spreadsheet; they checked a banking or credit-card app to see what was
  left. One said "I don't really have an idea how to budget."
- **The balance was a surprise.** The student paid every two weeks said "every
  time I checked the credit card, the amount was always a surprise." That is the
  problem our home page answers: what is left, and will it last until the next
  transfer.
- **The once-per-term transfer is the unit of worry.** The student on a family
  allowance said they cannot say whether money will be left at the end of the
  term; they "go by feel", watch spending more closely if the second half gets
  tight, and ask family if it gets really tight. The questions users actually
  ask are "how much can I spend this week" and "how long will this last", which
  became the Where I stand page and the weekly amount.
- **Food comes first; savings are a real goal.** Food was the must-have in every
  interview, and one participant wanted to save for a move and a small business.
  That is why the app separates money set aside for saving from spending money,
  and shows a savings goal and extra money that can go to either.
- **A safety net hides the problem.** Two participants said family covers a
  shortfall, so running out is not fatal for them, but it still caused worry and
  surprises. We did not build a family-sharing feature; we made the remaining
  money and the pace visible instead.

What we changed because of the interviews: manual, fast purchase entry (the
professor's P0 suggestion matched this), the weekly amount and "will it last"
projection on the home page, and keeping savings separate from spending. What we
did not build: connecting to bank accounts, sharing with family, and automatic
bank imports.
