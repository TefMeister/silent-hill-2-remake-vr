// evp_half_files.h -- the shared game half's small json and its file rules (a part of evp_half.h, split off move-only on
// 2027-01-01 to keep both files under the size budget; see evp_half.h for what the half is).
//
// The json is what the app writes and nothing more. The file rules are Village's: a file is read again only when its
// write time changes; one caught half-written is "not yet"; the state goes out through a side file.
#pragma once

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace evph
{
	const size_t kFileMax = 4u * 1024u * 1024u;

	// ---- a very small json: what the app writes, nothing more ------------------------------------------------------------
	struct Node
	{
		enum Kind { Null, Bool, Num, Str, Obj, List } kind = Null;
		bool b = false;
		double num = 0;
		std::string str;
		std::map<std::string, std::unique_ptr<Node>> kids;
		std::vector<std::unique_ptr<Node>> list;
		const Node* Kid(const std::string& k) const { auto it = kids.find(k); return it == kids.end() ? nullptr : it->second.get(); }
		bool Yes(const char* k) const { const Node* n = Kid(k); return n && n->kind == Bool && n->b; }
		double Number(const char* k, double or_) const { const Node* n = Kid(k); return n && n->kind == Num ? n->num : or_; }
		std::string Text(const char* k) const { const Node* n = Kid(k); return n && n->kind == Str ? n->str : std::string(); }
	};

	class Reader
	{
	public:
		explicit Reader(const std::string& t) : s(t) {}
		bool ok = true;
		std::unique_ptr<Node> Value(int depth = 0)
		{
			auto n = std::make_unique<Node>();
			Space();
			if (at >= s.size() || depth > 16) { ok = false; return n; }
			const char c = s[at];
			if (c == '{')
			{
				n->kind = Node::Obj; at++; Space();
				if (at < s.size() && s[at] == '}') { at++; return n; }
				while (ok)
				{
					Space();
					std::string key;
					if (!Text(&key)) { ok = false; break; }
					Space();
					if (at >= s.size() || s[at] != ':') { ok = false; break; }
					at++;
					n->kids[key] = Value(depth + 1);
					Space();
					if (at < s.size() && s[at] == ',') { at++; continue; }
					if (at < s.size() && s[at] == '}') { at++; break; }
					ok = false;
				}
			}
			else if (c == '[')
			{
				n->kind = Node::List; at++; Space();
				if (at < s.size() && s[at] == ']') { at++; return n; }
				while (ok)
				{
					n->list.push_back(Value(depth + 1));
					Space();
					if (at < s.size() && s[at] == ',') { at++; continue; }
					if (at < s.size() && s[at] == ']') { at++; break; }
					ok = false;
				}
			}
			else if (c == '"') { if (Text(&n->str)) n->kind = Node::Str; else ok = false; }
			else
			{
				const size_t from = at;
				while (at < s.size() && s[at] != ',' && s[at] != '}' && s[at] != ']' && s[at] != ' ' && s[at] != '\n' && s[at] != '\r' && s[at] != '\t') at++;
				const std::string word = s.substr(from, at - from);
				char* end = nullptr;
				const double v = std::strtod(word.c_str(), &end);
				if (!word.empty() && end != word.c_str() && *end == 0) { n->kind = Node::Num; n->num = v; }
				else if (word == "true" || word == "false") { n->kind = Node::Bool; n->b = word == "true"; }
				else if (word != "null") ok = false;
			}
			return n;
		}
		bool AtEnd() { Space(); return at >= s.size(); }

	private:
		const std::string& s;
		size_t at = 0;
		void Space() { while (at < s.size() && (s[at] == ' ' || s[at] == '\n' || s[at] == '\r' || s[at] == '\t')) at++; }
		bool Text(std::string* out)
		{
			if (at >= s.size() || s[at] != '"') return false;
			at++;
			while (at < s.size() && s[at] != '"')
			{
				if (s[at] == '\\' && at + 1 < s.size()) at++;
				*out += s[at++];
			}
			if (at >= s.size()) return false;
			at++;
			return true;
		}
	};

	// The whole text as one object, or null: a file caught half-written is "not yet", never "empty" (Village's rule).
	inline std::unique_ptr<Node> Parse(const std::string& text)
	{
		Reader r(text);
		auto n = r.Value();
		if (!r.ok || n->kind != Node::Obj || !r.AtEnd()) return nullptr;
		return n;
	}

	inline bool Numbers(const Node* n, int want, double* out)
	{
		if (n == nullptr || n->kind != Node::List || (int)n->list.size() < want) return false;
		for (int i = 0; i < want; ++i) { if (n->list[i]->kind != Node::Num) return false; out[i] = n->list[i]->num; }
		return true;
	}

	inline std::string Escaped(const std::string& s)
	{
		std::string o;
		for (unsigned char c : s)
		{
			if (c == '"' || c == '\\') { o += '\\'; o += (char)c; }
			else if (c < 0x20) o += ' ';
			else o += (char)c;
		}
		return o;
	}

	// A stable number for a weapon's name, for a game that has no number of its own (never 0).
	inline unsigned GunNumber(const std::string& name)
	{
		if (name.empty()) return 0;
		unsigned h = 2166136261u;
		for (unsigned char c : name) { h ^= (unsigned)((c >= 'A' && c <= 'Z') ? c + 32 : c); h *= 16777619u; }
		h &= 0x7fffffffu;
		return h ? h : 1;
	}

	// ---- files -----------------------------------------------------------------------------------------------------------
	namespace fs = std::filesystem;
	// A path from UTF-8 text and back, the same in C++17 and C++20 (a plugin built as C++20 has char8_t: u8path is
	// deprecated there and u8string() is another type).
	inline fs::path PathOf(const std::string& utf8)
	{
#if defined(__cpp_char8_t)
		return fs::path(std::u8string(utf8.begin(), utf8.end()));
#else
		return fs::u8path(utf8);
#endif
	}
	inline std::string Utf8(const fs::path& p)
	{
		const auto s = p.u8string();
		return std::string(s.begin(), s.end());
	}
	inline double AgeSec(const fs::path& file)		// < 0 = not there
	{
		std::error_code ec;
		const auto when = fs::last_write_time(file, ec);
		if (ec) return -1;
		const double a = std::chrono::duration<double>(fs::file_time_type::clock::now() - when).count();
		return a < 0 ? 0 : a;
	}
	inline long long Stamp(const fs::path& file)
	{
		std::error_code ec;
		const auto when = fs::last_write_time(file, ec);
		return ec ? 0 : (long long)when.time_since_epoch().count();
	}
	inline bool ReadAll(const fs::path& file, std::string* out)
	{
		std::ifstream f(file, std::ios::binary);
		if (!f) return false;
		std::stringstream ss;
		ss << f.rdbuf();
		*out = ss.str();
		return out->size() <= kFileMax;
	}
	inline bool WriteWhole(const fs::path& file, const std::string& text)	// through a side file, so the app never reads half
	{
		fs::path side = file;
		side += ".game.tmp";
		{
			std::ofstream f(side, std::ios::binary | std::ios::trunc);
			if (!f) return false;
			f << text;
		}
		std::error_code ec;
		fs::rename(side, file, ec);
		return !ec;
	}

	// A file read again only when its write time changes; a half-written read keeps what was read before.
	class Watched
	{
	public:
		// true = a new whole text was taken (root() changed)
		bool Look(const fs::path& file)
		{
			const long long st = Stamp(file);
			if (st == stamp_) return false;
			if (st == 0) { stamp_ = 0; const bool had = root_ != nullptr; root_.reset(); return had; }
			std::string text;
			if (!ReadAll(file, &text)) return false;		// held this instant: looked at again at the next poll
			auto n = Parse(text);
			if (!n) return false;							// half-written: not yet
			stamp_ = st;
			root_ = std::move(n);
			reads_++;
			return true;
		}
		const Node* root() const { return root_.get(); }
		int reads() const { return reads_; }

	private:
		long long stamp_ = -1;
		std::unique_ptr<Node> root_;
		int reads_ = 0;
	};
}
