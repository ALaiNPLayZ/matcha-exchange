# ITCH and LOBSTER: what our market data actually is

## Plain English

An electronic exchange is a computer that receives orders and matches them. Everything that
happens inside it — every new order, every cancel, every trade — is broadcast to the world as
a **feed**: a firehose of tiny messages, one per event, in a compact binary format.

**ITCH** is Nasdaq's outbound feed format (the product is called *TotalView-ITCH*; the current
version is 5.0). It is **market-by-order (L3)**: it doesn't tell you "the book looks like
this" — it tells you *every event*, and you are expected to rebuild the book yourself by
replaying them. On a busy day that's on the order of a few hundred million messages. That
rebuild is exactly Phase 1 of this project — every trading firm has this component, usually
called a **feed handler**.

(Fun lore: ITCH's inbound sibling — the protocol for *sending* orders — is called OUCH.
Nasdaq engineers have a sense of humor.)

**LOBSTER** is an academic service (lobsterdata.com) that has already done this replay for
NASDAQ stocks and sells the result as clean CSV files — with a free sample: 2012-06-21 for
AMZN/AAPL/GOOG/INTC/MSFT. For each stock/day you get **two files that line up row for row**:

1. a **message file** — the event stream (simplified ITCH), and
2. an **orderbook file** — the top-N book levels *immediately after* each message.

That pairing is a gift: we replay their message file through OUR book engine and after every
single message compare our book to their book row. Any mismatch = our bug. A full day with
zero mismatches is Phase 1's correctness proof. In testing terms, LOBSTER is our **oracle**.

## Precise version

### ITCH 5.0 (what we'll parse)

- **Binary, big-endian** ("network byte order" — most-significant byte first; x86 is
  little-endian, so we byte-swap every multi-byte field), fixed-size fields, no delimiters.
- Each message starts with a 1-byte **type** character. The ones that matter for book-building:

| Type | Meaning | Key fields |
|------|---------|-----------|
| `S` | System event (market open/close…) | event code |
| `R` | Stock directory (per-symbol metadata) | symbol, tick size |
| `A` / `F` | **Add order** (F = with attributed firm) | order ref, side, shares, symbol, price |
| `E` | **Order executed** (at its resting price) | order ref, executed shares, match id |
| `C` | Executed at a *different* price (rare) | + execution price |
| `X` | **Order cancel** (partial — reduce shares) | order ref, canceled shares |
| `D` | **Order delete** (remove entirely) | order ref |
| `U` | **Order replace** (cancel+add, new ref, loses queue priority) | old ref, new ref, shares, price |
| `P` | Trade in hidden/non-displayed liquidity | (doesn't change the visible book) |

- **Timestamps:** 48-bit unsigned, **nanoseconds since midnight** ET.
- **Prices:** unsigned fixed-point, price × 10 000 (so `1 850 300` = $185.03). No floats
  anywhere in the feed — and none in our engine either: float equality/rounding is how book
  reconstructions go subtly wrong. Integers in, integers stored, integers compared.
- Messages arrive length-prefixed (in the file format: 2-byte big-endian length, then payload).

### LOBSTER files (our oracle)

`AMZN_2012-06-21_34200000_57600000_message_10.csv` — columns:

| col | field | notes |
|-----|-------|-------|
| 1 | time | seconds after midnight, decimal, ns precision (e.g. `34200.017459617`) |
| 2 | event type | 1=new limit order · 2=partial cancel · 3=delete · 4=execute visible · 5=execute hidden · 6=cross · 7=halt |
| 3 | order id | LOBSTER's id for the resting order |
| 4 | size | shares |
| 5 | price | dollars × 10 000 (same convention as ITCH) |
| 6 | direction | 1=buy side, −1=sell side |

`..._orderbook_10.csv` — row *i* = book state immediately after message *i*:
`ask1_price, ask1_size, bid1_price, bid1_size, ask2_price, …` out to level 10. Missing levels
are dummy-filled (asks `9999999999`, bids `-9999999999`). The `34200000_57600000` in the file
names is the time window in ms after midnight: 09:30–16:00, regular trading hours.

Two honesty-relevant quirks to remember for later phases: LOBSTER shows only *visible*
liquidity (hidden-order executions appear as type 5 but the hidden orders never appear in the
book), and it's one instrument on one venue — NASDAQ's slice of a fragmented US market.

### ITCH sample files

Nasdaq historically hosts full-day raw ITCH captures at `emi.nasdaq.com` (e.g.
`12302019.NASDAQ_ITCH50.gz`, ~5 GB compressed / ~13 GB raw, every symbol, every message).
Availability gets checked during bootstrap and the decision recorded in `docs/decisions.md`.
The plan per SPEC: parse real ITCH if available; validate book logic against LOBSTER either way.

## Tiny example (the actual first rows of our AMZN file)

```
34200.017459617, 5, 0,        1,  2238200, -1   ← hidden-order execution (id 0: order never visible)
34200.189607670, 1, 11885113, 21, 2238100,  1   ← new limit BUY, 21 sh @ $223.81
```

And the orderbook file's matching rows (first two column pairs only):

```
row 1:  ask1 = 2239500 × 100    bid1 = 2231800 × 100    ← book after the hidden exec: unchanged
row 2:  ask1 = 2239500 × 100    bid1 = 2238100 × 21     ← the new buy IS the best bid now
```

Row 1 teaches the quirk: a type-5 execution against hidden liquidity does *not* change the
visible book (and its order id is 0 — the order was never shown). Row 2 is the ordinary case:
one message in, one deterministic book change out. Our Phase-1 engine replays all 269,748
messages of this day and must match all 269,748 book rows. That diff is the whole test.

## How this shows up in interviews

**Q1. "Why are exchange feeds binary instead of JSON/text?"**
Size and speed: fixed-size binary fields make messages ~3–10× smaller than text and parseable
with a pointer cast + byte-swap instead of text scanning — at hundreds of millions of
messages/day, parse cost and bandwidth dominate. Fixed layouts also mean zero allocation and
branch-predictable parsing. (Bonus point: the spec-defined layout doubles as the wire *and*
the storage format.)

**Q2. "What's the difference between market-by-price and market-by-order?"**
MBP gives aggregate size per level (L2); MBO gives every order (L3). MBO is strictly more
information: you can derive MBP from MBO but not vice versa, and only MBO reveals queue
position and lets you track individual order lifecycles (add → partial fills → cancel).

**Q3. "How would you validate a book reconstruction with no reference implementation?"**
Layered: (1) invariant checks after every message — no crossed book, non-negative sizes,
share conservation per order id; (2) an independent oracle if one exists — for us, LOBSTER's
orderbook file diffed row-by-row over a full day; (3) determinism — replay the same file
twice, require byte-identical output. Mentioning the oracle idea specifically signals you've
actually done this.

**Q4. "An Execute message arrives for an order id you've never seen. What do you do?"**
Say what it implies — either a parser gap (a message type you dropped, e.g. `F` adds or `U`
replaces) or a stream gap — and that the handler must make it loud: count it, log it, and
flag book state as suspect, never silently skip. Real feed handlers track sequence numbers
and request retransmission; from a file, an unknown id almost always means *your* bug.

## Further reading

- Nasdaq, *TotalView-ITCH 5.0 specification* (PDF, ~30 pages, very readable — skim §4's
  message layouts; it becomes our `struct` definitions in Phase 1).
- LOBSTER documentation: lobsterdata.com → "output" page (file formats, event types).
- Companion note: [[limit-order-book]] — what we rebuild from this data.
