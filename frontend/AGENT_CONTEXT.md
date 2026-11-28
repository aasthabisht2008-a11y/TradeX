# TradeX frontend notes

Plain HTML + CSS + JavaScript (no framework, no build step). 11 pages, served by the C++ server itself, so `API_BASE` is `''`
(same origin) and `USE_MOCK` is `false` in `js/config.js`.

Set `USE_MOCK = true` only to work on the pages without the C++ server: `js/mock.js` then fakes the whole API.

## Pages
| Page | What it shows | Calls |
|---|---|---|
| index.html | landing page | - |
| login.html | register / log in | POST /register, POST /login |
| dashboard.html | quotes, live price chart, candles | GET /quotes, GET /candles/:sym, /stream |
| trade.html | order ticket, order book, live trades | POST /order, GET /book/:sym, /stream |
| orders.html | open orders, cancel | GET /orders, DELETE /order/:id |
| portfolio.html | cash, holdings, profit and loss | GET /portfolio |
| history.html | trades (filters, CSV), order log | GET /trades, GET /orderlog |
| depth.html | market depth chart | GET /book/:sym, /stream |
| performance.html | engine speed, RAM vs disk | GET /metrics |
| receipts.html | trade receipts + **Verify Ledger Chain** button | GET /receipts, GET /verify |
| profile.html | contact details (browser only), password, **summary card** | POST /password, GET /portfolio, /orders, /trades |

The 6 stocks are fixed (AAPL, MSFT, TSLA, GOOG, AMZN, NVDA). There is no "My Stocks" page and no `/stocks` endpoint.

## Backend contract (what the pages read)
- `GET /metrics` is flat: `orders_per_sec, p50_match_us, p95_match_us, p99_match_us, avg_match_us, max_match_us, ram_bytes, open_orders,
  orders_total, trades_total, uptime_s` and, once the start-up benchmark has finished,
  `bench_ram_us, bench_db_us, bench_disk_orders` (RAM vs a disk write per trade).
- `GET /trades` and `GET /receipts` include `order_id`; receipts also have `receipt_number` and `trade_id`.
- `/stream?symbol=AAPL&token=...` sends `snapshot`, `book`, `trade` (with `mine: true/false`) and `fill` events. The server checks for
  changes every 250 ms; the page also batches events every 250 ms.
- `GET /verify` returns `{valid, count, last_hash}` or `{valid:false, broken_at_trade_id, error}`.

## Storage in the browser
Contact details (name, email, phone) and the session token live in the browser (`localStorage` / `sessionStorage`). The server never sees them.
