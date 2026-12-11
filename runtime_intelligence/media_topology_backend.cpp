// SPDX-License-Identifier: LGPL-2.1-or-later
#include "media_topology_backend.hpp"
namespace runtime_intelligence {
TopologyResult enumerate_entities(const IoctlFunction &call) {
 TopologyResult out; uint32_t previous=0; bool first=true;
 for (;;) { media_entity_desc entity{}; entity.id = first ? MEDIA_ENT_ID_FLAG_NEXT : previous | MEDIA_ENT_ID_FLAG_NEXT; int ret=call(MEDIA_IOC_ENUM_ENTITIES,&entity); if(ret<0 && errno==EINVAL){out.complete=true;return out;} if(ret<0){out.error=errno;return out;} if(!first && entity.id==previous){out.error=ELOOP;return out;} out.entities.push_back({entity.id,entity.pads,entity.links,entity.name}); previous=entity.id; first=false; }
}
}
