// evp_half.h -- the game's half of Enhanced VR Presence, ONE copy for every game (2027-01-01, HR-055).
//
// Until now each game wrote this half again (Village's plugin, The Darkness's port, Silent Hill 2's plugin, Fallout's
// add-on, the Ashes engine). The same code five times: the folder, the freshness rule, the small json, zones.json,
// tracks.json, the pose files' names, the state file. This header is that part, once. A game takes it in UNCHANGED and
// fills in one short list (struct Game below): where the head, the hands, the gun and its parts are, and how a hand,
// a part and a finger are placed. docs/SHARED-HALF.md is the design; docs/PORTING.md has every file's format.
//
// Plain C++17, no engine types, no Windows types: it builds into a plugin, a port and an engine we build ourselves.
// One caller: Half::Tick(seconds) from ONE thread, EVERY FRAME (the game's frame, or a thread of the game part's own
// that runs as often; then the game's answers must be safe to ask from that thread). The files are looked at twenty
// times a second; the hands, the fingers and the kick are worked out at every call.
// A hand the half places (Game::HoldHand) is given in the GUN's axes: the game lays it on the gun every frame.
//
// Axes, the same everywhere in this file: metres; the ROOM is +Y up; a gun's own axes are +x = to the gun's LEFT,
// y = up, z = forward (the app's meaning, measured in Village 2026-11-08). A turn is x y z w.
#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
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

#include "evp_half_files.h"
#include "evp_half_shapes.h"
#include "evp_half_shot.h"

namespace evph
{
	// ---- the settings table --------------------------------------------------------------------------------------------
	const double kPollSec = 0.05;		// how often the app's files are looked at
	const double kAwayPollSec = 1.0;	// ... while the app is NOT there (a play session: the saved zones, moves and poses still count, a second late is soon enough)
	const double kStateSec = 0.25;		// how often evp_state.json is written
	const double kStaleSec = 2.0;		// an evp.json older than this = the app is gone: everything is given back
	const double kOpenStaleSec = 3.0;	// zones_open.json older than this = no row open
	const double kEaseSec = 0.12;		// a finger pose blends in over this (Village's time)
	const int kSteps = 60;				// a move's frames
	const char* const kFree = "free";				// the spot of a hand on the gun's side that is in no zone (a zone of its own)
	const char* const kEmptyHand = "empty hand";	// the spot of a hand with no gun out
	const char* const kNoGun = "no gun";
	const char* const kTriggerPulled = "trigger pulled";

	// ---- places ----------------------------------------------------------------------------------------------------------
	struct Pose
	{
		bool ok = false;
		Vec3 p;
		double q[4] = { 0, 0, 0, 1 };
	};
	inline Vec3 Turned(const double q[4], const Vec3& v)
	{
		const double x = q[0], y = q[1], z = q[2], w = q[3];
		const double tx = 2 * (y * v.z - z * v.y), ty = 2 * (z * v.x - x * v.z), tz = 2 * (x * v.y - y * v.x);
		return { v.x + w * tx + (y * tz - z * ty), v.y + w * ty + (z * tx - x * tz), v.z + w * tz + (x * ty - y * tx) };
	}
	inline Vec3 TurnedBack(const double q[4], const Vec3& v) { const double c[4] = { -q[0], -q[1], -q[2], q[3] }; return Turned(c, v); }
	// a point in a pose's own axes, out into the pose's space; and back in
	inline Vec3 Out(const Pose& of, const Vec3& local) { return of.p + Turned(of.q, local); }
	inline Vec3 In(const Pose& of, const Vec3& world) { return TurnedBack(of.q, world - of.p); }

	// ---- what a game says about the gun in hand ---------------------------------------------------------------------------
	enum Side { Left = 0, Right = 1 };

	// One row of the app's Grip zones tab. The game gives the built-in numbers; zones.json lays the app's over them.
	struct ZoneDef
	{
		std::string row;			// the row's key: "grip", "part", "well", "mag", "slide-left" ... (zones.json's key, Village's words)
		std::string spot;			// the hand's spot word there, for the pose files ("front grip", "slide", "magazine" ...)
		std::string label;			// the row's name in the window ("" = the spot word)
		std::string part;			// "" = it rides the gun; else the moving part it rides (the game's own name for it)
		Vec3 at;					// its middle, in the gun's axes (or the part's, see Game::Part), metres
		double r = 0.10;			// its size
		std::string move;			// "" = the hand only holds there; else the move the row has ("slide-rack", "mag-pull" ...)
		std::string moveTitle;		// the band's title for it
		int side = Left;			// the hand that goes there
	};

	// Where the app has a hand: handed to the game, which swaps the hand's SOURCE with it (PORTING.md item 12).
	struct Hold
	{
		std::string row, spot;
		Vec3 inGun;					// the hand's place in the gun's axes
		double turnDeg[3] = { 0, 0, 0 };	// a move's turn at this frame, about the gun's x y z
		Pose room;					// the same place in the room (ok = the gun's room pose was known)
		bool grip = false;			// the app's grip button for that hand
		double depth = 1;			// 0 at the zone's edge .. 1 at its middle (the grip animation zone's "how far along")
	};

	// What the app says about a shot (the Timings tab).
	struct FireSay { bool fire = false; double seq = 0, frame = 0, slow = 0; };

	// The tabs a game part can answer. A game names what it has; the state file's "tabs" is made from it.
	enum Cap : unsigned
	{
		CapZones = 1, CapPoses = 2, CapWeapon = 4, CapHolsters = 8, CapTimings = 16, CapFreeze = 32, CapBody = 64, CapCollision = 128, CapGame = 256, CapSpheres = 512,
	};

