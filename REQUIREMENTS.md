# User Requirements

Who this is for: a college student who lives on money their family sends once a
term (or once a month) and wants to know how much they can spend until the next
transfer arrives.

Each requirement says what the user should be able to do. How the system does it
is in [SPECIFICATIONS.md](SPECIFICATIONS.md).

## Main Feature: Planning the term

UR-1: The user should be able to enter how much money they received for this
term, the day the term started, and the date the next transfer will arrive.

UR-2: The user should be able to set aside part of that money for saving, so it
is not counted as money they can spend.

UR-3: The user should be able to change the money received, the amount set
aside, or the dates later if they typed something wrong or their plans change,
and start the next term when the next transfer arrives.

## Main Feature: Recording money in and out

UR-4: The user should be able to record a purchase with its amount, the date
they made it, and a short note about what it was for.

UR-5: The user should be able to correct a purchase they recorded wrong (amount,
date, or note).

UR-6: The user should be able to remove a purchase they recorded by mistake.

UR-7: The user should be able to undo their last add, correction, or removal if
they did it by accident.

UR-8: The user should be able to see the purchases they recorded, and be told
clearly when a purchase they typed cannot be saved and why (for example an amount
of $0 or a date outside the term).

## Main Feature: Checking where they stand

UR-9: The user should be able to see how much they have spent so far and how much
of the term's money is left to spend, updated as soon as they record, correct,
or remove a purchase.

UR-10: The user should be able to see whether their money will last until the
next transfer if they keep spending at their current pace, and if not, about
when it will run out.

UR-11: The user should be able to see how much they can still spend this week.

## Categories and spending limits

UR-12: The user can categorize a purchase when recording or editing it, see its
category in Expenses, and add, rename, or delete categories.

UR-13: The user can see how much they spent in each category this term and each
category's share of their total spending.

UR-14: The user can set, update, or remove a category spending limit for the
current term and see how much remains or how far over the limit they are.

## Extra money and the savings goal

UR-15: The user should be able to record money that arrives outside the regular
transfer (for example a gift or payment for tutoring), with its amount, date and
a short note, and choose to spend it this term or add it to savings.

UR-16: The user should be able to set a savings goal (a target amount), see how
much is saved so far across terms, and how much is still missing.

UR-17: The user should be able to see the money that came in this term and
whether each amount was spent or saved.

## Quick add

UR-18: The user should be able to record a purchase they make often with one
click, from a list of the purchases they record most, and undo that quick add if
it was a mistake.

## Starting the next term and past terms

UR-19: The user should be able to start the next term in one step when the next
transfer arrives, keeping the same money received and amount set aside, and
choose whether what was left last term comes with it.

UR-20: The user should be able to see a list of the terms they have saved, with
the money received, spent and left in each one.

## Can I afford it?

UR-21: The user should be able to type a price before buying something and see
what it would do: the money left, what is left for this week, whether the money
still lasts until the next transfer and, if not, how much less they would need
to spend each day.
