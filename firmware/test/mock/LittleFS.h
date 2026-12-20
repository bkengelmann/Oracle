#pragma once
#include "Arduino.h"
class File { FILE *f = nullptr; public: File(FILE *x = nullptr) : f(x) {} operator bool() const { return f; }
  size_t size() { long p = ftell(f); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, p, SEEK_SET); return n; }
  size_t read(uint8_t *b, size_t n) { return fread(b, 1, n, f); } void close() { fclose(f); } };
struct LittleFSMock { bool begin(bool) { return true; }
  File open(const char *p, const char *) { std::string path = std::string(getenv("ORACLE_DATA")) + p; return File(fopen(path.c_str(), "rb")); } };
extern LittleFSMock LittleFS;
