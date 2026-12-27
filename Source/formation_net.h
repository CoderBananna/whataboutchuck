// Flight Deck formation sessions. GPL-2.0-or-later.
#pragma once
#include "formation.h"

namespace formation {
// Select the wire format before open(). Each duel datagram with a Mustang
// carries one complete snapshot. Repeated reads may return the same payload.
struct Payload {uint32_t word[24]{};};
void setDuel(bool on);
void sendDuel(const Payload& data);
bool readDuel(Payload& data);
// Single owner on the game thread. A host binds the given interface (empty
// for all interfaces). A pilot supplies the host's numeric IPv4 address.
bool open(bool host,const char* address,unsigned port,const char* room);
void close();
// Call in menus too, passing nullptr to keep the slot but hide the aircraft.
// Returns the number of other pilots written to peers. No local echo.
unsigned exchange(const Pose* local,Peer* peers,unsigned capacity);
const char* status();
unsigned localSlot(); // zero for the host, 1..31 for clients, 32 if unassigned
}
