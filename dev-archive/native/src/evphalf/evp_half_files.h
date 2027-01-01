// evp_half_files.h -- the shared game half's small json and its file rules (a part of evp_half.h, split off move-only on
// 2027-01-01 to keep both files under the size budget; see evp_half.h for what the half is).
//
// The json is what the app writes and nothing more. The file rules are Village's: a file is read again only when its
// write time changes; one caught half-written is "not yet"; the state goes out through a side file.
#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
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

	// The state file written from a thread of its own (Half::UseFileThread): a write through a side file can take
	// milliseconds (the disk, a virus scanner), too long inside a game's frame (Silent Hill 2, 2027-01-01: 2.5 ms, four
	// times a second). Only the newest text waits; the thread sleeps until one is handed over. It lives as long as the
	// program: what it needs is shared, so a Half may go first.
	class LateWriter
	{
	public:
		void Hand(const fs::path& file, std::string text)
		{
			if (!box_) { box_ = std::make_shared<Box>(); std::thread(Run, box_).detach(); }
			{ std::lock_guard<std::mutex> g(box_->lock); box_->file = file; box_->text = std::move(text); box_->full = true; }
			box_->wake.notify_one();
		}

	private:
		struct Box { std::mutex lock; std::condition_variable wake; fs::path file; std::string text; bool full = false; };
		std::shared_ptr<Box> box_;
		static void Run(std::shared_ptr<Box> box)
		{
			for (;;)
			{
				fs::path file; std::string text;
				{
					std::unique_lock<std::mutex> g(box->lock);
					box->wake.wait(g, [&] { return box->full; });
					file = box->file; text = std::move(box->text); box->full = false;
				}
				WriteWhole(file, text);
			}
		}
	};

	// ---- the files, as the half sees them --------------------------------------------------------------------------------
	// Direct (the default): every question goes to the disk, from the caller's thread. With UseThread(true) a thread of
	// the half's own looks at every file the half has asked about, twenty times a second, and the half's questions are
	// answered from what that thread last saw: the game's frame never waits for the disk. (Silent Hill 2, 2027-01-01,
	// the half's own meter: reading the app's evp.json inside the frame took up to 1.5 ms, while the app was writing it.)
	// A file asked about for the first time is "not there" until the thread has looked (a twentieth of a second).
	class Files
	{
	public:
		void UseThread(bool on) { threaded_ = on; }
		bool Threaded() const { return threaded_; }
		double Age(const fs::path& file)			// < 0 = not there
		{
			if (!threaded_) return AgeSec(file);
			Entry e;
			if (!Peek(file, &e, false) || e.age < 0) return -1;
			return e.age + (NowSec() - e.at);
		}
		long long StampOf(const fs::path& file)
		{
			if (!threaded_) return Stamp(file);
			Entry e;
			return Peek(file, &e, false) ? e.stamp : 0;
		}
		bool Read(const fs::path& file, std::string* out)
		{
			if (!threaded_) return ReadAll(file, out);
			Entry e;
			if (!Peek(file, &e, true) || !e.hasText) return false;
			*out = std::move(e.text);
			return true;
		}
		// the text just read did not parse (caught half-written): read it again at the next look, whatever its write time
		void Again(const fs::path& file)
		{
			if (!threaded_ || !box_) return;
			std::lock_guard<std::mutex> g(box_->lock);
			auto it = box_->files.find(file.native());
			if (it != box_->files.end()) it->second.again = true;
		}

	private:
		struct Entry { long long stamp = 0; double age = -1, at = 0, asked = 0; std::string text; bool hasText = false, seen = false, again = false; };
		struct Box { std::mutex lock; std::map<fs::path::string_type, Entry> files; };
		bool threaded_ = false;
		std::shared_ptr<Box> box_;
		static double NowSec() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
		bool Peek(const fs::path& file, Entry* out, bool withText)
		{
			if (!box_) { box_ = std::make_shared<Box>(); std::thread(Run, box_).detach(); }
			std::lock_guard<std::mutex> g(box_->lock);
			Entry& e = box_->files[file.native()];
			e.asked = NowSec();
			if (!e.seen) return false;
			out->stamp = e.stamp; out->age = e.age; out->at = e.at; out->hasText = e.hasText;
			if (withText) out->text = e.text;
			return true;
		}
		static void Run(std::shared_ptr<Box> box)
		{
			const double kForgetSec = 30.0;		// a file nobody asked about for this long is no longer looked at
			struct Job { fs::path::string_type name; long long known; bool again; };
			for (;;)
			{
				std::vector<Job> jobs;
				{
					std::lock_guard<std::mutex> g(box->lock);
					const double now = NowSec();
					for (auto it = box->files.begin(); it != box->files.end();)
					{
						if (now - it->second.asked > kForgetSec) { it = box->files.erase(it); continue; }
						jobs.push_back({ it->first, it->second.seen ? it->second.stamp : -1, it->second.again });
						++it;
					}
				}
				for (const Job& j : jobs)
				{
					const fs::path file(j.name);
					const long long st = Stamp(file);
					const double age = AgeSec(file), at = NowSec();
					std::string text;
					bool read = false, tried = false;
					if (st != 0 && (st != j.known || j.again)) { tried = true; read = ReadAll(file, &text); }
					std::lock_guard<std::mutex> g(box->lock);
					auto it = box->files.find(j.name);
					if (it == box->files.end()) continue;
					Entry& e = it->second;
					e.age = age; e.at = at; e.seen = true;
					if (st == 0) { e.stamp = 0; e.hasText = false; e.text.clear(); e.again = false; }
					else if (tried && read) { e.stamp = st; e.text = std::move(text); e.hasText = true; e.again = false; }
					// tried and not read: held this instant; the old stamp stays, so the next look tries again
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
			}
		}
	};

	// A file read again only when its write time changes; a half-written read keeps what was read before.
	class Watched
	{
	public:
		// true = a new whole text was taken (root() changed)
		bool Look(const fs::path& file) { Files direct; return Look(direct, file); }
		bool Look(Files& files, const fs::path& file)
		{
			const long long st = files.StampOf(file);
			if (st == stamp_) return false;
			if (st == 0) { stamp_ = 0; const bool had = root_ != nullptr; root_.reset(); return had; }
			std::string text;
			if (!files.Read(file, &text)) return false;		// held this instant: looked at again at the next poll
			auto n = Parse(text);
			if (!n) { files.Again(file); return false; }		// half-written: not yet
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
