#include "Party.h"

Party::Party(unsigned int id,
    unsigned int tank,
    unsigned int healer,
    unsigned int dps,
    unsigned int dps2,
    unsigned int dps3)
    : id(id),
    tank(tank),
    healer(healer),
    dps(dps) {
}

unsigned int Party::getId() const {
    return id;
}

//unsigned int Party::getTime() const {
//    return time)
//}