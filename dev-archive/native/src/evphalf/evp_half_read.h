// evp_half_read.h -- the shared game half's readers: zones.json (its layers, nodes and the grip animation zone),
// tracks.json (a move's keys) and the pose files (their names and which one wins). A part of evp_half.h, split off
// move-only on 2027-01-01 to keep the files under the size budget; included by evp_half.h after its own types, not
// on its own. docs/PORTING.md has every file's format.
#pragma once

namespace evph
{
	// ---- zones.json ------------------------------------------------------------------------------------------------------
	// Per gun number over "default" over the game's built-in numbers. x y z count together once any is set; r by itself.
	// NEW (RE8-370, an extension older game parts step over): a row may carry "nodes": [ {"x","y","z","r"} ... ] and
	// "links": [ [0,1], ... ]: its shape as nodes joined by links (see evp_half_shapes.h). And (RE8-369) "anim": the same
	// two lists for the row's grip animation zone, which rides the row's PART.
	inline bool ReadShape(const Node* row, const char* nodesKey, const char* linksKey, Shape* out)
	{
		const Node* nodes = row ? row->Kid(nodesKey) : nullptr;
		if (nodes == nullptr || nodes->kind != Node::List || nodes->list.empty()) return false;
		Shape s;
		for (const auto& n : nodes->list)
		{
			if (n->kind != Node::Obj || (int)s.nodes.size() >= kNodesMax) continue;
			s.nodes.push_back({ { n->Number("x", 0), n->Number("y", 0), n->Number("z", 0) }, std::max(0.002, n->Number("r", 0.03)) });
		}
		const Node* links = row->Kid(linksKey);
		if (links && links->kind == Node::List)
			for (const auto& l : links->list)
			{
				double ab[2];
				if (!Numbers(l.get(), 2, ab)) continue;
				const int a = (int)ab[0], b = (int)ab[1];
				if (a >= 0 && b >= 0 && a != b && a < (int)s.nodes.size() && b < (int)s.nodes.size()) s.links.push_back({ a, b });
			}
		if (s.nodes.empty()) return false;
		*out = s;
		return true;
	}

	struct ZoneNow
	{
		ZoneDef def;
		Vec3 at;				// the middle after zones.json
		double r = 0.1;
		bool tuned = false;		// zones.json had a say (the app's "fitted" means something else: the row can be used on this gun)
		Shape shape;			// the grip zone's shape about `at` (one node = the plain sphere)
		bool hasAnim = false;
		Shape anim;				// the grip animation zone about the part's middle
		double turn[3] = { 0, 0, 0 };	// the held hand's own turn on this row, degrees about the gun's x y z (zones.json "tx" "ty" "tz"), over the game's built-in turn
	};

	inline ZoneNow Merged(const ZoneDef& def, const Node* zonesRoot, unsigned gun, const std::string& fileKey)
	{
		ZoneNow z;
		z.def = def; z.at = def.at; z.r = def.r;
		const Node* layers[2] = { nullptr, nullptr };
		if (zonesRoot)
		{
			const Node* d = zonesRoot->Kid("default");
			const Node* g = zonesRoot->Kid(std::to_string(gun));
			layers[0] = d ? d->Kid(fileKey) : nullptr;
			layers[1] = g ? g->Kid(fileKey) : nullptr;
		}
		bool shaped = false;
		for (const Node* l : layers)
		{
			if (l == nullptr || l->kind != Node::Obj) continue;
			if (l->Kid("x") || l->Kid("y") || l->Kid("z")) { z.at = { l->Number("x", 0), l->Number("y", 0), l->Number("z", 0) }; z.tuned = true; }
			if (l->Kid("r")) { z.r = std::max(0.005, l->Number("r", z.r)); z.tuned = true; }
			if (l->Kid("tx") || l->Kid("ty") || l->Kid("tz")) { z.turn[0] = l->Number("tx", 0); z.turn[1] = l->Number("ty", 0); z.turn[2] = l->Number("tz", 0); }
			Shape s;
			if (ReadShape(l, "nodes", "links", &s)) { z.shape = s; shaped = true; z.tuned = true; }
			if (ReadShape(l, "anim", "anim_links", &s)) { z.anim = s; z.hasAnim = true; }
		}
		// no nodes: the row's ball, or today's STRETCHED zone (Village RE8-180: "len" metres along "axis" x / y / z, the line
		// centred on the zone's middle, the size its thickness)
		if (!shaped)
		{
			double len = 0;
			std::string axis = "z";
			for (const Node* l : layers)
			{
				if (l == nullptr || l->kind != Node::Obj) continue;
				if (l->Kid("len")) len = l->Number("len", 0);
				const std::string a = l->Text("axis");
				if (a == "x" || a == "y" || a == "z") axis = a;
			}
			if (!(len > 0.0005)) z.shape = Ball(z.r);
			else
			{
				len = std::min(1.0, len);
				const Vec3 half = axis == "x" ? Vec3{ len / 2, 0, 0 } : axis == "y" ? Vec3{ 0, len / 2, 0 } : Vec3{ 0, 0, len / 2 };
				z.shape = Sausage(half * -1.0, half, z.r);
				z.tuned = true;
			}
		}
		return z;
	}

