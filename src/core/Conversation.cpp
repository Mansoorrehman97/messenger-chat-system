#include <iostream>
#include "Conversation.h"

using namespace std;

namespace mcs {

string toLower(const string& s) {
    string r = s;
    for (char& c : r)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    return r;
}

bool containsIgnoreCase(const string& haystack, const string& lowerNeedle) {
    if (lowerNeedle.empty()) return true;
    return toLower(haystack).find(lowerNeedle) != string::npos;
}

Conversation::Conversation(const string& a, const string& b) {
    if (a < b) { a_ = a; b_ = b; } else { a_ = b; b_ = a; }
    key_ = a_ + "|" + b_;
}

string Conversation::makeKey(const string& a, const string& b) {
    return a < b ? a + "|" + b : b + "|" + a;
}

Node<MessagePtr>* Conversation::add(MessagePtr m) {
    if (!m) return nullptr;
    if (findNode(m->id())) return nullptr;
    return list_.insertSorted(move(m), [](const MessagePtr& x, const MessagePtr& y) {
        return x->id() < y->id();
    });
}

Node<MessagePtr>* Conversation::findNode(uint64_t id) const {
    // Recent messages are the ones edited/deleted most, so scan from the tail.
    return list_.findLast([id](const MessagePtr& m) { return m->id() == id; });
}

Message* Conversation::find(uint64_t id) const {
    Node<MessagePtr>* n = findNode(id);
    return n ? n->data.get() : nullptr;
}

MessagePtr Conversation::remove(uint64_t id) {
    Node<MessagePtr>* n = findNode(id);
    if (!n) return nullptr;
    return list_.removeNode(n);
}

int64_t Conversation::lastActivity() const {
    const Message* m = lastMessage();
    return m ? m->timestamp() : 0;
}

DynamicArray<const Message*> Conversation::search(const string& query, SearchField field,
                                                  AlgoStats* stats) const {
    DynamicArray<const Message*> hits;
    const string q = toLower(Message::trim(query));
    for (Node<MessagePtr>* n = list_.head(); n; n = n->next) {
        if (stats) ++stats->scanned;
        const Message& m = *n->data;
        bool match = field == SearchField::Keyword ? containsIgnoreCase(m.content(), q)
                                                   : containsIgnoreCase(m.sender(), q);
        if (match) hits.push(&m);
    }
    return hits;
}

} // namespace mcs