	// ---- THE SHORT LIST A GAME FILLS IN ---------------------------------------------------------------------------------
	// Everything has a "does nothing" default, so a new game starts with the first four and grows a tab at a time.
	struct Game
	{
		virtual ~Game() {}
		// who
		virtual const char* Id() const = 0;						// "the-darkness", "hard-reset-redux"
		virtual const char* Engine() const { return ""; }
		virtual unsigned Caps() const = 0;						// Cap bits: the tabs answered

		// WHERE things are, in the room
		virtual bool Head(Pose* kept, Pose* real) = 0;			// kept = the head the game uses; real = as the headset says (they differ while flying)
		virtual bool Gun(unsigned* number, std::string* name, Pose* room) = 0;	// false or number 0 = no gun out; room in the gun's axes as above
		virtual bool Hand(int side, Pose* room) = 0;			// the CONTROLLER's place (not the drawn hand: the half works that out)
		virtual void Zones(std::vector<ZoneDef>* out) {}		// the rows of the gun in hand, built-in numbers
		virtual bool Part(const std::string& part, Pose* inGun, double* pulled) { return false; }	// a moving part now: its place in the gun's axes, 0..1 pulled
		virtual bool Docked(int side, std::string* row) { return false; }	// the game's own "this hand is on that row" (else the half decides by the zones)
		virtual double Trigger(int side) { return 0; }			// 0..1
		virtual bool GripHeld(int side) { return false; }		// that hand's grip button (for the half's own dock, Half::UseDock)

		// HOW things are placed
		virtual void Fly(bool on) {}							// the head must not walk the body while on
		virtual void HoldHand(int side, const Hold* hold) {}	// null = the hand back to its controller
		virtual void PullPart(const std::string& part, bool on, double pulled) {}	// the app pulls a part (0..1); off = the game's own again
		virtual bool Fingers(int side, double out[45]) { return false; }	// as drawn: Index 1-3, Middle, Ring, Pinky, Thumb; the game's own local angles
		virtual void SetFingers(int side, const double* a45, const bool* has15) {}	// null = the game's own fingers again
		virtual void ShowZone(const ZoneDef* zone, const Shape* shape, const Pose* gunRoom) {}	// the open row's shape to draw; null = none
		virtual void NudgeHand(int side, const Hold* shift) {}	// a hand coming onto a row: its drawn hand SHIFTED by shift->inGun and turnDeg from where the controller has it; null = no shift
		virtual void Aim(const double* seven) {}				// the Weapon tab: pitch yaw roll (degrees), x y z (cm, z forward), size (percent); null = none
		virtual void Fire(const FireSay& say) {}				// the app's FIRE words, for a game that holds its own firing clip
		virtual void KickNow(const ShotNow& now) {}			// the half's own shot clock (Half::UseShotClock): the kick to lay on the gun this frame
		virtual std::string MoreState() { return ""; }			// extra keys for the state file, ready as json ("key":value, ...,)
		virtual void Log(const std::string& line) {}
	};

}

#include "evp_half_read.h"

namespace evph
{
	// ---- the half itself -------------------------------------------------------------------------------------------------
	// What a hand is doing on the gun this frame.
	enum HandKind { kHandFree = 0, kHandReady, kHandDocked, kHandApp, kHandAppNear };
	struct HandNow
	{
		int kind = kHandFree;
		int row = -1;				// the row it is on / coming onto
		std::string move;			// the move its place and fingers are read on ("" = none)
		double frame = 0;			// that move's frame
		double depth = 0;			// coming onto a row: 0 at the edge .. 1 at the middle
		bool byGame = false;		// docked by the game's own hand code: the half places nothing
	};

	class Half
	{
	public:
		explicit Half(Game& game) : g_(game) {}

		// The folder both sides write (made if it is not there). Call once.
		void SetFolder(const std::string& utf8)
		{
			std::error_code ec;
			dir_ = PathOf(utf8);
			fs::create_directories(dir_, ec);
		}
		// Tell the app this game exists (app/Games.cs): one small file in %LOCALAPPDATA%\EnhancedVRPresence\games, so the window
		// lists the game and finds its folder with nothing written into the app for it. name = as the window shows it;
		// program = the game's program without ".exe". Call once, after SetFolder. False = could not be written.
		bool Announce(const std::string& name, const std::string& program, long pid)
		{
			if (dir_.empty()) return false;
			fs::path games;
			if (const char* named = std::getenv("EVP_GAMES_DIR")) games = PathOf(named);		// a test names its own
			else if (const char* local = std::getenv("LOCALAPPDATA")) games = PathOf(local) / "EnhancedVRPresence" / "games";
			else return false;
			std::error_code ec;
			fs::create_directories(games, ec);
			const std::string folder = Utf8(fs::absolute(dir_, ec));
			const std::string text = "{\"id\":\"" + Escaped(g_.Id()) + "\",\"name\":\"" + Escaped(name) + "\",\"exe\":\"" + Escaped(program) + "\",\"pid\":" + std::to_string(pid) +
				",\"folder\":\"" + Escaped(folder) + "\"}\n";
			return WriteWhole(games / (SafeName(g_.Id()) + ".json"), text);
		}
		// zones.json's key for a row, when a game's differs from the row's own (Village: "part" -> "slide")
		void SetFileKey(const std::string& row, const std::string& key) { fileKeys_[row] = key; }
		// The half's own dock, for a game that has none: a hand inside a row's grip zone with its grip button held
		// (Game::GripHeld) is ON that row and is held there (Game::HoldHand) until the button is let go.
		void UseDock(bool on) { useDock_ = on; }
		// The half's own shot clock (evp_half_shot.h), for a game with no firing clip of its own: call Shot() when a shot
		// leaves; the kick comes back through Game::KickNow every frame of it. whole = PLAY SLOW slows the whole game.
		void UseShotClock(bool on, bool wholeGameSlowed = false) { useClock_ = on; clockWhole_ = wholeGameSlowed; }
		void Shot(double now) { if (useClock_) clock_.Shot(now, gun_); }
		// Every file read and the state file written from threads of the half's own, never inside the game's frame (a game
		// whose frame is tight). Call once, before the first Tick.
		void UseFileThread(bool on) { lateWrites_ = on; files_.UseThread(on); }
		void SetSlideFrames(float frames) { slideFrames_ = frames; }		// the gun in hand's own slide is home after this many frames

