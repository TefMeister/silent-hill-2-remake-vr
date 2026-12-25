#pragma once
#include "common.h"

#include <utility>
#include <vector>

// Places our package (profile, paks), puts the settings that must be vanilla back to vanilla, and can take it
// all out again. Every file it adds, replaces or moves is written to the install record first, and every file it
// replaces or moves is copied to a backup, so uninstall puts the PC back exactly as it was.
bool install_all(const Places& pl);    // safe to run every launch: copies only what changed
bool reset_vanilla(const Places& pl);  // the player's own button changes -> backed up, removed
bool uninstall_all(const Places& pl);
void print_status(const Places& pl);
// A small setting file of ours in the profile (2026-12-18, the weaker-PC setting): written, and put in the install
// record first so uninstall takes it out again; a file already there that is not ours is backed up first.
bool write_setting_file(const Places& pl, const fs::path& dest, const std::wstring& text);
// 2026-12-25 (SH2-076): files from outside our package {from, to}, recorded and backed up like our own; one or more
// folders or files taken out again on their own, with whatever stood there before put back.
bool place_files(const Places& pl, const std::vector<std::pair<fs::path, fs::path>>& files);
bool take_out_under(const Places& pl, const std::vector<fs::path>& what);
bool placed_by_us(const Places& pl, const fs::path& dest);   // a file we added or replaced, or a folder we made
