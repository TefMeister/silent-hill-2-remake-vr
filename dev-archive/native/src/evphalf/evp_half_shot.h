// evp_half_shot.h -- a shot's clock, the recoil kick read on it, FIRE held on a frame (the Timings tab), for a game whose
// mod draws the gun in the hand itself and so has no firing clip of the game's to hold.
//
// LIFTED, not rewritten, from The Darkness's port (the-darkness-vr dev-archive/port-project/src/vr_shot_clock_logic.*,
// 2026-12-28, DRK-039, run on the pretend headset there); only the json reader and the names changed. Its tests came
// with it (evp_half_shot_test.cpp). A game with a firing clip of its own (Village) does not use this file: it takes
// the app's words through Game::Fire and holds its clip.
//
// A frame is 1/60 s after the shot left, up to ShotLength() frames.
// THE FILE is Village's kick.json: {"default": {"keys": [[frame, back_cm, up_cm, muzzle_up_deg], ...]}, "3046": {...}};
// a gun with keys of its own uses them whole, else "default", else the built-in; straight lines from key to key; past the
// last key the gun is back.
// THE WORDS (evp.json): "fire" + "fire_seq" (a new number = armed for the next shot), "fire_frame" (the frame to hold),
// "fire_slow" (percent; 0 = hold). Said back: idle / armed / held / slow.
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "evp_half_files.h"

namespace evph
{
	constexpr float kShotFps = 60.0f;
	constexpr float kShotFramesMin = 20.0f;		// a shot's length when its keys end sooner
	constexpr float kShotFramesAfter = 2.0f;	// the app's slider stops two frames before the end: the last key stays in reach
	constexpr float kKickBackMax = 15.0f, kKickUpMax = 10.0f, kKickPitchMax = 45.0f;	// cm, cm, degrees: the app's own ends
	constexpr float kKickCarryFrames = 2.0f;	// a shot fired while the last one's kick still shows: that rest fades over this many

	struct KickKey { float frame, back, up, pitch; };		// cm back, cm up, degrees muzzle up
	struct Kick { float back = 0.0f, up = 0.0f, pitch = 0.0f; };
	using KickKeys = std::vector<KickKey>;
	using KickGuns = std::map<std::string, KickKeys>;		// "default", "<gun number>"

	inline const KickKeys& KickBuiltIn()		// Village's built-in: out in two frames, back by frame ten
	{
		static const KickKeys k = { { 0, 0, 0, 0 }, { 2, 2.5f, 0.6f, 7.0f }, { 10, 0, 0, 0 } };
		return k;
	}

	// kick.json's root, already read, into the guns' keys
	inline void KickFrom(const Node& root, KickGuns* out)
	{
		KickGuns fresh;
		for (const auto& kv : root.kids)
		{
			const Node* keys = kv.second->Kid("keys");
			if (keys == nullptr || keys->kind != Node::List) continue;
			KickKeys list;
			for (const auto& k : keys->list)
			{
				double v[4];
				if (!Numbers(k.get(), 4, v)) continue;
				bool ok = true;
				for (int i = 0; i < 4; ++i) ok = ok && std::isfinite(v[i]);
				if (!ok) continue;
				list.push_back({ std::max(0.0f, (float)v[0]), std::clamp((float)v[1], -kKickBackMax, kKickBackMax), std::clamp((float)v[2], -kKickUpMax, kKickUpMax),
					std::clamp((float)v[3], -kKickPitchMax, kKickPitchMax) });
			}
			std::stable_sort(list.begin(), list.end(), [](const KickKey& a, const KickKey& b) { return a.frame < b.frame; });
			if (!list.empty()) fresh[kv.first] = std::move(list);
		}
		*out = std::move(fresh);
	}
	// false = not a whole object (half-written): keep the last good one
	inline bool ParseKick(const std::string& text, KickGuns* out)
	{
		auto root = Parse(text);
		if (!root) return false;
		KickFrom(*root, out);
		return true;
	}

	inline const KickKeys& KickKeysFor(const KickGuns& guns, unsigned gun)
	{
		auto it = guns.find(std::to_string(gun));
		if (it != guns.end()) return it->second;
		it = guns.find("default");
		if (it != guns.end()) return it->second;
		return KickBuiltIn();
	}

	inline Kick KickAt(const KickKeys& keys, float frame)
	{
		if (keys.empty() || frame < keys.front().frame) return {};
		if (frame == keys.front().frame) return { keys.front().back, keys.front().up, keys.front().pitch };
		for (size_t i = 1; i < keys.size(); ++i)
		{
			if (frame > keys[i].frame) continue;
			const KickKey& a = keys[i - 1];
			const KickKey& b = keys[i];
			const float t = b.frame > a.frame ? (frame - a.frame) / (b.frame - a.frame) : 1.0f;
			return { a.back + (b.back - a.back) * t, a.up + (b.up - a.up) * t, a.pitch + (b.pitch - a.pitch) * t };
		}
		return {};								// past the last key: the gun is back
	}