		bool AppHere() const { return here_; }
		bool Fly() const { return fly_; }
		int StateWrites() const { return writes_; }
		const std::vector<ZoneNow>& Zones() const { return zones_; }
		const std::string& Spot(int side) const { return spot_[side]; }
		const std::string& PoseTaken(int side) const { return poseName_[side]; }
		const HandNow& Hand(int side) const { return now_[side]; }

		// EVERY FRAME (or every few milliseconds from a thread of the game part's own), with a clock in seconds.
		// The files are looked at every kPollSec; the hands, the fingers and the kick are worked out at every call, so a
		// hand coming onto a part moves with the frame rate and never in steps.
		void Tick(double now)
		{
			if (dir_.empty()) return;
			const bool look = now - lastPoll_ >= (here_ || files_.Threaded() ? kPollSec : kAwayPollSec);		// on its own thread a look costs the frame nothing
			Mark(-1);
			if (look)
			{
				lastPoll_ = now;
				ReadSay(now);
			}
			Mark(0);
			ReadGun();
			Mark(1);
			if (look)
			{
				const bool zonesNew = zonesFile_.Look(files_, dir_ / "zones.json");
				if (zonesNew || gunChanged_) { MergeZones(); ReadAim(); }
				if (tracksFile_.Look(files_, dir_ / "tracks.json") || gunChanged_) keysBy_.clear();
				if (kickFile_.Look(files_, dir_ / "kick.json")) { kickGuns_.clear(); if (kickFile_.root()) KickFrom(*kickFile_.root(), &kickGuns_); }
				if (gunChanged_) poses_.clear(); else RefreshPoses();
				ReadOpen();
			}
			else if (gunChanged_) { MergeZones(); ReadAim(); keysBy_.clear(); poses_.clear(); }
			Mark(2);
			StepShot(now);
			PlaceHands();
			Mark(3);
			PickPoses(now);
			EaseFingers(now);
			Mark(4);
			gunChanged_ = false;
			if (look && here_ && now - lastState_ >= kStateSec)
			{
				lastState_ = now;
				if (lateWrites_) { writer_.Hand(dir_ / "evp_state.json", StateJson()); writes_++; }
				else if (WriteWhole(dir_ / "evp_state.json", StateJson())) writes_++;
			}
			Mark(5);
		}
		// The half's own cost meter: the longest each part of a Tick took since the last call, milliseconds, then forgotten:
		// the app's words, the game's places, the files, the hands, the fingers, the state file. Off (all zero) until first asked.
		static const char* CostName(int i) { static const char* const n[6] = { "words", "places", "files", "hands", "fingers", "state" }; return n[i]; }
		void CostMax(double out[6]) { meter_ = true; for (int i = 0; i < 6; ++i) { out[i] = costMax_[i] * 1000.0; costMax_[i] = 0; } }

