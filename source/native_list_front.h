// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Reordering of an MSVC std::list<T*> owned by the engine (node layout
// {next, prev, value}; the list object stores the head sentinel pointer).
// Used only to move elements that are about to be destroyed to the front, so
// the engine's linear find-from-front stops at once (see native_physics.cpp,
// frontNativeShapeTrees). The walk starts at the back (recent elements),
// is bounded, never changes the element count, and stops at a broken link;
// unmatched or unvisited elements keep their place.
namespace bvr {
struct NativeListNode {NativeListNode* next;NativeListNode* prev;void* value;};
// `targets` is consumed (matched entries are removed). Returns nodes moved.
inline unsigned frontNativeListNodes(NativeListNode* head,void** targets,unsigned count,unsigned limit) {
    if(!head||!targets||!count)return 0;
    unsigned moved=0,visited=0;NativeListNode* node=head->prev;
    while(node&&node!=head&&count&&visited++<limit) {
        NativeListNode* prev=node->prev;
        if(!prev||prev->next!=node||!node->next||node->next->prev!=node)break;
        unsigned hit=count;
        for(unsigned i=0;i<count;++i)if(targets[i]==node->value){hit=i;break;}
        if(hit<count) {
            targets[hit]=targets[--count];
            prev->next=node->next;node->next->prev=prev;
            node->next=head->next;node->prev=head;head->next->prev=node;head->next=node;
            ++moved;
        }
        node=prev;
    }
    return moved;
}
}
