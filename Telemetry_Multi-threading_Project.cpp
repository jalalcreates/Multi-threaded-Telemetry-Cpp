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

        cout << "got packet " << p.id << " temp is " << p.temp << "\n";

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
    while(true) {
        unique_lock<mutex> lk(m);
        cv.wait(lk, [&](){
            return buf.size() >= 5 || cfg->kill_switch.load();
        });
        if(cfg->kill_switch.load()) {
            cout << "shutting down analyzer, left in buf: " << buf.size() << endl;
            break;
        }
        int sum = 0;
        for(auto& p : buf) {
            sum += p.temp;
        }
        cout << "batch avg: " << (double)sum / buf.size() << endl;
        buf.clear();
    }
}

int main() {
    cout << "starting telemetry sim..." << endl;
    auto cfg = make_shared<Config>();

    thread t1(ingest_loop, cfg);
    thread t2(analyze_loop, cfg);

    this_thread::sleep_for(chrono::milliseconds(3500));
    cout << "changing max temp to 60" << endl;
    cfg->max_temp.store(60);

    this_thread::sleep_for(chrono::milliseconds(1000));
    cout << "forcing stop" << endl;
    cfg->kill_switch.store(true);
    cv.notify_one();

    t1.join();
    t2.join();
    
    cout << "done." << endl;
    return 0;
}