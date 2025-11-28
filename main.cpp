#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <chrono>
#include <random>
#include <string>
#include <iomanip>
#include "Dungeons.h"
#include <queue>
#include "Party.h"
#include <functional>

using namespace std;

// Synchronization
mutex mtx;
condition_variable cv;
condition_variable instanceAvailableCond;
bool shuttingdown = false;

// Shared Values
vector<shared_ptr<Dungeons>> dungeonList;
queue<shared_ptr<Party>> partyQueue;

// Random number generator
int randRange(int a, int b) {
    static random_device rd;
    static mt19937 gen(rd());
    uniform_int_distribution<> dist(a, b);
    return dist(gen);
}

// Utility: print current instance statuses
void printStatusLocked(const string& reason) {
    std::cout << "\n[STATUS] " << reason << "\n";
    for (auto& inst : dungeonList) {
        std::cout << "  Dungeon " << setw(2) << inst->getId() << " : "
            << (inst->getStatus() == ACTIVE ? "active" : "empty ")
            << " | served=" << setw(2) << inst->getServedCount()
            << " | total_time=" << setw(2) << inst->getTotalTime() << "s";
        if (inst->getStatus() == ACTIVE)
            std::cout << " | party " << inst->getPartyId() << " (" << inst->getPartyTime() << "s)";
        std::cout << "\n";
    }
    std::cout << endl;
}


void dungeonThread(shared_ptr<Dungeons> inst, condition_variable& cv, int& activeParties) {
    unique_lock<mutex> lock(mtx); //
    while (true) {
        // Wait until a party is assigned to this instance
        cv.wait(lock, [inst] { return inst->getHasParty() || shuttingdown; });

        if (shuttingdown) break; // Exit if program is terminating

        //Party currentParty = inst->party; // Already assigned from queue
        inst->setStatus(ACTIVE);
        activeParties++;

        printStatusLocked("Dungeon " + to_string(inst->getId()) + " starts party " + to_string(inst->getPartyId()));

        int ptime = inst->getPartyTime();
        lock.unlock();

        this_thread::sleep_for(chrono::seconds(ptime)); // simulate dungeon run

        lock.lock();
        inst->setServedCount(inst->getServedCount() + 1);
        inst->setLastPartyTime(ptime);
        inst->setTotalTime(inst->getTotalTime() + ptime) ;
        inst->setStatus(EMPTY);
        inst->setHasParty(false);
        activeParties--;

        printStatusLocked("Dungeon " + to_string(inst->getId()) + " finished party " + to_string(inst->getPartyId()));

        instanceAvailableCond.notify_all(); // notify matchmaker that this instance is free
    }
}

void matchmakerLoop(queue<shared_ptr<Party>>& partyQueue, int& activeParties, int& nInstances, vector<shared_ptr<Dungeons>>& instances, int& t1, int& t2) {
    while (true) {
        unique_lock<mutex> lock(mtx);

        if (partyQueue.empty() && activeParties == 0) break; // termination condition

        // Find an available instance
        int emptyIdx = -1;
        for (int i = 0; i < nInstances; ++i) {
            if (instances[i]->getStatus() == EMPTY && !instances[i]->getHasParty()) {
                emptyIdx = i;
                break;
            }
        }

        if (!partyQueue.empty() && emptyIdx >= 0) {
            // Assign next party from queue
            shared_ptr<Party> nextParty = partyQueue.front();
            partyQueue.pop();

            int time = randRange(t1, t2);

            auto& inst = instances[emptyIdx];
            inst->setHasParty(true);
            inst->setPartyId(nextParty->getId());
            inst->setStatus(ACTIVE);
            inst->setPartyTime(time);

            cout << "[MATCHMAKER] Assigned party " << nextParty->getId()
                << " to dungeon " << inst->getId()
                << " for " << time << "s\n";

            cv.notify_all(); // wake up the dungeon thread
        }
        else {
            // Wait until an instance becomes available
            instanceAvailableCond.wait(lock);
        }
    }
}

void create_parties(unsigned int& tanks, unsigned int& healers, unsigned int& dps, queue<shared_ptr<Party>>& partyQueue) {
    unsigned int partyId = 1;
    while (tanks > 0 && healers > 0 && dps >= 3) {
        partyQueue.push(make_shared<Party>(partyId++, 1, 1, 1, 1, 1)); // Create a new party
        tanks--;
        healers--;
        dps -= 3;
    }

    std::cout << "Created " << static_cast<unsigned int>(partyQueue.size()) << " parties." << endl << endl;
}

int main() {
    int dungeons = 0;
    unsigned int tanks = 0, healers = 0, dps = 0;
    int t1 = 1, t2 = 1;
    int activeParties = 0;
    int nextPartyId = 1;
    //bool shuttingDown = false;

    vector<thread> dungeonThreads;



    ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    do {
        std::cout << "=== LFG Dungeon Queue Simulation (C++) ===\n";
        std::cout << "Enter number of dungeon instances (n): ";
        std::cin >> dungeons;
        std::cout << "Enter number of tanks (t): ";
        std::cin >> tanks;
        std::cout << "Enter number of healers (h): ";
        std::cin >> healers;
        std::cout << "Enter number of DPS (d): ";
        std::cin >> dps;
        std::cout << "Enter minimum clear time (t1): ";
        std::cin >> t1;
        std::cout << "Enter maximum clear time (t2 <= 15): ";
        std::cin >> t2;
    } while (dungeons <= 0 || t2 < t1 || t2 > 15);

  

    //instances.resize(nInstances);
    //for (int i = 0; i < nInstances; ++i)
    //    instances[i].id = i + 1;

    for (int i = 0; i < dungeons; i++) {
        shared_ptr<Dungeons> d = make_shared<Dungeons>(i);
        dungeonList.emplace_back(d);
    }

    // Create parties 
    create_parties(tanks, healers, dps, partyQueue);

    // Create dungeons instances
    {
        lock_guard<mutex> lock(mtx);
        for (auto& inst : dungeonList) {
            dungeonThreads.emplace_back(dungeonThread, inst, std::ref(cv), std::ref(activeParties));
        }
        printStatusLocked("Initial states");
    }

    // Matchmaker (main thread)
    matchmakerLoop(partyQueue, activeParties, dungeons, dungeonList, t1, t2);
    this_thread::sleep_for(chrono::seconds(2)); // The matchmaker loop might end faster than the threads can finish their runs, so add a buffer

    // Signal shutdown
    {
        lock_guard<mutex> lock(mtx);
        shuttingdown = true;
        cv.notify_all();
    }

    for (auto& t : dungeonThreads)
        t.join();

    std::cout << "\n==== FINAL SUMMARY ====\n";
    int totalParties = 0, totalTime = 0;
    for (auto& inst : dungeonList) {
        std::cout << "Instance " << setw(2) << inst->getId()
            << " served " << setw(2) << inst->getServedCount()
            << " parties | total time: " << setw(3) << inst->getTotalTime() << "s\n";
        totalParties += inst->getServedCount();
        totalTime += inst->getTotalTime();
    }

    std::cout << "Total parties served: " << totalParties << "\n";
    std::cout << "Grand total time: " << totalTime << "s\n";
    std::cout << "Players left: Tanks=" << tanks
        << " Healers=" << healers
        << " DPS=" << dps << "\n";
    std::cout << "========================\n";
}