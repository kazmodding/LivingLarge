// Living Large: inside namespace fx, after body.inc. Belly as a Shelf (0.48.0) was removed in 0.73.62 (the user: "Remove it"); its
// leftovers check (an earlier copy's thing still on the body, 0.73.25) went in 0.73.79: nothing has made one since, and a load never keeps
// one. What is left: hold.inc (people's places, npc.inc) and the reset of the doorway's turn when everything goes off.
#include "hold.inc"
void worldOver();  // (world.inc)
void shelfOver() {  // everything off, or unloading
    worldOver();
    g_twist[0] = g_twist[1] = 0, g_door = Door{}, cfit::g_torsoTurn.store(0.f), cfit::g_hipTurn.store(0.f), cfit::g_doorTuck.store(0.f), cfit::g_shelfR.store(0.f);
}