	// frames; slide_frames = the gun's own slide is home by then
	inline float ShotLength(const KickKeys& keys, float slide_frames = 0.0f)
	{
		return std::max(kShotFramesMin, std::max(keys.empty() ? 0.0f : keys.back().frame, slide_frames) + kShotFramesAfter);
	}

	enum ShotState : int { kShotIdle = 0, kShotArmed, kShotHeld, kShotSlow };
	inline const char* ShotStateName(int s) { return s == kShotArmed ? "armed" : s == kShotHeld ? "held" : s == kShotSlow ? "slow" : "idle"; }

	// whole = the whole game is slowed for PLAY SLOW, and now_s with it: the clock itself keeps its pace then
	struct ShotSaid { bool fire = false; double seq = 0.0; float frame = 0.0f, slow = 0.0f; bool whole = false; };
	struct ShotNow
	{
		int state = kShotIdle;
		bool in_shot = false;		// a shot's frames run or are held
		float frame = 0.0f, frames = 0.0f;
		Kick kick;
	};

	class ShotClock
	{
	public:
		// the app's words, every poll (the app gone = ShotSaid{})
		void Say(const ShotSaid& s, double now_s)
		{
			const bool again = s.fire && (!said_.fire || s.seq != said_.seq);
			if (held_ && (!s.fire || again))		// LET GO (or FIRE again): the shot runs out from the frame it stood on
			{
				held_ = false;
				rate_ = 1.0f;
				t0_ = now_s - (double)(last_frame_ / kShotFps);
				carry_ = {};
			}
			if (again) armed_ = true;
			if (!s.fire)
			{
				armed_ = false;
				if (slow_)							// the slow run goes on at full speed from where it is
				{
					slow_ = false;
					rate_ = 1.0f;
					t0_ = now_s - (double)(last_frame_ / kShotFps);
				}
			}
			said_ = s;
		}

		// a shot of the player's left the gun
		void Shot(double now_s, unsigned gun)
		{
			if (gun == 0u || (in_shot_ && gun == gun_ && (held_ || slow_))) return;		// the shot looked at stays; more rounds do not restart it
			carry_ = in_shot_ && gun == gun_ ? last_ : Kick{};
			in_shot_ = true;
			gun_ = gun;
			t0_ = now_s;
			last_frame_ = 0.0f;
			rate_ = 1.0f;
			held_ = slow_ = false;
			if (armed_)
			{
				armed_ = false;
				if (said_.slow > 0.0f && said_.slow < 100.0f)
				{
					slow_ = true;
					rate_ = said_.whole ? 1.0f : said_.slow * 0.01f;
				}
				else
				{
					held_ = true;
					carry_ = {};
				}
			}
		}

		// once a frame; gun = the one in the gun hand (0 = none)
		ShotNow Step(double now_s, unsigned gun, const KickKeys& keys, float slide_frames = 0.0f)
		{
			ShotNow n;
			n.frames = ShotLength(keys, slide_frames);
			if (in_shot_ && gun != gun_) in_shot_ = held_ = slow_ = false;		// put away or swapped: the shot is over, a hold too
			if (in_shot_)
			{
				float frame = held_ ? std::clamp(said_.frame, 0.0f, n.frames) : (float)((now_s - t0_) * kShotFps * rate_);
				if (frame < 0.0f) frame = 0.0f;
				if (!held_ && frame >= n.frames)
				{
					in_shot_ = slow_ = false;
				}
				else
				{
					n.in_shot = true;
					n.frame = last_frame_ = frame;
					n.kick = KickAt(keys, frame);
					const float rest = held_ ? 0.0f : std::max(0.0f, 1.0f - frame / kKickCarryFrames);
					n.kick.back += carry_.back * rest;
					n.kick.up += carry_.up * rest;
					n.kick.pitch += carry_.pitch * rest;
				}
			}
			if (!in_shot_) carry_ = {};
			last_ = n.kick;
			n.state = held_ ? kShotHeld : slow_ ? kShotSlow : armed_ ? kShotArmed : kShotIdle;
			return n;
		}

	private:
		ShotSaid said_;
		bool armed_ = false, held_ = false, slow_ = false, in_shot_ = false;
		double t0_ = 0.0;
		float rate_ = 1.0f, last_frame_ = 0.0f;
		unsigned gun_ = 0;
		Kick carry_, last_;
	};
}