		// The whole state file's text (public for the tests).
		std::string StateJson()
		{
			std::string out = "{\"game\":\"" + Escaped(g_.Id()) + "\",\"engine\":\"" + Escaped(g_.Engine()) + "\",\"half\":2,\"tabs\":[" + Tabs() + "],";
			char s[640];
			const HandNow& app = now_[appSide_];
			const bool held = app.kind == kHandApp || app.kind == kHandAppNear;
			std::snprintf(s, sizeof(s), "\"gun\":%u,\"gunname\":\"%s\",\"puppet\":%s,\"fly\":%s,\"hands\":true,\"lg\":%s,\"mag\":0,\"dock\":%d,\"zone\":\"%s\",",
				gun_, Escaped(gunName_).c_str(), held ? "true" : "false", fly_ ? "true" : "false", held && lg_ ? "true" : "false",
				(held || now_[Left].kind == kHandDocked) ? 1 : 0, held ? Escaped(zones_[app.row].def.row).c_str() : "");
			out += s;
			// the move
			std::string rows;
			for (const auto& z : zones_)
			{
				if (z.def.move.empty()) continue;
				rows += std::string(rows.empty() ? "" : ",") + "{\"row\":\"" + Escaped(z.def.row) + "\",\"move\":\"" + Escaped(z.def.move) + "\",\"title\":\"" +
					Escaped(z.def.moveTitle.empty() ? "Part move" : z.def.moveTitle) + "\",\"spot\":\"" + Escaped(z.def.spot) + "\"}";
			}
			std::snprintf(s, sizeof(s), "\"step\":%.2f,\"steps\":%d,\"move\":\"%s\",\"part\":{\"joint\":\"%s\",\"ok\":%s,\"p\":%.4f,\"by\":\"%s\"},",
				held ? step_ : 0.0, kSteps, held ? Escaped(move_).c_str() : "", Escaped(partName_).c_str(), partOk_ ? "true" : "false", partPulled_,
				partByApp_ ? "app" : partPulled_ > 0.001 ? "hand" : "none");
			out += s;
			out += "\"partmoves\":[" + rows + "],";
			// a hand coming onto a row
			for (int side = 0; side < 2; ++side)
			{
				const HandNow& h = now_[side];
				if (h.kind != kHandReady && h.kind != kHandAppNear) continue;
				std::snprintf(s, sizeof(s), "\"near\":{\"row\":\"%s\",\"move\":\"%s\",\"depth\":%.3f,\"frame\":%.2f,\"wrote\":%s,\"shift\":[%.4f,%.4f,%.4f],\"dir\":[%.3f,%.3f,%.3f]},",
					Escaped(zones_[h.row].def.row).c_str(), Escaped(h.move).c_str(), h.depth, h.frame, nearWrote_ ? "true" : "false", nearShift_.x, nearShift_.y, nearShift_.z,
					nearDir_.x, nearDir_.y, nearDir_.z);
				out += s;
				break;
			}
			// the shot, when the clock is the half's
			if (useClock_)
			{
				std::snprintf(s, sizeof(s), "\"fire\":{\"state\":\"%s\",\"clip\":1,\"frames\":%.1f,\"frame\":%.2f,\"body\":\"\"},\"kick\":{\"back\":%.3f,\"up\":%.3f,\"pitch\":%.3f},",
					ShotStateName(shot_.state), shot_.frames, shot_.frame, shot_.kick.back, shot_.kick.up, shot_.kick.pitch);
				out += s;
			}
			// the places
			out += Seven("cam_w", headKept_) + Seven("hmd_room", headKept_) + Seven("fly_w", headReal_) + Seven("gun_w", gunRoom_) + Seven("rhand_w", drawn_[Right]) + Seven("lhand_w", drawn_[Left]);
			// the hands
			out += "\"lspot\":\"" + Escaped(spot_[Left]) + "\",\"rspot\":\"" + Escaped(spot_[Right]) + "\",\"lpose\":\"" + Escaped(poseName_[Left]) + "\",\"rpose\":\"" + Escaped(poseName_[Right]) + "\",";
			for (int side = 0; side < 2; ++side)
			{
				double a[45];
				if (!g_.Fingers(side, a)) continue;
				out += side == Left ? "\"lj\":[" : "\"rj\":[";
				for (int i = 0; i < 45; ++i) { std::snprintf(s, sizeof(s), "%s%.1f", i ? "," : "", a[i]); out += s; }
				out += "],";
			}
			out += g_.MoreState();
			// the zones
			out += "\"zones\":[";
			bool first = true;
			for (const auto& z : zones_)
			{
				const Vec3 w = gunRoom_.ok ? Out(gunRoom_, Middle(z)) : Vec3{ 0, 0, 0 };
				std::snprintf(s, sizeof(s), "%s{\"id\":\"%s\",\"label\":\"%s\",\"w\":[%.4f,%.4f,%.4f],\"r\":%.4f,\"fitted\":true,\"tuned\":%s,\"nodes\":%d,\"anim\":%s,\"turn\":[%.1f,%.1f,%.1f]}", first ? "" : ",", Escaped(z.def.row).c_str(),
					Escaped(z.def.label.empty() ? z.def.spot : z.def.label).c_str(), w.x, w.y, w.z, z.r, z.tuned ? "true" : "false", (int)z.shape.nodes.size(), z.hasAnim ? "true" : "false",
					z.turn[0], z.turn[1], z.turn[2]);
				out += s;
				first = false;
			}
			out += "]}\n";
			return out;
		}

		// A zone's middle in the gun's axes now: on its part when it rides one.
		Vec3 Middle(const ZoneNow& z)
		{
			if (z.def.part.empty()) return z.at;
			Pose part; double pulled = 0;
			if (!g_.Part(z.def.part, &part, &pulled) || !part.ok) return z.at;
			return Out(part, z.at);
		}
		// The shape a hand comes INTO for a row, and its middle in the gun's axes: the row's grip animation zone about the
		// middle of its part when it has one (RE8-369), else the grip zone itself (Village's approach, RE8-153).
		const Shape& NearShape(const ZoneNow& z, Vec3* middle)
		{
			if (!z.hasAnim) { *middle = Middle(z); return z.shape; }
			Pose part; double pulled = 0;
			if (!z.def.part.empty() && g_.Part(z.def.part, &part, &pulled) && part.ok) *middle = part.p;
			else *middle = z.at;
			return z.anim;
		}

	private:
		Game& g_;
		bool meter_ = false;
		double costMax_[6] = {}, markAt_ = 0;
		void Mark(int part)
		{
			if (!meter_) return;
			const double t = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
			if (part >= 0 && t - markAt_ > costMax_[part]) costMax_[part] = t - markAt_;
			markAt_ = t;
		}
		fs::path dir_;
		std::map<std::string, std::string> fileKeys_;
		double lastPoll_ = -1e9, lastState_ = -1e9;
		int writes_ = 0;
		bool useDock_ = false, useClock_ = false, clockWhole_ = false, lateWrites_ = false;
		LateWriter writer_;
		Files files_;
		float slideFrames_ = 0;
		// what the app says
		bool here_ = false, fly_ = false, puppet_ = false, lg_ = false;
		std::string zoneSaid_, move_, showHand_, showSpot_;
		double step_ = 0;
		Vec3 nearDirSaid_ = { 1, 0, 0 };
		FireSay fire_;
		// the gun
		unsigned gun_ = 0;
		std::string gunName_;
		bool gunChanged_ = false;
		Pose gunRoom_, headKept_, headReal_, hand_[2], drawn_[2];		// hand_: the controllers; drawn_: where the hands are drawn
		std::vector<ZoneNow> zones_;
		Watched zonesFile_, tracksFile_, kickFile_;
		std::map<std::string, std::vector<Key>> keysBy_;
		int openRow_ = -1;
		std::string partName_;
		bool partOk_ = false, partByApp_ = false;
		double partPulled_ = 0;
		std::string pulledPart_;
		bool aimOn_ = false;
		double aim_[7] = {};
		// the shot
		ShotClock clock_;
		KickGuns kickGuns_;
		ShotNow shot_;
		bool shotWas_ = false;
		// the hands
		HandNow now_[2];
		int appSide_ = Left;
		int dockRow_[2] = { -1, -1 };			// the half's own dock: the row a hand is held on
		bool holding_[2] = { false, false }, nudging_[2] = { false, false };
		bool nearWrote_ = false;
		Vec3 nearShift_, nearDir_;
		std::string spot_[2], poseName_[2], poseIdentity_[2];
		Fingers target_[2], shown_[2], from_[2];
		double easeFrom_[2] = { -1e9, -1e9 };
		bool fingersOn_[2] = { false, false };
		struct PoseFileNow { long long stamp = 0; bool ok = false; Fingers f[2]; bool has[2] = { false, false }; };
		std::map<std::string, PoseFileNow> poses_;

