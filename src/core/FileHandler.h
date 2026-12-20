// FileHandler.h
// Plain C++ file handling (fstream). Data files are tab-separated text so they
// can be opened and inspected in any editor.
//
//   MCS-STORE 1                         <- header + format version
//   K <tab> key <tab> value             <- metadata (e.g. cached login hash)
//   M <tab> id <tab> kind <tab> sender <tab> recipient <tab> ts <tab> editedAt <tab> status <tab> content
//
//   MCS-USERS 1
//   U <tab> id <tab> displayName <tab> salt <tab> hash
//
// Tabs, newlines and backslashes inside values are escaped as \t \n \\ .
#pragma once

#include <iostream>
#include "ChatStore.h"
#include "DynamicArray.h"
#include "User.h"

#include <filesystem>
#include <string>

using namespace std;

namespace mcs {

struct KeyValue {
    string key;
    string value;
};

struct LoadReport {
    size_t loaded = 0;
    size_t skipped = 0;  // malformed lines that were ignored
};

class FileHandler {
public:
    // Writes to "<path>.tmp" first and then renames, so a crash mid-write
    // never leaves a half-written history file behind.
    static bool saveStore(const filesystem::path& path, const ChatStore& store,
                          const DynamicArray<KeyValue>& meta, string* error = nullptr);
    static bool loadStore(const filesystem::path& path, ChatStore& store,
                          DynamicArray<KeyValue>* meta, LoadReport* report = nullptr,
                          string* error = nullptr);

    static bool saveUsers(const filesystem::path& path, const DynamicArray<User>& users,
                          string* error = nullptr);
    static bool loadUsers(const filesystem::path& path, DynamicArray<User>& users,
                          string* error = nullptr);

    // Human-readable transcript ("Save Chat" button).
    static bool exportConversation(const filesystem::path& path, const Conversation& conv,
                                   const string& me, string* error = nullptr);

    static string escape(const string& s);
    static string unescape(const string& s);
    static DynamicArray<string> splitTabs(const string& line);
    static string metaValue(const DynamicArray<KeyValue>& meta, const string& key);

private:
    static bool commit(const filesystem::path& tmp, const filesystem::path& path,
                       string* error);
};

} // namespace mcs
