# The Limit Order Book

## Plain English

When you want to buy a stock, you have two choices. You can say *"buy me 100 shares right now
at whatever the going price is"* — that's a **market order**. Or you can say *"I'm willing to
buy 100 shares, but only at $180.50 or better — I'll wait"* — that's a **limit order**.

Market orders execute immediately. Limit orders that can't execute immediately **wait in line**.
The **limit order book** is that waiting line: it is the complete list of every unfilled limit
order at the exchange for one stock, at this instant.

The book has two sides:

- **Bids** — people waiting to BUY. Sorted best-first, and for buyers "best" = highest price.
- **Asks** (or offers) — people waiting to SELL. Best-first = lowest price.

The highest bid and the lowest ask never overlap (if they did, they'd just trade with each
other and disappear). The gap between them is the **spread**. The midpoint is the **mid price**
— the closest thing to "the" price of the stock at any instant.

Within a single price, orders queue **first-come-first-served**. This pairing — better price
goes first, and at equal prices earlier arrival goes first — is called **price-time priority**,
and it is the core fairness rule of almost every electronic exchange. (It's also why
low-latency engineering exists: being 1µs earlier puts you ahead in the queue at your price.)

A trade happens when an incoming order is **marketable** — a buy priced at or above the best
ask, or a sell priced at or below the best bid. The incoming (**aggressive**/**taker**) order
consumes resting (**passive**/**maker**) orders from the front of the opposite queue until it's
filled or no longer marketable; any remainder of a limit order joins the book and waits.

## Precise version

For one instrument, the book is two priority queues of orders:

- An **order** is a tuple `(order_id, side, price, quantity, timestamp)`.
- A **price level** is the FIFO queue of all resting orders at one exact price on one side.
- **Priority key:** primary = price (descending for bids, ascending for asks);
  secondary = time of arrival (earlier wins). Modifying an order's price, or increasing its
  size, sends it to the back; in most markets a pure size *decrease* keeps priority.
- **Depth naming:** "level 1" = best bid/ask, "level 2" = second-best price, etc.
- **Matching:** an incoming order trades at the *resting* order's price (price improvement goes
  to the aggressor), walking level by level through the opposite side.

Data granularities you'll hear about constantly:

| Name | Contents | A.k.a. |
|------|----------|--------|
| **L1** | best bid/ask price + size only | top of book |
| **L2** | aggregate size at each price level | market-by-price, "depth" |
| **L3** | every individual order, with its queue position | market-by-order |

ITCH (next concept note) is an L3 feed — that's why we can rebuild the book *exactly*,
including who is where in each queue.

**Invariants** (we will write tests for these — they define correctness of our engine):

1. **No crossed book:** after processing any event, `best_bid < best_ask`
   (allowing the locked case `==` only transiently, never after matching completes).
2. **FIFO within a level:** executions at a price consume orders in strict arrival order.
3. **Share conservation:** for every order, `original_qty = executed + canceled + still_resting`.

## Tiny example

```
        BIDS (buyers)            ASKS (sellers)
  price     qty (queue)      price     qty (queue)
  180.50    300 [A:200,B:100]  180.53   150 [C:150]
  180.49    500 [D:500]        180.54   400 [E:250,F:150]
```
Best bid 180.50, best ask 180.53 → spread = 3 cents, mid = 180.515.

An incoming **market buy for 200** walks the ask side:
1. Takes all 150 of C at 180.53 (front of the best level).
2. Needs 50 more → takes 50 from E at 180.54 (E was ahead of F, so E fills first).

New best ask: 180.54 with 350 remaining `[E:200, F:150]`. The bid side is untouched.
Total traded: 150 @ 180.53 + 50 @ 180.54. Every invariant above still holds — check them.

## How this shows up in interviews

**Q1. "Design an order book. What data structures?"**
Strong answer: per side, a sorted structure of price levels (map keyed by price, or — since
ticks are discrete and prices cluster — a flat array indexed by tick, which is what we'll
benchmark in Phase 3), each level holding a FIFO queue of orders (intrusive doubly-linked list
so cancel-by-id is O(1)), plus a hash map `order_id → order` for direct cancel/modify lookup.
Then discuss the operation mix: adds/cancels vastly outnumber executions, most activity is at
or near the best, and cancels arrive by id — that mix drives the design.

**Q2. "What's the difference between L2 and L3 data?"**
L2 tells you total size per price; L3 tells you each individual order. Only L3 lets you know
your own queue position — which decides whether your resting order actually fills before the
price moves away. Queue position is a core input in Phase 4's fill simulation.

**Q3. "A limit buy arrives priced above the best ask. What happens?"**
It's marketable — it executes immediately against the ask side at the *resting* orders' prices
(walking up level by level), and only a remaining unfilled portion, if any, rests at its limit
price. It never rests while still crossing the book — that would violate the no-crossed-book
invariant.

**Q4. "Why do exchanges use price-time priority at all?"**
Price priority rewards posting better prices (tighter spreads — better market quality); time
priority rewards being willing to commit early, and gives a deterministic, auditable tie-break.
Some venues use pro-rata allocation instead (splitting fills by size), which changes incentives
— worth mentioning to show you know the design space.

## Further reading

- Larry Harris, *Trading and Exchanges* — Ch. 4 ("Orders and Order Properties") and Ch. 6
  ("Order-Driven Markets"). The standard reference for market structure vocabulary.
- David Gross, *"Trading at light speed: designing low latency systems in C++"*, CppCon 2022 —
  builds an order book with exactly the operation-mix reasoning from Q1.
- LOBSTER's "output" documentation (lobsterdata.com) — a concrete L3 feed reduced to CSV;
  see the companion note [[itch-and-lobster-data]].