		std::string Tabs()
		{
			static const struct { unsigned bit; const char* key; } all[] = { { CapZones, "zones" }, { CapPoses, "poses" }, { CapWeapon, "weapon" }, { CapHolsters, "holsters" },
				{ CapTimings, "timings" }, { CapFreeze, "freeze" }, { CapBody, "body" }, { CapCollision, "collision" }, { CapGame, "game" }, { CapSpheres, "spheres" } };
			std::string out;
			const unsigned caps = g_.Caps();
			for (const auto& t : all) if (caps & t.bit) out += std::string(out.empty() ? "" : ",") + "\"" + t.key + "\"";
			return out;
		}
		static std::string Seven(const char* key, const Pose& p)
		{
			if (!p.ok) return "";
			char s[220];
			std::snprintf(s, sizeof(s), "\"%s\":[%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f],", key, p.p.x, p.p.y, p.p.z, p.q[0], p.q[1], p.q[2], p.q[3]);
			return s;
		}

		// evp.json: gone or old = everything given back; half-written = as it was.
		void ReadSay(double now)
		{
			const fs::path file = dir_ / "evp.json";
			const double age = files_.Age(file);
			const bool here = age >= 0 && age <= kStaleSec;
			std::unique_ptr<Node> n;
			if (here)
			{
				std::string text;
				if (files_.Read(file, &text)) n = Parse(text);
				if (!n) { files_.Again(file); if (!here_) here_ = true; return; }		// not yet: keep what was said
			}
			const bool flyWas = fly_, hereWas = here_;
			here_ = here;
			fly_ = here && n->Yes("fly");
			puppet_ = here && n->Yes("puppet");
			lg_ = here && n->Yes("lg");
			zoneSaid_ = here ? n->Text("zone") : "";
			move_ = here ? n->Text("move") : "";
			step_ = here ? n->Number("step", 0) : 0;
			const Node* show = here ? n->Kid("show_spot") : nullptr;
			showHand_ = show ? show->Text("hand") : "";
			showSpot_ = show ? show->Text("spot") : "";
			double d[3];
			nearDirSaid_ = { 1, 0, 0 };							// no word: from the gun's left
			if (here && Numbers(n->Kid("near_dir"), 3, d))
			{
				const double len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
				if (len > 1e-6) nearDirSaid_ = { d[0] / len, d[1] / len, d[2] / len };
			}
			FireSay f;
			if (here) { f.fire = n->Yes("fire"); f.seq = n->Number("fire_seq", 0); f.frame = n->Number("fire_frame", 0); f.slow = n->Number("fire_slow", 0); }
			if (f.fire != fire_.fire || f.seq != fire_.seq || f.frame != fire_.frame || f.slow != fire_.slow) { fire_ = f; g_.Fire(f); }
			if (useClock_)
			{
				ShotSaid s;
				s.fire = f.fire; s.seq = f.seq; s.frame = (float)f.frame; s.slow = (float)f.slow; s.whole = clockWhole_;
				clock_.Say(s, now);
			}
			if (fly_ != flyWas) { g_.Fly(fly_); g_.Log(std::string("[EVP] the app says fly ") + (fly_ ? "ON" : "off")); }
			if (here_ != hereWas) g_.Log(here_ ? "[EVP] the app is there" : "[EVP] the app is gone: everything given back");
		}

		void ReadGun()
		{
			unsigned number = 0;
			std::string name;
			Pose room;
			if (!g_.Gun(&number, &name, &room)) { number = 0; name.clear(); room = Pose(); }
			if (number == 0 && !name.empty()) number = GunNumber(name);
			if (number != gun_) gunChanged_ = true;
			gun_ = number; gunName_ = name; gunRoom_ = room;
			headKept_ = Pose(); headReal_ = Pose();
			g_.Head(&headKept_, &headReal_);
			for (int side = 0; side < 2; ++side) { hand_[side] = Pose(); g_.Hand(side, &hand_[side]); }
		}

		void MergeZones()
		{
			std::vector<ZoneDef> defs;
			if (gun_ != 0) g_.Zones(&defs);
			zones_.clear();
			for (const auto& d : defs)
			{
				auto k = fileKeys_.find(d.row);
				zones_.push_back(Merged(d, zonesFile_.root(), gun_, k == fileKeys_.end() ? d.row : k->second));
			}
			openRow_ = -1;
			dockRow_[0] = dockRow_[1] = -1;
			now_[0] = now_[1] = HandNow();
		}

		// zones.json "aim": the gun's own, whole, else "default"'s, else none (the Weapon tab; Weapon Poser's seven numbers).
		void ReadAim()
		{
			static const char* const keys[7] = { "pitch", "yaw", "roll", "x", "y", "z", "size" };
			const Node* root = zonesFile_.root();
			const Node* aim = nullptr;
			if (root && gun_ != 0)
			{
				const Node* g = root->Kid(std::to_string(gun_));
				aim = g ? g->Kid("aim") : nullptr;
				if (aim == nullptr || aim->kind != Node::Obj) { const Node* d = root->Kid("default"); aim = d ? d->Kid("aim") : nullptr; }
			}
			double v[7] = {};
			const bool on = aim != nullptr && aim->kind == Node::Obj;
			if (on) for (int i = 0; i < 7; ++i) v[i] = aim->Number(keys[i], 0);
			bool same = on == aimOn_;
			for (int i = 0; i < 7 && same; ++i) same = v[i] == aim_[i];
			if (same) return;
			aimOn_ = on;
			for (int i = 0; i < 7; ++i) aim_[i] = v[i];
			g_.Aim(on ? aim_ : nullptr);
		}

