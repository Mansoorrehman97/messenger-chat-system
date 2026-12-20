#include <iostream>
#include "Message.h"

#include <chrono>
#include <ctime>

using namespace std;

namespace mcs {

Message::Message(uint64_t id, string sender, string recipient,
                 string content, int64_t timestampMs)
    : id_(id), sender_(move(sender)), recipient_(move(recipient)),
      content_(move(content)), timestamp_(timestampMs) {}

string Message::trim(const string& s) {
    const char* ws = " \t\r\n\f\v";
    size_t b = s.find_first_not_of(ws);
    if (b == string::npos) return {};
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

bool Message::validateContent(const string& text, string* error) {
    if (trim(text).empty()) {
        if (error) *error = "Message cannot be empty.";
        return false;
    }
    if (text.size() > kMaxLength) {
        if (error) *error = "Message is too long (max " + to_string(kMaxLength) + " characters).";
        return false;
    }
    return true;
}

bool Message::setContent(const string& text, int64_t editTimeMs, string* error) {
    if (!editable()) {
        if (error) *error = "This message cannot be edited.";
        return false;
    }
    if (!validateContent(text, error)) return false;
    content_ = text;
    editedAt_ = editTimeMs;
    return true;
}

string Message::timeLabel() const { return formatTime(timestamp_); }

string TextMessage::display() const {
    string s = "[" + timeLabel() + "] " + sender() + ": " + content();
    if (isEdited()) s += "  (edited)";
    return s;
}

unique_ptr<Message> TextMessage::clone() const {
    return make_unique<TextMessage>(*this);
}

string SystemMessage::display() const {
    return "-- " + content() + " (" + timeLabel() + ") --";
}

unique_ptr<Message> SystemMessage::clone() const {
    return make_unique<SystemMessage>(*this);
}

MessagePtr makeMessage(MessageKind kind, uint64_t id, const string& sender,
                       const string& recipient, const string& content,
                       int64_t timestampMs) {
    if (kind == MessageKind::System)
        return make_unique<SystemMessage>(id, sender, recipient, content, timestampMs);
    return make_unique<TextMessage>(id, sender, recipient, content, timestampMs);
}

int64_t nowMs() {
    using namespace chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

string formatTime(int64_t ms, const char* fmt) {
    time_t t = static_cast<time_t>(ms / 1000);
    tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[64];
    strftime(buf, sizeof buf, fmt, &tmv);
    return buf;
}

} // namespace mcs
