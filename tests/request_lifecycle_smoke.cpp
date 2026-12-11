#include "../runtime_intelligence/request_lifecycle.hpp"
#include <cassert>
int main() { runtime_intelligence::RequestLifecycle l; l.submitted("r1", 100, "queued"); assert(l.outstanding(200, 50).size() == 1); l.progressed("r1", "processing", 150); l.completed("r1", 180); assert(l.outstanding(200, 50).empty()); return 0; }
