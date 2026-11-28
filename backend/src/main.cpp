// TradeX server: matching engine + bots + API + website in one program.
//   ./tradex [--port 8080] [--web ../frontend] [--data ./data] [--seed 20000] [--no-bench]
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>
#include <httplib.h>
#include "api/Routes.h"
#include "common/Metrics.h"

using namespace tx;

static std::atomic<bool> g_stop{false};
static void onSignal(int) { g_stop = true; }

int main(int argc, char** argv) {
    int port = 8080, seed = 20000;
    std::string web = "../frontend", data = "data";
    bool runBench = true;
    for (int i = 1; i < argc; i++) {
        const bool more = i + 1 < argc;
        if (!std::strcmp(argv[i], "--no-bench")) runBench = false;
        else if (!std::strcmp(argv[i], "--port") && more) port = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--web") && more) web = argv[++i];
        else if (!std::strcmp(argv[i], "--data") && more) data = argv[++i];
        else if (!std::strcmp(argv[i], "--seed") && more) seed = std::atoi(argv[++i]);
    }
#ifndef _WIN32
    std::signal(SIGPIPE, SIG_IGN);
#endif
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    std::filesystem::create_directories(data);
    TradingEngine engine;
    std::unique_ptr<Database> db;
    try { db = std::make_unique<Database>((std::filesystem::path(data) / "tradex.db").string()); }
    catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; }
    importLegacyFiles(*db, data);                         // one-time copy of users.txt / trades.csv from the old version
    SqliteRepository repo(*db);

    // Restart: load the saved trades, check the hash chain, and rebuild every balance by replaying them.
    std::vector<Trade> saved = repo.loadTrades();
    VerifyResult chain = verifyChain(saved);
    for (const Trade& t : saved) engine.replayTrade(t);
    engine.setRepository(&repo);
    engine.restoreOrderLog();
    const int restoredOrders = engine.restoreOpenOrders();

    UserManager users(*db);
    SessionManager sessions(*db);
    engine.seedBook(seed);
    engine.matchStats.reset();                           // metrics should describe live traffic, not the start-up load
    engine.orderStats.reset();

    SimulatedPriceSource prices;
    BotManager bots(engine, prices);
    BenchState bench;
    std::atomic<int> streamClients{0};
    AppContext ctx{engine, users, sessions, bots, bench, g_stop, streamClients};

    httplib::Server server;                              // cpp-httplib: one thread from a pool per request
    server.new_task_queue = [] { return new httplib::ThreadPool(64); };   // every open live stream keeps one thread busy
    server.set_payload_max_length(100000);
    server.set_exception_handler([](const httplib::Request&, httplib::Response& res, std::exception_ptr) {
        res.status = 500;
        res.set_content("{\"error\":\"Internal error\"}", "application/json");
    });
    if (!server.set_mount_point("/", web)) { std::fprintf(stderr, "Website folder not found: %s (use --web)\n", web.c_str()); return 1; }
    server.set_file_request_handler([](const httplib::Request&, httplib::Response& res) { res.set_header("Cache-Control", "no-cache"); });
    registerRoutes(server, ctx);
    if (!server.bind_to_port("0.0.0.0", port)) { std::fprintf(stderr, "Could not listen on port %d (is another copy running?)\n", port); return 1; }
    std::thread serverThread([&] { server.listen_after_bind(); });
    bots.start();
    std::thread benchThread;
    if (runBench) benchThread = std::thread([&] { bench.set(runBenchmark()); });

    std::printf("====================================================\n");
    std::printf("  TradeX - 2nd-year B.Tech project\n");
    std::printf("====================================================\n");
    std::printf("  website : http://localhost:%d\n", port);
    std::printf("  book    : sorted linked list per side, FIFO list per price\n");
    std::printf("  seeded  : %d resting bot orders\n", seed);
    std::printf("  ledger  : %zu saved trades replayed, hash chain %s\n", saved.size(),
                chain.valid ? "OK" : ("BROKEN - " + chain.error).c_str());
    std::printf("  orders  : %d resting user orders restored\n", restoredOrders);
    std::printf("  RAM     : %.1f MB\n", residentBytes() / 1048576.0);
    std::printf("  stop    : Ctrl+C\n");
    std::printf("====================================================\n");
    std::fflush(stdout);

    while (!g_stop) std::this_thread::sleep_for(std::chrono::milliseconds(200));

    std::printf("Shutting down...\n");
    bots.stop();
    server.stop();                                       // live streams see g_stop and end
    if (serverThread.joinable()) serverThread.join();
    if (benchThread.joinable()) benchThread.join();
    std::printf("Bye.\n");
    return 0;
}
