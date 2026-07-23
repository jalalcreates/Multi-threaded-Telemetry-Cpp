#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <atomic>
#include <memory>
#include <condition_variable>
#include <chrono>
#include <random>

using namespace std;

struct Packet {
    int id;
    int temp;
};

struct Config {
    atomic<int> max_temp{80};
    atomic<bool> kill_switch{false};
};

mutex m;
condition_variable cv;
vector<Packet> buf;

void ingest_loop(shared_ptr<Config> cfg) {
}

void analyze_loop(shared_ptr<Config> cfg) {
}

int main() {
    auto cfg = make_shared<Config>();
    thread t1(ingest_loop, cfg);
    thread t2(analyze_loop, cfg);
    t1.join();
    t2.join();
    return 0;
}