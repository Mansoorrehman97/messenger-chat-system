#include <iostream>
#include "FileHandler.h"

#include <fstream>
#include <system_error>

using namespace std;

namespace fs = filesystem;

namespace mcs {

namespace {
const char* kStoreHeader = "MCS-STORE 1";
const char* kUsersHeader = "MCS-USERS 1";

bool parseU64(const string& s, uint64_t& out) {
    if (s.empty()) return false;
    uint64_t v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        v = v * 10 + static_cast<uint64_t>(c - '0');
    }
    out = v;
    return true;
}

bool parseI64(const string& s, int64_t& out) {
    uint64_t v = 0;
    if (!parseU64(s, v)) return false;
    out = static_cast<int64_t>(v);
    return true;
}

void stripCR(string& line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
}
} // namespace

string FileHandler::escape(const string& s) {
    string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '\t': out += "\\t"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        default: out += c;
        }
    }
    return out;
}

string FileHandler::unescape(const string& s) {
    string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            switch (n) {
            case 't': out += '\t'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            default: out += n;
            }
        } else {
            out += s[i];
        }
    }
    return out;
}

DynamicArray<string> FileHandler::splitTabs(const string& line) {
    DynamicArray<string> parts;
    string cur;
    for (char c : line) {
        if (c == '\t') { parts.push(cur); cur.clear(); }
        else cur += c;
    }
    parts.push(cur);
    return parts;
}

string FileHandler::metaValue(const DynamicArray<KeyValue>& meta, const string& key) {
    long i = linearSearch(meta, [&](const KeyValue& kv) { return kv.key == key; });
    return i < 0 ? string() : meta[static_cast<size_t>(i)].value;
}

bool FileHandler::commit(const fs::path& tmp, const fs::path& path, string* error) {
    error_code ec;
    fs::rename(tmp, path, ec);
    if (ec) {
        // Some filesystems refuse to rename over an existing file.
        fs::remove(path, ec);
        fs::rename(tmp, path, ec);
    }
    if (ec) {
        if (error) *error = "Could not replace " + path.string() + ": " + ec.message();
        return false;
    }
    return true;
}

bool FileHandler::saveStore(const fs::path& path, const ChatStore& store,
                            const DynamicArray<KeyValue>& meta, string* error) {
    error_code ec;
    if (path.has_parent_path()) fs::create_directories(path.parent_path(), ec);
    fs::path tmp = path;
    tmp += ".tmp";
    {
        ofstream out(tmp, ios::binary | ios::trunc);
        if (!out) {
            if (error) *error = "Cannot open " + tmp.string() + " for writing.";
            return false;
        }
        out << kStoreHeader << '\n';
        for (const KeyValue& kv : meta)
            out << "K\t" << escape(kv.key) << '\t' << escape(kv.value) << '\n';
        for (size_t i = 0; i < store.conversationCount(); ++i) {
            store.conversationAt(i)->messages().forEach([&](const MessagePtr& m) {
                out << "M\t" << m->id() << '\t' << static_cast<int>(m->kind()) << '\t'
                    << escape(m->sender()) << '\t' << escape(m->recipient()) << '\t'
                    << m->timestamp() << '\t' << m->editedAt() << '\t'
                    << static_cast<int>(m->status()) << '\t' << escape(m->content()) << '\n';
            });
        }
        out.flush();
        if (!out) {
            if (error) *error = "Write failed for " + tmp.string() + ".";
            return false;
        }
    }
    return commit(tmp, path, error);
}