		int RowIndex(const std::string& row) const
		{
			for (size_t i = 0; i < zones_.size(); ++i) if (zones_[i].def.row == row) return (int)i;
			return -1;
		}

		const std::vector<Key>& KeysOf(const std::string& move)
		{
			auto it = keysBy_.find(move);
			if (it == keysBy_.end()) it = keysBy_.emplace(move, ReadKeys(tracksFile_.root(), gun_, move)).first;
			return it->second;
		}

		void ReadOpen()
		{
			int open = -1;
			const fs::path file = dir_ / "zones_open.json";
			const double age = files_.Age(file);
			if (here_ && age >= 0 && age <= kOpenStaleSec)
			{
				std::string text;
				if (files_.Read(file, &text)) { auto n = Parse(text); if (n) open = RowIndex(n->Text("key")); else { open = openRow_; files_.Again(file); } }
			}
			if (open == openRow_ && !gunChanged_) return;
			openRow_ = open;
			if (open >= 0) g_.ShowZone(&zones_[open].def, &zones_[open].shape, gunRoom_.ok ? &gunRoom_ : nullptr);
			else g_.ShowZone(nullptr, nullptr, nullptr);
		}

		void StepShot(double now)
		{
			if (!useClock_) return;
			shot_ = clock_.Step(now, gun_, KickKeysFor(kickGuns_, gun_), slideFrames_);
			if (shot_.in_shot || shotWas_) g_.KickNow(shot_);		// once more after the last frame, so the gun is told "back"
			shotWas_ = shot_.in_shot;
		}

		// ---- the hands -------------------------------------------------------------------------------------------------
		static std::string NearMove(const std::string& row) { return "near-" + row; }

