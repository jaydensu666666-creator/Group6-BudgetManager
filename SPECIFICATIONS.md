# Specifications

What the system does to meet each user requirement in
[REQUIREMENTS.md](REQUIREMENTS.md). Money is in US dollars and every amount is
rounded to the nearest cent.

## Main Feature: Planning the term

S-1 (UR-1): The system shall accept the money received only if it is a number
greater than $0 and at most $1,000,000.00.

S-2 (UR-2): The system shall accept an amount to set aside for saving from $0 up
to the money received. An empty box means $0.

S-3 (UR-1): The system shall require a term start date and a next transfer date
at least one day after the start date. The term covers the start date up to the
day before the next transfer; the transfer day belongs to the next term.

S-4 (UR-2): The system shall calculate the money the user can spend this term as
the money received minus the amount set aside for saving, plus extra money the
user chose to spend this term (S-22), plus what the user carried over from last
term (S-27).

S-5 (UR-3): The system shall let the user change the money received, the amount
set aside, and the dates at any time. Recorded purchases are kept. New dates that
would leave one of this term's purchases outside the term are refused with a
message. Once the next transfer date has passed, a start date on or after it
starts a new term instead: the new term is saved as its own row in the budget
table, and last term's purchases stay with last term's row. A purchase belongs to
its term by budget_id, never by its date, so changing the new term's dates can
not bring last term's purchases into its totals, and the new term starts with
nothing to undo. Starting the next term before the transfer date is refused, so
the running term's purchases are never hidden early.

## Main Feature: Recording money in and out

S-6 (UR-4, UR-8): The system shall accept a purchase only when:

- the amount is a number greater than $0 and at most $1,000,000.00 (text like
  "$1,200.50" is accepted; commas are only allowed as thousands separators, so
  "12,50" is refused; zero, negative numbers, words, "1e5", NaN and infinity are
  not accepted),
- the date is on or after the term start date and before the next transfer date,
- the note is at most 100 characters (spaces at the start and end are removed; the
  note can be empty).

Anything else is rejected with a message that says what to fix, and nothing is
saved.

S-7 (UR-4): The system shall add a valid purchase to the list with an id that no
other saved purchase has, in this term or in any earlier term.

S-8 (UR-5): The system shall let the user correct the amount, date and note of a
recorded purchase. The same rules as S-6 apply; a rejected correction leaves the
purchase as it was.

S-9 (UR-6): The system shall remove a purchase when the user asks, without a
confirmation dialog, because the removal can be undone (S-10).

S-10 (UR-7): The system shall remember the user's most recent add, correction or
removal and reverse it when the user presses Undo. One step of undo is kept. An
undo that would bring back a purchase outside the current term dates is refused
with a message. After every add, correction, removal or undo, the system shows
the total spent and the money left right on the Expenses page.

S-11 (UR-8): The system shall show this term's purchases newest first (on the
same date, the one recorded last comes first), with date, note and amount. A new
purchase starts on today's date (or the term start date if the term has not
started yet).

## Main Feature: Checking where they stand

S-12 (UR-9): The system shall calculate the total spent as the sum of this term's
purchases each time it is shown (it is not stored), and the money left to spend
as the spendable money (S-4) minus the total spent. The money left can go below
zero.

S-13 (UR-10): The system shall work out the spending pace as the purchases dated
from the term start through today divided by the number of days from the term
start through today (today counts as a day). If the user keeps that pace, the
projected spending is everything recorded so far plus the pace times the days
left after today before the next transfer. The money lasts if the projected
spending is not more than the spendable money. If it does not last, the system
shows the date it runs out: today plus the money left divided by the pace,
rounded up to a whole day (today if nothing is left).

S-14 (UR-11): The system shall work out this week's amount. Weeks start on Monday,
except that the first week starts on the term start date. This week's amount is
the spendable money minus what was spent before this week, divided by the number
of weeks left including this one (a partial week counts as a week). What the user
can still spend this week is this week's amount minus what they spent this week,
and never more than the money left in the term.

