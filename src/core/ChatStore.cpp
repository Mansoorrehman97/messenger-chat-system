#include <iostream>
#include "ChatStore.h"

using namespace std;

namespace mcs {

Conversation* ChatStore::find(const string& a, const string& b) const {
    const string key = Conversation::makeKey(a, b);
    long i = linearSearch(convs_, [&](Conversation* c) { return c->key() == key; });
    return i < 0 ? nullptr : convs_[static_cast<size_t>(i)];
}

Conversation& ChatStore::getOrCreate(const string& a, const string& b) {
    if (Conversation* c = find(a, b)) return *c;
    Conversation* c = new Conversation(a, b);
    convs_.push(c);
    return *c;
}

Message* ChatStore::findMessage(uint64_t id, Conversation** where) const {
    for (Conversation* c : convs_) {
        if (Message* m = c->find(id)) {
            if (where) *where = c;
            return m;
        }
    }
    return nullptr;
}

bool ChatStore::addMessage(MessagePtr m) {
    if (!m) return false;
    noteId(m->id());
    Conversation& c = getOrCreate(m->sender(), m->recipient());
    return c.add(move(m)) != nullptr;
}

MessagePtr ChatStore::removeMessage(uint64_t id) {
    Conversation* c = nullptr;
    if (!findMessage(id, &c)) return nullptr;
    return c->remove(id);
}

DynamicArray<Conversation*> ChatStore::conversationsFor(const string& user) const {
    DynamicArray<Conversation*> out;
    for (Conversation* c : convs_)
        if (c->includes(user)) out.push(c);
    return out;
}

size_t ChatStore::totalMessages() const {
    size_t n = 0;
    for (Conversation* c : convs_) n += c->size();
    return n;
}

AlgoStats ChatStore::sortConversations(DynamicArray<Conversation*>& arr, ConversationSort by,
                                       const string& me) {
    switch (by) {
    case ConversationSort::LatestActivity:
        // Newest first; ties broken by name so the order is stable and predictable.
        return mergeSort(arr, [&](Conversation* x, Conversation* y) {
            if (x->lastActivity() != y->lastActivity()) return x->lastActivity() > y->lastActivity();
            return x->other(me) < y->other(me);
        });
    case ConversationSort::Name:
        return mergeSort(arr, [&](Conversation* x, Conversation* y) { return x->other(me) < y->other(me); });
    case ConversationSort::MessageCount:
        return mergeSort(arr, [&](Conversation* x, Conversation* y) {
            if (x->size() != y->size()) return x->size() > y->size();
            return x->other(me) < y->other(me);
        });
    }
    return {};
}

DynamicArray<SearchHit> ChatStore::searchAll(const string& user, const string& query,
                                             SearchField field, AlgoStats* stats) const {
    DynamicArray<SearchHit> out;
    for (Conversation* c : convs_) {
        if (!c->includes(user)) continue;
        DynamicArray<const Message*> hits = c->search(query, field, stats);
        for (const Message* m : hits) out.push({m, c});
    }
    return out;
}

void ChatStore::clear() {
    for (Conversation* c : convs_) delete c;
    convs_.clear();
    nextId_ = 1;
}

} // namespace mcs