	// ---- tracks.json -----------------------------------------------------------------------------------------------------
	struct Key { double at = 0; double pos[3] = { 0, 0, 0 }, rot[3] = { 0, 0, 0 }; };
	inline std::vector<Key> ReadKeys(const Node* tracksRoot, unsigned gun, const std::string& move)
	{
		std::vector<Key> out;
		const Node* g = tracksRoot ? tracksRoot->Kid(std::to_string(gun)) : nullptr;
		const Node* m = g ? g->Kid(move) : nullptr;
		if (m == nullptr) return out;
		const Node* keys = m->Kid("keys");
		if (keys && keys->kind == Node::List)
			for (const auto& k : keys->list)
			{
				Key e;
				const Node* at = k->Kid("at");
				if (at == nullptr || at->kind != Node::Num || !Numbers(k->Kid("pos"), 3, e.pos)) continue;
				e.at = at->num;
				if (!Numbers(k->Kid("rot"), 3, e.rot)) e.rot[0] = e.rot[1] = e.rot[2] = 0;
				out.push_back(e);
			}
		if (out.empty())		// the first form: a start and an end, straight
		{
			Key a, b;
			b.at = m->Number("steps", kSteps);
			if (Numbers(m->Kid("start"), 3, a.pos) && Numbers(m->Kid("end"), 3, b.pos)) { out.push_back(a); out.push_back(b); }
		}
		std::sort(out.begin(), out.end(), [](const Key& a, const Key& b) { return a.at < b.at; });
		return out;
	}
	// straight between the keys either side of `step`
	inline Key AtStep(const std::vector<Key>& keys, double step)
	{
		Key o;
		o.at = step;
		if (keys.empty()) return o;
		size_t i = 0;
		while (i + 1 < keys.size() && keys[i + 1].at <= step) i++;
		const Key& a = keys[i];
		const Key& b = keys[i + 1 < keys.size() ? i + 1 : i];
		double t = b.at > a.at ? (step - a.at) / (b.at - a.at) : 0;
		t = t < 0 ? 0 : t > 1 ? 1 : t;
		for (int k = 0; k < 3; ++k) { o.pos[k] = a.pos[k] + (b.pos[k] - a.pos[k]) * t; o.rot[k] = a.rot[k] + (b.rot[k] - a.rot[k]) * t; }
		return o;
	}

	// ---- the pose files --------------------------------------------------------------------------------------------------
	// hand_poser/guns/<name>.json: { "joints": { "L_IndexF1": [a, b, c], ... } }. The angles are the game part's own
	// local angles: the half never looks inside them, it reads back what the app wrote (PORTING.md item 11).
	struct Fingers
	{
		double a[45] = {};
		bool has[15] = {};
		bool any = false;
	};
	inline const char* JointName(int k)		// the state file's order
	{
		static const char* const names[15] = { "IndexF1", "IndexF2", "IndexF3", "MiddleF1", "MiddleF2", "MiddleF3", "RingF1", "RingF2", "RingF3",
			"PinkyF1", "PinkyF2", "PinkyF3", "Thumb1", "Thumb2", "Thumb3" };
		return names[k];
	}
	inline bool ReadFingers(const std::string& text, int side, Fingers* out)
	{
		auto n = Parse(text);
		const Node* joints = n ? n->Kid("joints") : nullptr;
		if (joints == nullptr) return false;
		Fingers f;
		for (int k = 0; k < 15; ++k)
		{
			double v[3];
			if (!Numbers(joints->Kid(std::string(side == Left ? "L_" : "R_") + JointName(k)), 3, v)) continue;
			f.a[k * 3] = v[0]; f.a[k * 3 + 1] = v[1]; f.a[k * 3 + 2] = v[2];
			f.has[k] = true; f.any = true;
		}
		*out = f;
		return f.any;
	}

	// The names tried for a hand, first that exists wins. `frame` < 0 = not on a move.
	//   left / off hand:   "<gun> @ <spot>", then "any gun @ <spot>"        (spot "free" = in no zone: a zone of its own)
	//   right / gun hand:  "<gun> @ trigger pulled" while pulled, then "<gun>"
	//   no gun out:        "no gun @ empty hand"
	inline std::vector<std::string> PoseNames(const std::string& gun, const std::string& spot, bool gunHand, bool triggerPulled)
	{
		std::vector<std::string> out;
		if (gun.empty()) { out.push_back(std::string(kNoGun) + " @ " + kEmptyHand); return out; }
		if (gunHand && spot.empty())
		{
			if (triggerPulled) { out.push_back(gun + " @ " + kTriggerPulled); out.push_back(std::string("any gun @ ") + kTriggerPulled); }
			out.push_back(gun);
			return out;
		}
		const std::string s = spot.empty() ? kFree : spot;
		out.push_back(gun + " @ " + s);
		out.push_back("any gun @ " + s);
		return out;
	}
	// A move's key poses: "<gun> @ <spot> @ <frame>"; frame 0 is the spot's own file.
	inline std::string KeyPoseName(const std::string& gun, const std::string& spot, int frame)
	{
		return frame <= 0 ? gun + " @ " + spot : gun + " @ " + spot + " @ " + std::to_string(frame);
	}
	// A file name may not carry these; the app swaps them for '_' the same way.
	inline std::string SafeName(std::string s)
	{
		for (char& c : s) if (c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') c = '_';
		return s;
	}
}