		// What each hand is doing, and the game told where the ones the half places go.
		void PlaceHands()
		{
			std::string pull;
			double pull01 = 0;
			partByApp_ = false;
			nearWrote_ = false; nearShift_ = Vec3(); nearDir_ = Vec3();
			const int appRow = puppet_ && gun_ != 0 ? RowIndex(zoneSaid_) : -1;
			if (appRow >= 0) appSide_ = zones_[appRow].def.side;
			for (int side = 0; side < 2; ++side)
			{
				HandNow h;
				Hold hold;
				bool wantHold = false, wantNudge = false;
				Hold nudge;
				if (appRow >= 0 && zones_[appRow].def.side == side)
				{
					const ZoneNow& z = zones_[appRow];
					h.row = appRow; h.move = move_; h.frame = std::min((double)kSteps, std::max(0.0, step_));
					hold.row = z.def.row; hold.spot = z.def.spot; hold.grip = lg_;
					if (move_ == NearMove(z.def.row))
					{
						// HAND APPROACH: on the line from the shape's edge to its middle, the slider walks it in
						h.kind = kHandAppNear; h.depth = h.frame / kSteps;
						Vec3 mid;
						const Shape& shape = NearShape(z, &mid);
						const double edge = shape.Edge(nearDirSaid_);
						const Key k = AtStep(KeysOf(move_), h.frame);
						hold.inGun = mid + nearDirSaid_ * (edge * (1 - h.depth)) + Vec3{ k.pos[0], k.pos[1], k.pos[2] };
						for (int i = 0; i < 3; ++i) hold.turnDeg[i] = z.turn[i] + k.rot[i];
						hold.depth = h.depth;
						hold.spot = std::string("ready at ") + z.def.spot;
						nearWrote_ = true; nearShift_ = { k.pos[0], k.pos[1], k.pos[2] }; nearDir_ = nearDirSaid_;
					}
					else
					{
						h.kind = kHandApp;
						const bool moving = !move_.empty() && move_ == z.def.move;
						if (moving && !z.def.part.empty()) { pull = z.def.part; pull01 = h.frame / kSteps; partByApp_ = true; }
						if (!pull.empty()) g_.PullPart(pull, true, pull01);		// before the middle is asked: the row rides the part
						const Key k = !move_.empty() ? AtStep(KeysOf(move_), h.frame) : Key();
						hold.inGun = Middle(z) + Vec3{ k.pos[0], k.pos[1], k.pos[2] };
						for (int i = 0; i < 3; ++i) hold.turnDeg[i] = z.turn[i] + k.rot[i];
					}
					wantHold = true;
					dockRow_[side] = -1;
				}
				else if (gun_ != 0)
				{
					std::string dockRow;
					const Vec3 at = hand_[side].ok && gunRoom_.ok ? In(gunRoom_, hand_[side].p) : Vec3{ 1e6, 1e6, 1e6 };
					if (g_.Docked(side, &dockRow) && RowIndex(dockRow) >= 0) { h.kind = kHandDocked; h.row = RowIndex(dockRow); h.byGame = true; dockRow_[side] = -1; }
					else if (useDock_)
					{
						// the half's own dock: sticky while the grip is held. A held hand's own place IS the row's, so "inside"
						// is asked of the controller only when it is not yet held.
						if (!g_.GripHeld(side)) dockRow_[side] = -1;
						else if (dockRow_[side] < 0) dockRow_[side] = Inside(at, side, false);
						if (dockRow_[side] >= 0) { h.kind = kHandDocked; h.row = dockRow_[side]; }
					}
					if (h.kind == kHandDocked)
					{
						const ZoneNow& z = zones_[h.row];
						// a real pull of the part reads the same keys, by how far it is pulled
						Pose pp; double pulled = 0;
						if (!z.def.move.empty() && !z.def.part.empty() && g_.Part(z.def.part, &pp, &pulled)) { h.move = z.def.move; h.frame = std::min(1.0, std::max(0.0, pulled)) * kSteps; }
						if (!h.byGame)
						{
							hold.row = z.def.row; hold.spot = z.def.spot; hold.grip = true;
							const Key k = !h.move.empty() ? AtStep(KeysOf(h.move), h.frame) : Key();
							hold.inGun = Middle(z) + Vec3{ k.pos[0], k.pos[1], k.pos[2] };
							for (int i = 0; i < 3; ++i) hold.turnDeg[i] = z.turn[i] + k.rot[i];
							wantHold = true;
						}
					}
					else
					{
						// coming onto a row: inside its grip animation zone (or its grip zone), not holding
						const int in = Inside(at, side, true);
						if (in >= 0)
						{
							const ZoneNow& z = zones_[in];
							Vec3 mid;
							const Shape& shape = NearShape(z, &mid);
							h.kind = kHandReady; h.row = in; h.move = NearMove(z.def.row);
							h.depth = shape.Depth(at - mid);
							h.frame = h.depth * kSteps;
							const std::vector<Key>& keys = KeysOf(h.move);
							if (!keys.empty())
							{
								const Key k = AtStep(keys, h.frame);
								nudge.row = z.def.row; nudge.spot = std::string("ready at ") + z.def.spot; nudge.depth = h.depth;
								nudge.inGun = { k.pos[0], k.pos[1], k.pos[2] };		// a SHIFT of the drawn hand from where the controller has it
								for (int i = 0; i < 3; ++i) nudge.turnDeg[i] = k.rot[i];
								wantNudge = std::fabs(k.pos[0]) + std::fabs(k.pos[1]) + std::fabs(k.pos[2]) + std::fabs(k.rot[0]) + std::fabs(k.rot[1]) + std::fabs(k.rot[2]) > 1e-5;
								nearWrote_ = wantNudge; nearShift_ = nudge.inGun;
								const double len = Length(at - mid);
								if (len > 1e-6) nearDir_ = (at - mid) * (1 / len);
							}
						}
					}
				}
				else dockRow_[side] = -1;
				if (wantHold)
				{
					if (gunRoom_.ok) { hold.room.ok = true; hold.room.p = Out(gunRoom_, hold.inGun); for (int i = 0; i < 4; ++i) hold.room.q[i] = gunRoom_.q[i]; }
					// the app changes rows without letting go (item 19): the game is told once that the old hold ended
					if (holding_[side] && (now_[side].row != h.row || now_[side].kind != h.kind)) g_.HoldHand(side, nullptr);
					g_.HoldHand(side, &hold);
				}
				else if (holding_[side]) g_.HoldHand(side, nullptr);
				holding_[side] = wantHold;
				if (wantNudge) g_.NudgeHand(side, &nudge);
				else if (nudging_[side]) g_.NudgeHand(side, nullptr);
				nudging_[side] = wantNudge;
				now_[side] = h;
				// where the hand is DRAWN (the state file's place): on its hold, shifted by its nudge, else at its controller
				drawn_[side] = hand_[side];
				if (wantHold && hold.room.ok) drawn_[side].p = hold.room.p;
				else if (wantNudge && gunRoom_.ok && hand_[side].ok) drawn_[side].p = hand_[side].p + Turned(gunRoom_.q, nudge.inGun);
			}
			if (pull != pulledPart_) { if (!pulledPart_.empty()) g_.PullPart(pulledPart_, false, 0); pulledPart_ = pull; }
			// the part the state names: the row the off hand is on, else the first row that has one
			partName_.clear(); partOk_ = false; partPulled_ = 0;
			const int onRow = now_[Left].row >= 0 ? now_[Left].row : now_[Right].row;
			for (int pass = 0; pass < 2 && partName_.empty(); ++pass)
				for (size_t i = 0; i < zones_.size(); ++i)
				{
					if (zones_[i].def.part.empty() || (pass == 0 && (int)i != onRow)) continue;
					Pose pp; double pulled = 0;
					partName_ = zones_[i].def.part;
					partOk_ = g_.Part(partName_, &pp, &pulled);
					partPulled_ = partOk_ ? pulled : 0;
					break;
				}
			// each hand's spot
			for (int side = 0; side < 2; ++side)
			{
				const HandNow& h = now_[side];
				std::string spot;
				if (gun_ == 0) spot = kEmptyHand;
				else if (h.kind == kHandApp || h.kind == kHandDocked) spot = zones_[h.row].def.spot;
				else if (h.kind == kHandAppNear || h.kind == kHandReady) spot = std::string("ready at ") + zones_[h.row].def.spot;
				else spot = side == Left ? kFree : (g_.Trigger(side) > 0.5 ? kTriggerPulled : "grip");
				if (!showSpot_.empty() && ((showHand_ == "l" && side == Left) || (showHand_ == "r" && side == Right))) spot = showSpot_;
				spot_[side] = spot;
			}
		}

		// The row whose shape holds the point; of several, the one whose middle is nearest (the nearest-zone rule).
		// coming = the shape a hand comes INTO (the grip animation zone where a row has one), else the grip zone itself.
		int Inside(const Vec3& inGun, int side, bool coming)
		{
			int best = -1;
			double bestD = 1e9;
			for (size_t i = 0; i < zones_.size(); ++i)
			{
				if (zones_[i].def.side != side) continue;
				Vec3 mid = Middle(zones_[i]);
				const Shape* shape = &zones_[i].shape;
				if (coming) shape = &NearShape(zones_[i], &mid);
				if (shape->Distance(inGun - mid) > 0) continue;
				const double d = Length(inGun - mid);
				if (d < bestD) { bestD = d; best = (int)i; }
			}
			return best;
		}

