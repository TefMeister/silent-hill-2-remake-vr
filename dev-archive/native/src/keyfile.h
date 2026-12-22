// keyfile.h -- a switch file in the UEVR profile read and rewritten one key at a time (keyfile_text.h does the text;
// this is the file around it). Safe from any thread: it touches only the file. 2026-12-22, SH2-105.
#pragma once

#include <string>

#include "keyfile_text.h"

namespace sh2vr::keyfile {

std::wstring profile_path(const wchar_t* name);   // <appdata>\UnrealVRMod\SHProto-Win64-Shipping\<name>
bool exists(const wchar_t* name);
// The key's numbers (a missing file or key leaves out[] as the caller filled it).
keyfile_text::Found read(const wchar_t* name, const char* key, double* out, int n);
// The whole file again with this key's line set, through a temporary file, so its reader never sees half a line.
bool write(const wchar_t* name, const char* key, const double* v, int n, bool off);

} // namespace sh2vr::keyfile
