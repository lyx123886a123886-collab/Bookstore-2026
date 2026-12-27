#include "BlockList.hpp"

namespace fs = std::filesystem;
using namespace std;

namespace {
constexpr int rows = 255 * 97;
constexpr int queries = 9600;
using Store = BlockList<60>;

struct Workspace {
    fs::path original = fs::current_path();
    fs::path dir = fs::temp_directory_path() / ("bookstore-bench-" + to_string(random_device{}()));
    Workspace() {
        if (!fs::create_directory(dir)) throw runtime_error("Temporary directory already exists");
        fs::current_path(dir);
    }
    ~Workspace() {
        error_code ec;
        fs::current_path(original, ec);
        for (auto file : {"data_bench", "info_bench"}) fs::remove(dir / file, ec);
        fs::remove(dir, ec);
    }
};

string key(int i) { return to_string(100000 + i); }

void benchmark(const string& mode, int capacity, const vector<int>& ids) {
    vector<double> times;
    size_t hits = 0, reads = 0;
    vector<int> expected(rows);
    iota(expected.begin(), expected.end(), 0);
    for (int trial = 0; trial < 3; ++trial) {
        Store db("bench", capacity);
        auto start = chrono::steady_clock::now();
        if (mode == "scan") {
            for (int i = 0; i < 100; ++i)
                if (db.show_all() != expected) throw runtime_error("Wrong scan result");
        } else {
            for (int id : ids) {
                auto result = db.find(key(id));
                if (result.size() != 1 || result[0] != id) throw runtime_error("Wrong lookup");
            }
        }
        times.push_back(chrono::duration<double, milli>(chrono::steady_clock::now() - start).count());
        if (trial && (hits != db.cache_hits() || reads != db.file_reads()))
            throw runtime_error("Inconsistent counters");
        hits = db.cache_hits();
        reads = db.file_reads();
        if (hits + reads != (mode == "scan" ? 9700u : 9600u))
            throw runtime_error("Block layout changed: check workload");
    }
    sort(times.begin(), times.end());
    cout << mode << ' ' << capacity << ' ' << hits << ' ' << reads << ' '
         << fixed << setprecision(2) << 100.0 * hits / (hits + reads) << ' ' << times[1] << '\n';
}
}  // namespace

int main() try {
    Workspace workspace;
    {
        Store db("bench");
        for (int i = 0; i < rows; ++i) db.insert(key(i), i);
    }
    vector<int> hot, random_ids;
    mt19937 rng(42);
    for (int i = 0; i < queries; ++i) {
        hot.push_back(255 * (i % 4) + 10);
        random_ids.push_back(255 * (rng() % 96) + 10);
    }
    cout << "workload capacity hits reads hit_pct median_ms\n";
    for (int capacity : {0, 8, 32, 128}) {
        benchmark("hot", capacity, hot);
        benchmark("random", capacity, random_ids);
        benchmark("scan", capacity, {});
    }
} catch (const exception& e) {
    cerr << e.what() << '\n';
    return 1;
}