		// ---- the fingers -----------------------------------------------------------------------------------------------
		fs::path PoseFile(const std::string& name) const { return dir_ / "hand_poser" / "guns" / (SafeName(name) + ".json"); }

		// A pose file's fingers for a hand, or null. Read once and kept; looked at again every poll (RefreshPoses).
		const Fingers* PoseOf(const std::string& name, int side)
		{
			auto it = poses_.find(name);
			if (it == poses_.end())
			{
				PoseFileNow p;
				LoadPose(name, &p);
				it = poses_.emplace(name, p).first;
			}
			return it->second.has[side] ? &it->second.f[side] : nullptr;
		}
		void LoadPose(const std::string& name, PoseFileNow* p)
		{
			const fs::path file = PoseFile(name);
			const long long st = files_.StampOf(file);
			std::string text;
			if (st == 0) { *p = PoseFileNow(); return; }
			if (!files_.Read(file, &text)) return;
			if (!Parse(text)) { files_.Again(file); return; }			// half-written: what was read before stays
			p->stamp = st;
			for (int side = 0; side < 2; ++side) p->has[side] = ReadFingers(text, side, &p->f[side]);
		}
		void RefreshPoses()
		{
			for (auto& kv : poses_) if (files_.StampOf(PoseFile(kv.first)) != kv.second.stamp) LoadPose(kv.first, &kv.second);
		}

		// Which fingers each hand takes this frame.
		void PickPoses(double now)
		{
			if (!(g_.Caps() & CapPoses)) return;
			for (int side = 0; side < 2; ++side)
			{
				const HandNow& h = now_[side];
				const bool gunHand = side == Right;
				const std::string& spot = spot_[side];
				const bool grip = gunHand && (spot == "grip" || spot == kTriggerPulled);
				std::string taken, identity;
				Fingers f;
				const bool shownOther = !showSpot_.empty() && ((showHand_ == "l" && side == Left) || (showHand_ == "r" && side == Right));
				// on a move: the key poses either side of the frame, blended
				if (!shownOther && h.row >= 0 && !h.move.empty() && KeyPoses(side, spot, KeysOf(h.move), h.frame, &f, &taken)) identity = gunName_ + " @ " + spot + " @ keys";
				else
				{
					const auto names = gun_ == 0 ? PoseNames("", "", gunHand, false) : PoseNames(gunName_, grip ? "" : spot, gunHand, spot == kTriggerPulled);
					for (const auto& n : names)
					{
						const Fingers* p = PoseOf(n, side);
						if (p) { f = *p; taken = n; break; }
					}
					identity = taken;
				}
				poseName_[side] = taken;
				if (identity != poseIdentity_[side])
				{
					// inside one move only the END of the ease moves, or the fingers wait for the part to stop (step 13's trap):
					// the ease starts again only when the hand takes ANOTHER spot or file
					poseIdentity_[side] = identity;
					from_[side] = shown_[side];
					easeFrom_[side] = now;
				}
				target_[side] = f;
				const bool on = !taken.empty();
				if (!on && fingersOn_[side]) g_.SetFingers(side, nullptr, nullptr);
				fingersOn_[side] = on;
			}
		}

		// The pose files of the keys either side of `frame` ("<gun> @ <spot> @ <frame>"; frame 0 = the spot's own file),
		// blended straight. False = none of them is there.
		bool KeyPoses(int side, const std::string& spot, const std::vector<Key>& keys, double frame, Fingers* out, std::string* taken)
		{
			int lo = -1, hi = -1;
			const Fingers* flo = nullptr;
			const Fingers* fhi = nullptr;
			std::vector<int> frames = { 0 };
			for (const auto& k : keys) if (k.at > 0) frames.push_back((int)(k.at + 0.5));
			for (int fr : frames)
			{
				const Fingers* f = PoseOf(KeyPoseName(gunName_, spot, fr), side);
				if (f == nullptr) continue;
				if (fr <= frame && fr >= lo) { lo = fr; flo = f; }
				if (fr >= frame && (hi < 0 || fr < hi)) { hi = fr; fhi = f; }
			}
			if (flo == nullptr && fhi == nullptr) return false;
			if (flo == nullptr) { lo = hi; flo = fhi; }
			if (fhi == nullptr) { hi = lo; fhi = flo; }
			const double t = hi > lo ? (frame - lo) / (hi - lo) : 0;
			Fingers f;
			for (int k = 0; k < 15; ++k)
			{
				f.has[k] = flo->has[k] || fhi->has[k];
				for (int i = 0; i < 3; ++i)
				{
					const double a = flo->has[k] ? flo->a[k * 3 + i] : fhi->a[k * 3 + i], b = fhi->has[k] ? fhi->a[k * 3 + i] : flo->a[k * 3 + i];
					f.a[k * 3 + i] = a + (b - a) * t;
				}
			}
			f.any = true;
			*out = f;
			*taken = KeyPoseName(gunName_, spot, lo);
			return true;
		}

		void EaseFingers(double now)
		{
			for (int side = 0; side < 2; ++side)
			{
				if (!fingersOn_[side]) { shown_[side] = Fingers(); continue; }
				double t = (now - easeFrom_[side]) / kEaseSec;
				t = t < 0 ? 0 : t > 1 ? 1 : t;
				t = t * t * (3 - 2 * t);
				for (int k = 0; k < 15; ++k)
				{
					shown_[side].has[k] = target_[side].has[k];
					for (int i = 0; i < 3; ++i)
					{
						const double a = from_[side].has[k] ? from_[side].a[k * 3 + i] : target_[side].a[k * 3 + i];
						shown_[side].a[k * 3 + i] = a + (target_[side].a[k * 3 + i] - a) * t;
					}
				}
				g_.SetFingers(side, shown_[side].a, shown_[side].has);
			}
		}
	};
}
