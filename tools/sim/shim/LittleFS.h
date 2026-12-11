// FATbox-Simulator: Dateisystem-Attrappe im RAM für LittleFS-Tests
#pragma once
#include <map>
#include <string>

#include "Arduino.h"

namespace fs {
class File {
 public:
  File() = default;
  File(std::map<std::string, std::string>* store, std::string path, bool writable)
      : store_(store), path_(std::move(path)), valid_(true), writable_(writable) {
    if (store_ && !writable_) {
      auto it = store_->find(path_);
      if (it == store_->end()) valid_ = false;
    } else if (store_ && writable_) {
      (*store_)[path_] = "";
    }
  }
  explicit operator bool() const { return valid_; }
  String readString() {
    if (!valid_ || !store_) return String();
    auto it = store_->find(path_);
    return it == store_->end() ? String() : String(it->second);
  }
  size_t print(const String& s) {
    if (!valid_ || !writable_ || !store_) return 0;
    (*store_)[path_] += s.c_str();
    return s.length();
  }
  void close() { valid_ = false; }

 private:
  std::map<std::string, std::string>* store_ = nullptr;
  std::string path_;
  bool valid_ = false;
  bool writable_ = false;
};
}  // namespace fs

struct SimLittleFS {
  std::map<std::string, std::string> files;
  bool begin(bool = false) { return true; }
  fs::File open(const char* path, const char* mode) {
    if (!path || !mode) return fs::File();
    return fs::File(&files, path, mode[0] == 'w');
  }
  bool remove(const char* path) { return path && files.erase(path) > 0; }
  bool exists(const char* path) const { return path && files.count(path) > 0; }
};
extern SimLittleFS LittleFS;
