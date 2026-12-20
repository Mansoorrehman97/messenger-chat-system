// User.h
#pragma once

#include <iostream>
#include <string>

using namespace std;

namespace mcs {

class User {
public:
    User() = default;
    User(string id, string displayName, string salt = {}, string passwordHash = {})
        : id_(move(id)), displayName_(move(displayName)),
          salt_(move(salt)), passwordHash_(move(passwordHash)) {}

    const string& id() const { return id_; }
    const string& displayName() const { return displayName_; }
    const string& salt() const { return salt_; }
    const string& passwordHash() const { return passwordHash_; }
    bool online() const { return online_; }

    void setDisplayName(const string& n) { displayName_ = n; }
    void setCredentials(const string& salt, const string& hash) { salt_ = salt; passwordHash_ = hash; }
    void setOnline(bool on) { online_ = on; }

    // Prototype IDs look like USER101: "USER" followed by 3 digits.
    static bool isValidId(const string& id) {
        if (id.size() != 7 || id.compare(0, 4, "USER") != 0) return false;
        for (size_t i = 4; i < 7; ++i)
            if (id[i] < '0' || id[i] > '9') return false;
        return true;
    }

    string initials() const {
        // "Ali Khan" -> "AK", "USER101" -> "01"
        string out;
        bool take = true;
        for (char c : displayName_) {
            if (c == ' ') { take = true; continue; }
            if (take && out.size() < 2) { out += static_cast<char>(c >= 'a' && c <= 'z' ? c - 32 : c); }
            take = false;
        }
        return out.empty() ? id_.substr(id_.size() - 2) : out;
    }

private:
    string id_;
    string displayName_;
    string salt_;
    string passwordHash_;
    bool online_ = false;
};

} // namespace mcs
