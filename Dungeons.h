#pragma once
#include <condition_variable>

enum Status { ACTIVE, EMPTY };

class Dungeons {
public:
    Dungeons(int id);

    // Getters
    int getId() const { return id; }
    Status getStatus() const { return dungeonStatus; }
    int getServedCount() const { return servedCount; }
    int getLastPartyTime() const { return lastPartyTime; }
    int getTotalTime() const { return totalTime; }
    bool getHasParty() const { return hasParty; }
    int getPartyId() const { return partyId; }
    int getPartyTime() const { return partyTime; }

    void setStatus(Status newStatus) { dungeonStatus = newStatus; }
    void setServedCount(int count) { servedCount = count; }
    void setLastPartyTime(int time) { lastPartyTime = time; }
    void setTotalTime(int time) { totalTime = time; }
    void setHasParty(bool value) { hasParty = value; }
    void setPartyTime(int time) { partyTime = time; }
    void setPartyId(int id) { partyId = id; }
private:
    int id;
    Status dungeonStatus = Status{ EMPTY };
    int servedCount = 0;
    int lastPartyTime = 0;
    int totalTime = 0;
    bool hasParty = false;
    int partyId = 0;
    int partyTime = 0;
};