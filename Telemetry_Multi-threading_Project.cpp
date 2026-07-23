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
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(20, 100);
    int pkt_id = 1;
    while(!cfg->kill_switch.load()) {
        this_thread::sleep_for(chrono::milliseconds(400));
        Packet p;
        p.id = pkt_id++;
        p.temp = dist(gen);
        cout <<"got packet "<< p.id <<" temp is "<< p.temp << "\n";
        lock_guard<mutex> lk(m);
        buf.push_back(p);
        if(p.temp > cfg->max_temp.load()) {
            cout << "OVERHEAT DETECTED!!\n";
            cfg->kill_switch.store(true);
        }
        cv.notify_one();
    }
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