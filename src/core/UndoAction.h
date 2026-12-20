// UndoAction.h
// One record on the undo stack: enough information to reverse the action.
#pragma once

#include <iostream>
#include "Message.h"

#include <cstdint>
#include <memory>
#include <string>

using namespace std;

namespace mcs {

enum class UndoType { Send, Edit, Delete };

struct UndoAction {
    UndoType type = UndoType::Send;
    uint64_t messageId = 0;
    string peer;                         // the other user in the conversation
    string previousContent;              // Edit: text before the edit
    int64_t previousEditedAt = 0;        // Edit: old "edited" marker
    shared_ptr<const Message> snapshot;  // Delete: full copy to restore

    string typeName() const {
        switch (type) {
        case UndoType::Send: return "SEND";
        case UndoType::Edit: return "EDIT";
        case UndoType::Delete: return "DELETE";
        }
        return "?";
    }

    // Human-readable line for the DSA inspector.
    string describe() const {
        string s = typeName() + "  #" + to_string(messageId) + "  (" + peer + ")";
        auto clip = [](const string& t) { return t.size() > 28 ? t.substr(0, 25) + "..." : t; };
        if (type == UndoType::Edit) s += "  was: \"" + clip(previousContent) + "\"";
        if (type == UndoType::Delete && snapshot) s += "  \"" + clip(snapshot->content()) + "\"";
        return s;
    }

    string inverseName() const {
        switch (type) {
        case UndoType::Send: return "retract the sent message";
        case UndoType::Edit: return "restore the previous text";
        case UndoType::Delete: return "restore the deleted message";
        }
        return {};
    }
};

} // namespace mcs
