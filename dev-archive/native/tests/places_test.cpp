// places_test.cpp -- the list of placed things is read right, and a line without an id or with a doubled id is refused by name
// (src/places.h; SH2-149, SH2-151, SH2-185). Run by tests/run.sh. No game.
#include <cstdio>
#include <string>

#include "../src/placemark.h"
#include "../src/places.h"

using namespace sh2vr::places;

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static bool has(const List& l, const char* part) { for (auto& r : l.refused) if (r.find(part) != std::string::npos) return true; return false; }

int main() {
    const char* good =
        "# the room after the first enemy and the gap (SH2-149, SH2-151)\n"
        "id=PL-001 what=enemy  kind=mannequin where=-10055,30815,106 facing=-90 pose=stand wake=near:PL-002:150,look:2.5,hurt,close:100 keep=killed map=Lv_X job=SH2-149\r\n"
        "\n"
        "id=PL-002 what=item   kind=handgun   where=-10050,30670,91 facing=0 pose=lying loaded=7 rounds=10 gone=owned:handgun map=Lv_X job=SH2-151   # the gun\n";
    {
        const List l = parse(good);
        check(l.places.size() == 2 && l.refused.empty(), "the design's two lines are both taken, nothing refused");
        const Place* m = l.find("PL-001");
        check(m != nullptr && m->what == "enemy" && m->kind == "mannequin" && m->pose == "stand" && m->keep == "killed" && m->map == "Lv_X" && m->job == "SH2-149", "the mannequin's words");
        check(m != nullptr && m->where[0] == -10055 && m->where[1] == 30815 && m->where[2] == 106 && m->facing == -90 && m->line == 2, "its place, facing and line number");
        check(m != nullptr && m->wakes.size() == 4, "four wake words");
        if (m != nullptr && m->wakes.size() == 4) {
            check(m->wakes[0].kind == Wake::NEARBY && m->wakes[0].of == "PL-002" && m->wakes[0].value == 150, "near the gun, 150 cm");
            check(m->wakes[1].kind == Wake::LOOK && m->wakes[1].value == 2.5, "looked at for 2.5 s");
            check(m->wakes[2].kind == Wake::HURT, "hurt");
            check(m->wakes[3].kind == Wake::CLOSE && m->wakes[3].value == 100, "its own attack radius, 100 cm");
        }
        const Place* g = l.find("PL-002");
        check(g != nullptr && g->what == "item" && g->kind == "handgun" && g->rounds == 10 && g->loaded == 7 && g->gone == "owned:handgun" && g->pose == "lying", "the gun's words; the remark at the line's end is not read");
    }
    {   // no id
        const List l = parse("what=enemy kind=mannequin where=1,2,3\n");
        check(l.places.empty() && l.refused.size() == 1 && has(l, "line 1 refused") && has(l, "no id"), "a line without an id is refused, by its line number");
    }
    {   // a doubled id: the first stays, the second is refused and both are named
        const List l = parse("id=PL-001 what=enemy kind=mannequin where=1,2,3\nid=PL-001 what=item kind=handgun where=4,5,6\n");
        check(l.places.size() == 1 && l.places[0].what == "enemy", "of a doubled id the first line stays");
        check(l.refused.size() == 1 && has(l, "PL-001 (line 2) refused") && has(l, "already used by line 1"), "the second is refused by name, with the line that has the id");
    }
    {   // badly made ids
        for (const char* id : {"id=PL001", "id=pl-001", "id=PL-", "id=PL-12a", "id=X-001", "id=PL-1234567"}) {
            const List l = parse(std::string(id) + " what=enemy kind=mannequin where=1,2,3\n");
            check(l.places.empty() && l.refused.size() == 1 && has(l, "is not PL- and a number"), id);
        }
        check(parse("id=PL-1 what=enemy kind=mannequin where=1,2,3\n").places.size() == 1, "PL-1 is an id");
    }
    {   // words that are not known refuse the line, each with its reason
        check(has(parse("id=PL-003 what=door kind=mannequin where=1,2,3\n"), "is not enemy, item, move or remove"), "an unknown what");
        check(has(parse("id=PL-003 what=enemy kind=nurse where=1,2,3\n"), "is not known for enemy"), "an unknown kind");
        check(has(parse("id=PL-003 what=item kind=mannequin where=1,2,3\n"), "is not known for item"), "a kind of the other what");
        check(has(parse("id=PL-003 what=enemy kind=mannequin\n"), "no where"), "no place");
        check(has(parse("id=PL-003 what=enemy kind=mannequin where=1,2\n"), "not three numbers"), "two numbers for a place");
        check(has(parse("id=PL-003 what=enemy kind=mannequin where=1,2,x\n"), "not three numbers"), "a letter in a place");
        check(has(parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 facing=north\n"), "is not a number"), "a facing that is a word");
        check(has(parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 pose=dance\n"), "is not stand, hide or lying"), "an unknown pose");
        check(has(parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 colour=red\n"), "'colour' is not known"), "an unknown word");
        check(has(parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 loose\n"), "not a word=value pair"), "a word with no value");
        check(has(parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 keep=alive\n"), "is not killed"), "an unknown keep");
        check(has(parse("id=PL-003 what=item kind=handgun where=1,2,3 gone=never\n"), "is not taken or owned:<item>"), "an unknown gone");
        check(has(parse("id=PL-003 what=item kind=handgun where=1,2,3 rounds=-4\n"), "rounds"), "rounds below nothing");
        check(has(parse("id=PL-003 what=item kind=handgun where=1,2,3 loaded=100\n"), "loaded"), "more in the gun than any gun holds");
    }
    {   // wake words
        for (const char* w : {"wake=door:x", "wake=look:0", "wake=look:2:0", "wake=look:2:15:0", "wake=look:2:15:x", "wake=look:2:15:250:1", "wake=look:", "wake=close:near", "wake=close:100:2", "wake=near", "wake=near:gun:150", "wake=near:me:x", "wake=hurt:2", "wake=hurt,,look:1"}) {
            const List l = parse(std::string("id=PL-003 what=enemy kind=mannequin where=1,2,3 ") + w + "\n");
            check(l.places.empty() && has(l, "wake word"), w);
        }
        const List bare = parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 wake=near:me,look,close,look:4:8\n");   // a number left out = the default
        check(bare.places.size() == 1 && bare.places[0].wakes.size() == 4, "wake words without their numbers are taken");
        if (bare.places.size() == 1 && bare.places[0].wakes.size() == 4) {
            const auto& w = bare.places[0].wakes;
            check(w[0].value == 150 && w[1].value == 2.5 && w[1].degrees == 15 && w[2].value == 100, "and stand at the defaults of settings_places.h");
            check(w[3].value == 4 && w[3].degrees == 8, "look with its own angle");
        }
        const List me = parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 wake=near:me:200\n");
        check(me.places.size() == 1 && me.places[0].wakes[0].of == "me", "near:me needs no other line");
        const List lost = parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 wake=near:PL-009:150\n");
        check(lost.places.empty() && has(lost, "its wake names PL-009, which is not in the list"), "a wake that names a thing the list does not have");
        const List later = parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 wake=near:PL-004:150\nid=PL-004 what=item kind=handgun where=1,2,3\n");
        check(later.places.size() == 2 && later.refused.empty(), "the named thing may stand further down the list");
        const List chain = parse("id=PL-003 what=enemy kind=mannequin where=1,2,3 wake=near:PL-004:150\nid=PL-004 what=enemy kind=mannequin where=1,2,3 wake=near:PL-009:50\n");
        check(chain.places.empty() && chain.refused.size() == 2, "a line whose named thing was itself refused goes too");
    }
    {   // remarks, empty lines, a file with only remarks, a byte-order mark, a removed line's remark
        check(parse("").places.empty() && parse("").refused.empty(), "an empty file: nothing, no refusal");
        check(parse("# PL-003 removed 2026-12-30: too easy\n\n   \n").refused.empty(), "a removed line's remark is not a line");
        const List bom = parse("\xEF\xBB\xBFid=PL-001 what=enemy kind=mannequin where=1,2,3\n");
        check(bom.places.size() == 1, "a byte-order mark in front of the first line");
        const List tabs = parse("id=PL-001\twhat=enemy\t kind=mannequin   where=1.5,-2,3e2\n");
        check(tabs.places.size() == 1 && tabs.places[0].where[0] == 1.5 && tabs.places[0].where[2] == 300, "tabs between the pairs, numbers with a point");
    }
    {   // b216 (SH2-198): a thing of the game's own, moved
        const List ok = parse("id=PL-003 what=move kind=medbox was=-10038,30717,93 where=-10048,30750,93 facing=-100 job=SH2-198\n");
        check(ok.places.size() == 1 && ok.refused.empty() && ok.places[0].was[1] == 30717 && ok.places[0].where[1] == 30750 && ok.places[0].facing == -100, "a move: from where, to where");
        check(has(parse("id=PL-003 what=move kind=medbox where=1,2,3\n"), "a move needs was=x,y,z"), "a move without the game's place is refused");
        check(has(parse("id=PL-003 what=move kind=medbox was=1,2 where=1,2,3\n"), "is not three numbers"), "a broken place is refused");
        check(has(parse("id=PL-003 what=item kind=handgun was=1,2,3 where=1,2,3\n"), "only a move or a remove has a was"), "an item has no place of the game's");
        check(has(parse("id=PL-003 what=move kind=handgun was=1,2,3 where=1,2,3\n"), "is not known for move"), "a kind that cannot be moved");
    }
    {   // b227 (SH2-198): the med box out, a drink in the desk's drawer; the look that counts only from near (SH2-149)
        const List r = parse("id=PL-004 what=remove kind=medbox was=-10038,30717,93 job=SH2-198\n");
        check(r.places.size() == 1 && r.refused.empty() && r.places[0].was[0] == -10038 && r.places[0].where[1] == 30717, "a remove: the game's place, which is also how near James has to be");
        check(has(parse("id=PL-004 what=remove kind=medbox\n"), "a remove needs was=x,y,z"), "a remove without a place is refused");
        check(has(parse("id=PL-004 what=remove kind=medbox was=1,2,3 where=4,5,6\n"), "a remove has no where"), "a remove puts nothing anywhere");
        check(has(parse("id=PL-004 what=remove kind=drink was=1,2,3\n"), "is not known for remove"), "a kind that cannot be taken out");
        const List d = parse("id=PL-005 what=item kind=drink where=-9612,30981.5,70 in=-9612.5,30989,71.4 pose=lying gone=taken\n");
        check(d.places.size() == 1 && d.refused.empty() && d.places[0].in_drawer && d.places[0].in[2] == 71.4 && d.places[0].where[1] == 30981.5 && d.places[0].gone == "taken", "a drink in a drawer, gone once taken");
        check(!parse("id=PL-002 what=item kind=handgun where=1,2,3\n").places[0].in_drawer, "without in= it lies in the open");
        check(has(parse("id=PL-005 what=item kind=drink where=1,2,3 in=1,2\n"), "its in '1,2' is not three numbers"), "a broken drawer place is refused");
        check(has(parse("id=PL-005 what=enemy kind=mannequin where=1,2,3 in=1,2,3\n"), "only an item lies in a drawer"), "no mannequin in a drawer");
        const List near = parse("id=PL-001 what=enemy kind=mannequin where=1,2,3 wake=look:2.5:15:250,look\n");
        check(near.places.size() == 1 && near.places[0].wakes[0].within == 250 && near.places[0].wakes[0].degrees == 15 && near.places[0].wakes[1].within == 0, "a look with its own distance; without one from anywhere");
    }
    {   // the dev commands
        check(parse_command("").kind == Command::NONE && parse_command("  \n").kind == Command::NONE, "an empty command file");
        check(parse_command("here\n").kind == Command::HERE && parse_command(" hand ").kind == Command::HAND, "here, hand");
        check(parse_command("status").kind == Command::STATUS && parse_command("reset\r\n").kind == Command::RESET, "status, reset");
        const Command w = parse_command("wake PL-001\nreset\n");
        check(w.kind == Command::WAKE && w.id == "PL-001", "wake with its id; only the first line counts");
        const Command h = parse_command("hit PL-001 50");
        check(h.kind == Command::HIT && h.id == "PL-001" && h.value == 50, "hit with its id and points");
        check(parse_command("hit PL-001").kind == Command::UNKNOWN && parse_command("hit PL-001 x").kind == Command::UNKNOWN, "hit without points is not a command");
        check(parse_command("wake").kind == Command::UNKNOWN && parse_command("wake mannequin").kind == Command::UNKNOWN && parse_command("dance").kind == Command::UNKNOWN, "an unknown command is named as such");
        check(where_text(-10055.4, 30815.2, 106.0, -90.2) == "where=-10055,30815,106 facing=-90", "the ready pair `here` prints");
    }
    {   // the mark of a kill: one spot for every id, by its number and never by its place (placemark.h)
        double a1[3], a2[3], a9[3], no[3];
        check(mark_place("PL-001", a1) && mark_place("PL-002", a2) && mark_place("PL-999999", a9), "every good id has a spot");
        check(a1[2] < -20000 && a9[2] == a1[2], "far under the world");
        check(!mark_is_at(a1, a2) && !mark_is_at(a2, a1) && mark_is_at(a1, a1), "two ids never share one");
        const double near1[3] = {a1[0] + 3, a1[1] - 3, a1[2] + 3};
        check(mark_is_at(near1, a1) && !mark_is_at(near1, a2), "a save that rounds a little still finds its own");
        check(!mark_place("", no) && !mark_place("PL-", no) && !mark_place("PL-000", no) && !mark_place("XX-001", no), "no id, no spot");
    }
    std::printf("places: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