S-15 (UR-3, UR-4 to UR-7): The system shall save the term and every purchase in a
SQLite database (budget.db in the user's app data folder) right after each change
and load them when the app starts, so nothing is lost when the app closes. The
database has the six tables in the ER diagram in docs/: budget (one row per
term), expense, category, budget_category (the per-term limits), income and
savings_goal. Every purchase row names the term it belongs to, so a purchase
belongs to its term by budget_id and not by its date.

S-16 (UR-9 to UR-11): The system shall show money with a dollar sign, two
decimals and thousands separators, with the minus sign before the dollar sign
(for example -$2,500.00). The money left is green when it is $0 or more and red
when it is below zero.

S-17 (UR-1): The system shall open on the Term setup tab when no term has been
set up yet, and on the Where I stand tab otherwise. When the next transfer date
has passed, the Where I stand tab says the term is over and points to Term setup
to start the next one.

## Categories and spending limits

S-18 (UR-12): On first setup, the app creates Food, Transport, Housing, School,
Entertainment, and Other. Expenses provides a picker and a category column.
Purchases with no category appear as Uncategorized. Categories persist through
Quick Add, Undo, and reopening the app.

S-19 (UR-12): Users can add, rename, and delete categories in Where it goes.
Names are trimmed, limited to 30 characters, and compared case-insensitively
for duplicates. Uncategorized is reserved. After confirmation, deleting a
category keeps its purchases as Uncategorized and removes its limits from
all terms. Renamed or deleted defaults are not recreated on restart.

S-20 (UR-13): Where it goes displays one bar per category, including
Uncategorized, with the dollar total and percentage of all spending recorded
for the current term. With no spending, every share is zero.

S-21 (UR-14): A category can have one limit per term. Save or replace it with an
amount from $0.00 through $1,000,000.00, or confirm its removal. The budget shows
how much remains under the limit or the amount over it. Going over a limit
does not block purchases. Limits are stored by category and term in SQLite
and remain with that term when a new one starts.

## Extra money and the savings goal

S-22 (UR-15): The system shall accept extra money only when the amount is a
number greater than $0 and at most $1,000,000.00, the date is on or after the
term start and before the next transfer date, and the note is at most 100
characters. The user chooses Spend it, which adds the money to what can be spent
this term, or Add to savings, which adds it to saved money and not to spending.
Extra money is saved with the term it belongs to, so it stays with that term
when a new one starts, and a rejected amount is not saved.

S-23 (UR-16, UR-17): The system shall calculate saved money as the amount set
aside in earlier terms plus the amount set aside this term plus extra money the
user added to savings; the total is never stored. The goal is a target from
$0.00 through $1,000,000.00 and the goal belongs to the student, not to one term.
The Extra money page shows the money saved, the target, the percentage reached
(zero when the target is zero) and the amount still missing, which never goes
below zero. It also lists this term's extra money newest first with date, note,
amount and whether it was spent or saved.

S-24 (UR-16): The system shall keep extra money, the savings goal and the money
saved when the app is closed and opened again.

## Quick add

S-25 (UR-18): The system shall offer at most five quick-add choices from this
term's purchases, grouped by the same amount, note and category. The group with
the most purchases comes first; ties go to the most recent date and then the
newest purchase. One click records a new purchase with the same amount, note and
category, dated today, under the normal purchase rules (S-6). A quick add can be
undone only while it is still the most recent change; after any other change the
quick-add Undo is unavailable, so it can not undo someone else's change.

## Starting the next term and past terms

S-26 (UR-19): When today is on or after the current next transfer date, Term
setup offers Start next term. Starting it creates a new budget row with the same
money received and the same amount set aside. The new term starts on the old next
transfer date and runs as many days as the term before it. Before the transfer
date the button is not offered, so a running term is never closed early, and a
failed save leaves the old term as it was.

S-27 (UR-19): The carried-over amount is calculated and never stored. It is what
was left in the term before: its spendable money, including what that term
carried over and not counting extra income, minus that term's purchases, and
never below zero, so an overspent term carries nothing. It is calculated again
when the term is loaded, so a restart shows the same amount.

S-28 (UR-20): Term setup lists every saved term newest first, with start and end
dates, money received, money spent and money left, using the same calculation as
S-27.

## Can I afford it?

S-29 (UR-21): The page shall accept a price greater than $0 and at most
$1,000,000.00 and show, without recording anything: the money left after buying
it, what is left for this week (never more than the money left), whether the
projected spending including this purchase still fits in the spendable money,
and, when it does not, the amount to spend less each day until the next transfer
(the overrun divided by the days left after today). A price that is not money,
is not above zero, or is too large is refused with a message.
