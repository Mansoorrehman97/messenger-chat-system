// Conversation.h
// One chat between two users. Its history lives in a DoublyLinkedList kept in
// message-ID order (IDs are assigned by the server, so ID order = send order).
#pragma once

#include <iostream>
#include "DoublyLinkedList.h"
#include "DynamicArray.h"
#include "Message.h"

#include <string>

using namespace std;

namespace mcs {

enum class SearchField { Keyword, Sender };

class Conversation {
public:
    Conversation(const string& a, const string& b);

    static string makeKey(const string& a, const string& b);

    const string& key() const { return key_; }
    const string& userA() const { return a_; }
    const string& userB() const { return b_; }
    bool includes(const string& u) const { return u == a_ || u == b_; }
    const string& other(const string& me) const { return me == a_ ? b_ : a_; }

    // Insert keeping ID order. Returns nullptr if the ID already exists (duplicate).
    Node<MessagePtr>* add(MessagePtr m);
    Node<MessagePtr>* findNode(uint64_t id) const;
    Message* find(uint64_t id) const;
    MessagePtr remove(uint64_t id);

    const DoublyLinkedList<MessagePtr>& messages() const { return list_; }
    size_t size() const { return list_.size(); }
    size_t lastScan() const { return list_.lastScanCount(); }

    const Message* lastMessage() const { return list_.tail() ? list_.tail()->data.get() : nullptr; }
    int64_t lastActivity() const;

    // Linear search by traversing the list head -> tail.
    DynamicArray<const Message*> search(const string& query, SearchField field,
                                        AlgoStats* stats = nullptr) const;

    int unread = 0;  // client side only

private:
    string a_, b_, key_;
    DoublyLinkedList<MessagePtr> list_;
};

string toLower(const string& s);
bool containsIgnoreCase(const string& haystack, const string& lowerNeedle);

} // namespace mcs
