// Message.h
// Abstract Message base class and its concrete kinds.
// OOP in one place: encapsulation (private data + validated setters),
// inheritance (TextMessage / SystemMessage derive from Message),
// polymorphism (virtual display/type/clone) and abstraction (pure virtuals).
#pragma once

#include <iostream>
#include <cstdint>
#include <memory>
#include <string>

using namespace std;

namespace mcs {

enum class MessageKind : int { Text = 0, System = 1 };

// Delivery lifecycle shown as ticks in the GUI.
enum class DeliveryStatus : int { Sent = 0, Delivered = 1, Read = 2 };

class Message {
public:
    static constexpr size_t kMaxLength = 2000;

    Message(uint64_t id, string sender, string recipient,
            string content, int64_t timestampMs);
    virtual ~Message() = default;

    // ---- polymorphic interface ----
    virtual MessageKind kind() const = 0;
    virtual string display() const = 0;           // one-line rendering
    virtual unique_ptr<Message> clone() const = 0; // deep copy (used by undo)
    virtual bool editable() const { return true; }

    // ---- read access ----
    uint64_t id() const { return id_; }
    const string& sender() const { return sender_; }
    const string& recipient() const { return recipient_; }
    const string& content() const { return content_; }
    int64_t timestamp() const { return timestamp_; }
    int64_t editedAt() const { return editedAt_; }
    bool isEdited() const { return editedAt_ != 0; }
    DeliveryStatus status() const { return status_; }
    bool isOwnedBy(const string& userId) const { return sender_ == userId; }
    bool involves(const string& userId) const { return sender_ == userId || recipient_ == userId; }

    // ---- controlled mutation ----
    // Returns false (and leaves the message untouched) if the text is invalid.
    bool setContent(const string& text, int64_t editTimeMs, string* error = nullptr);
    void setStatus(DeliveryStatus s) { if (static_cast<int>(s) > static_cast<int>(status_)) status_ = s; }
    void forceStatus(DeliveryStatus s) { status_ = s; }
    void setEditedAt(int64_t t) { editedAt_ = t; }
    void setId(uint64_t id) { id_ = id; }

    // Shared validation: non-blank and not longer than kMaxLength bytes.
    static bool validateContent(const string& text, string* error = nullptr);
    static string trim(const string& s);

protected:
    string timeLabel() const;

private:
    uint64_t id_;
    string sender_;
    string recipient_;
    string content_;
    int64_t timestamp_;
    int64_t editedAt_ = 0;
    DeliveryStatus status_ = DeliveryStatus::Sent;
};

class TextMessage final : public Message {
public:
    using Message::Message;
    MessageKind kind() const override { return MessageKind::Text; }
    string display() const override;
    unique_ptr<Message> clone() const override;
};

// Notices such as "conversation exported"; not editable by anyone.
class SystemMessage final : public Message {
public:
    using Message::Message;
    MessageKind kind() const override { return MessageKind::System; }
    string display() const override;
    unique_ptr<Message> clone() const override;
    bool editable() const override { return false; }
};

using MessagePtr = unique_ptr<Message>;

// Factory used by file loading and networking.
MessagePtr makeMessage(MessageKind kind, uint64_t id, const string& sender,
                       const string& recipient, const string& content,
                       int64_t timestampMs);

int64_t nowMs();
string formatTime(int64_t ms, const char* fmt = "%H:%M");

} // namespace mcs