bool FileHandler::loadStore(const fs::path& path, ChatStore& store, DynamicArray<KeyValue>* meta,
                            LoadReport* report, string* error) {
    LoadReport rep;
    ifstream in(path, ios::binary);
    if (!in) {
        if (error) *error = "File not found: " + path.string();
        if (report) *report = rep;
        return false;
    }
    string line;
    if (!getline(in, line)) {
        if (error) *error = "Empty file.";
        return false;
    }
    stripCR(line);
    if (line != kStoreHeader) {
        if (error) *error = "Unrecognised file format (expected '" + string(kStoreHeader) + "').";
        return false;
    }
    while (getline(in, line)) {
        stripCR(line);
        if (line.empty()) continue;
        DynamicArray<string> f = splitTabs(line);
        if (f[0] == "K" && f.size() == 3) {
            if (meta) meta->push({unescape(f[1]), unescape(f[2])});
            continue;
        }
        if (f[0] != "M" || f.size() != 9) { ++rep.skipped; continue; }
        uint64_t id = 0, kind = 0, status = 0;
        int64_t ts = 0, edited = 0;
        if (!parseU64(f[1], id) || id == 0 || !parseU64(f[2], kind) || kind > 1 ||
            !parseI64(f[5], ts) || !parseI64(f[6], edited) || !parseU64(f[7], status) || status > 2) {
            ++rep.skipped;
            continue;
        }
        string sender = unescape(f[3]), recipient = unescape(f[4]), content = unescape(f[8]);
        if (sender.empty() || recipient.empty() || sender == recipient) { ++rep.skipped; continue; }
        MessagePtr m = makeMessage(static_cast<MessageKind>(kind), id, sender, recipient, content, ts);
        m->setEditedAt(edited);
        m->forceStatus(static_cast<DeliveryStatus>(status));
        if (store.addMessage(move(m))) ++rep.loaded;
        else ++rep.skipped;  // duplicate id
    }
    if (report) *report = rep;
    return true;
}

bool FileHandler::saveUsers(const fs::path& path, const DynamicArray<User>& users, string* error) {
    error_code ec;
    if (path.has_parent_path()) fs::create_directories(path.parent_path(), ec);
    fs::path tmp = path;
    tmp += ".tmp";
    {
        ofstream out(tmp, ios::binary | ios::trunc);
        if (!out) {
            if (error) *error = "Cannot open " + tmp.string() + " for writing.";
            return false;
        }
        out << kUsersHeader << '\n';
        for (const User& u : users)
            out << "U\t" << escape(u.id()) << '\t' << escape(u.displayName()) << '\t'
                << escape(u.salt()) << '\t' << escape(u.passwordHash()) << '\n';
        if (!out) {
            if (error) *error = "Write failed for " + tmp.string() + ".";
            return false;
        }
    }
    return commit(tmp, path, error);
}

bool FileHandler::loadUsers(const fs::path& path, DynamicArray<User>& users, string* error) {
    ifstream in(path, ios::binary);
    if (!in) {
        if (error) *error = "File not found: " + path.string();
        return false;
    }
    string line;
    if (!getline(in, line)) return false;
    stripCR(line);
    if (line != kUsersHeader) {
        if (error) *error = "Unrecognised users file format.";
        return false;
    }
    while (getline(in, line)) {
        stripCR(line);
        DynamicArray<string> f = splitTabs(line);
        if (f.size() != 5 || f[0] != "U") continue;
        string id = unescape(f[1]);
        if (!User::isValidId(id)) continue;
        users.push(User(id, unescape(f[2]), unescape(f[3]), unescape(f[4])));
    }
    return true;
}

bool FileHandler::exportConversation(const fs::path& path, const Conversation& conv,
                                     const string& me, string* error) {
    ofstream out(path, ios::binary | ios::trunc);
    if (!out) {
        if (error) *error = "Cannot open " + path.string() + " for writing.";
        return false;
    }
    out << "Messenger Chat System - conversation transcript\r\n";
    out << "Between: " << me << " and " << conv.other(me) << "\r\n";
    out << "Exported: " << formatTime(nowMs(), "%Y-%m-%d %H:%M:%S") << "\r\n";
    out << "Messages: " << conv.size() << "\r\n";
    out << "------------------------------------------------------------\r\n";
    string lastDay;
    conv.messages().forEach([&](const MessagePtr& m) {
        string day = formatTime(m->timestamp(), "%A, %d %B %Y");
        if (day != lastDay) {
            out << "\r\n== " << day << " ==\r\n";
            lastDay = day;
        }
        out << m->display() << "\r\n";   // polymorphic call
    });
    if (!out) {
        if (error) *error = "Write failed.";
        return false;
    }
    return true;
}

} // namespace mcs
