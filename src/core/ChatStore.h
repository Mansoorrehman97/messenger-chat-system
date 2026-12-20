// ChatStore.h
// Owns every Conversation. Used by the server (authoritative copy) and by each
// client (local mirror + offline cache).
#pragma once

#include <iostream>
#include "Conversation.h"
#include "DynamicArray.h"

#include <string>

using namespace std;

namespace mcs {

enum class ConversationSort { LatestActivity, Name, MessageCount };

struct SearchHit {
    const Message* message = nullptr;
    const Conversation* conversation = nullptr;
};

class ChatStore {
public:
    ChatStore() = default;
    ~ChatStore() { clear(); }
    ChatStore(const ChatStore&) = delete;
    ChatStore& operator=(const ChatStore&) = delete;

    Conversation* find(const string& a, const string& b) const;
    Conversation& getOrCreate(const string& a, const string& b);

    // Look a message up anywhere (linear over conversations, then over nodes).
    Message* findMessage(uint64_t id, Conversation** where = nullptr) const;

    // Adds into the right conversation. Returns false on a duplicate ID.
    bool addMessage(MessagePtr m);
    MessagePtr removeMessage(uint64_t id);

    uint64_t allocateId() { return nextId_++; }
    void noteId(uint64_t id) { if (id >= nextId_) nextId_ = id + 1; }
    uint64_t nextId() const { return nextId_; }

    size_t conversationCount() const { return convs_.size(); }
    Conversation* conversationAt(size_t i) const { return convs_[i]; }
    DynamicArray<Conversation*> conversationsFor(const string& user) const;
    size_t totalMessages() const;

    // Merge sort over an array of conversation pointers.
    static AlgoStats sortConversations(DynamicArray<Conversation*>& arr, ConversationSort by,
                                       const string& me);

    // Linear search across every conversation the user takes part in.
    DynamicArray<SearchHit> searchAll(const string& user, const string& query,
                                      SearchField field, AlgoStats* stats = nullptr) const;

    void clear();

private:
    DynamicArray<Conversation*> convs_;
    uint64_t nextId_ = 1;
};

} // namespace mcs
