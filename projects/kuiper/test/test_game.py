"""The rules of KUIPER BELT, frame by frame."""

import math
import random

import pytest

from conftest import BANK, CPU, START, Thing

PERIOD = 6 / 64             # seconds of a frame
NO_IMAGE = 0xFF
MODEF = 0xF86B              # b0: BEEP OFF


def test_title_and_back_to_basic(title):
    assert title.title_there()
    title.tap("space").shows("KUIPER BELT", "Stage:", "Neptune 30 AU")
    title.machine.key("on").wait(1)
    assert title.is_basic()


def test_break_in_the_title_ends(title):
    title.machine.key("on").wait(1)
    assert title.is_basic()
    title.machine.type(f"CALL &{START:04X}").wait(1)
    assert title.title_there()                  # nothing has drawn over it yet


def test_title_only_once(page):
    page.machine.key("on").wait(1)
    page.machine.type(f"CALL &{START:04X}").wait(1)
    page.shows("Stage:")


def test_break_leads_to_the_start_page(game):
    game.down("on").machine.send("resume")
    game.machine.wait(0.3)
    game.up("on").machine.wait(0.5)
    game.shows("Stage:")


def test_new_ship_is_safe_for_a_while(game):
    game.frame()
    assert game.things("ship")[0].type == "fresh"
    for _ in range(40):
        game.asteroid("big", 70, 10).frame()
        if game.things("ship")[0].type != "fresh":
            break
        assert game.get("lives") == 3 and game.asteroids() == ["big"]
    assert game.things("ship")[0].type == "burst"


def test_new_ship_blinks_and_points_up(game):
    seen = [game.things("ship")[0].image]
    for _ in range(30):
        seen.append(game.asteroid("small", 10, 26).frame().things("ship")[0].image)
    assert seen[0] == 24 and set(seen) == {24, NO_IMAGE}
    text = "".join("-" if image == NO_IMAGE else "#" for image in seen)
    assert "##--##--##--##" in text


def test_explosion_plays_its_pictures_once(ship):
    ship.place("ship", "ship", 74, 12).asteroid("big", 72, 10).frame()
    seen = []
    while ship.things("ship")[0].type == "burst":
        seen.append(ship.things("ship")[0].image)
        ship.asteroid("small", 10, 26).frame()
    assert seen == [0, 1, 1, 1, 2, 2]


@pytest.mark.parametrize("key, step", [("4", -1), ("6", 1)])
def test_turn(ship, key, step):
    """A tap turns by one heading of 32, a held key by two per frame."""
    turned = lambda: (ship.get("heading") - 24) * step % 32
    ship.down(key).frame().up(key).frame(3)
    assert turned() == 1
    ship.down(key).frame(2).up(key).frame(3)                            # still a tap
    assert turned() == 2
    ship.down(key).frame(6).up(key).frame(2)
    assert turned() == 2 + 1 + 0 + 4 * 2
    thing = ship.things("ship")[0]
    assert (thing.dx, thing.dy, thing.x, thing.y) == (0, 0, 74, 12)     # turning does not move it


@pytest.mark.parametrize("heading", range(32))
def test_shot_flame_and_thrust_follow_the_heading(ship, heading):
    ship.put("heading", heading).down("space").down("8").frame()
    angle = lambda dx, dy: math.degrees(math.atan2(dy, dx))
    shot, thing, flame = ship.things("shots")[0], ship.things("ship")[0], ship.things("flame")[0]
    for way, limit in (((shot.dx, shot.dy), 1), ((thing.dx, thing.dy), 3), ((-flame.dx, -flame.dy), 3)):
        assert abs((angle(*way) - heading * 11.25 + 180) % 360 - 180) < limit
    assert 4.8 < math.hypot(shot.dx, shot.dy) / 256 < 5
    assert (thing.image, flame.image % 16) == (heading, heading >> 1)


def test_thrust_flame_and_drift(ship):
    assert ship.things("flame")[0].type is None
    ship.down("8").frame(4)
    thing, flame = ship.things("ship")[0], ship.things("flame")[0]
    assert thing.dy < 0 and thing.dx == 0
    assert flame.type == "flame" and flame.x == thing.x and 4 <= flame.y - thing.y <= 7
    ship.up("8").frame(2)
    assert ship.things("flame")[0].type is None
    fast = ship.things("ship")[0].dy
    ship.frame(5)
    assert fast < ship.things("ship")[0].dy < 0                        # it glides on and gets slower


def test_the_edges_are_connected(ship):
    ship.place("ship", "ship", 10, 12).put("ship", 0x00, 0xFC, offset=2)    # 4 dots per frame to the left
    seen = []
    for _ in range(20):
        seen.append(ship.asteroid("small", 80, 26).frame().things("ship")[0].x)
    assert any(a > 200 and 140 < b < 156 for a, b in zip(seen, seen[1:]))


@pytest.mark.parametrize("kind, x, points, pieces", [("big", 71, 20, ["mid"] * 2), ("mid", 74, 50, ["small"] * 2),
                                                     ("small", 75, 100, None)])
def test_shot_breaks_a_asteroid(ship, kind, x, points, pieces):
    ship.asteroid(kind, x, 0).down("space").frame(4).up("space")
    assert ship.score == points
    assert ship.asteroids() == (pieces or [])


def test_ice_shatters_into_fast_splinters(ship):
    ship.asteroid("ice", 72, 1).down("space").frame(4).up("space")
    assert ship.score == 50 and ship.asteroids() == ["splinter"] * 4
    assert max(abs(piece.dx) for piece in ship.things("asteroids", 4)) > 256
    ship.no_asteroids().frame()                                             # the key is up for a frame
    ship.asteroid("splinter", 75, 1).down("space").frame(4).up("space")
    assert ship.score == 150 and ship.asteroids() == []


@pytest.mark.parametrize("kind", ("big", "mid", "ice"))
def test_pieces_drift_mostly_sideways(ship, kind):
    """They rise and sink with half a dot per frame at most, sideways they keep their speed."""
    ways = []
    for n in range(8):
        ship.place("ship", "fresh", 74, 24).put("asteroids", *bytes(12 * Thing.SIZE)).asteroid(kind, 72, 1)
        ship.down("space").frame(7).up("space").frame(2)
        ways += [(t.dx, t.dy) for t in ship.things("asteroids", 12) if t.type]
    assert len(ways) >= 12 and max(abs(dy) for _, dy in ways) <= 128
    assert max(abs(dx) for dx, _ in ways) > 230 and len({dy for _, dy in ways}) > 2


def shoot_at_iron(ship):
    """One shot from below, the iron is put at rest and in the way again."""
    ship.put("asteroids", 0, 0, 0, 0, offset=2).put("asteroids", 74, 0, 0, offset=8)
    ship.put("asteroids", 0, offset=10)
    return ship.frame().down("space").frame(4).up("space").frame(2)


def test_iron_takes_three_hits_and_is_pushed(ship):
    ship.asteroid("iron", 74, 0)
    for hits in (1, 2):
        asteroid = shoot_at_iron(ship).things("asteroids")[0]
        assert (asteroid.type, asteroid.image) == ("iron", hits)
        assert asteroid.dx == 0 and asteroid.dy < -200 and ship.score == 0
        assert not any(t.type for t in ship.things("shots", 4))
    shoot_at_iron(ship)
    assert ship.score == 150 and ship.asteroids() == []


@pytest.mark.parametrize("kind, points, left", [("iron", 0, ["iron"]), ("ice", 50, ["splinter"] * 4)])
def test_ship_against_ice_and_iron(ship, kind, points, left):
    ship.place("ship", "ship", 74, 12).asteroid(kind, 72, 11).frame()
    assert ship.things("ship")[0].type == "burst"
    assert ship.score == points and ship.asteroids() == left


def test_one_shot_per_press(ship):
    ship.down("space").frame(6)
    assert sum(t.type == "shot" for t in ship.things("shots", 4)) == 1


def test_waves_with_a_rest_between(game):
    game.frame().put("stage", 2)
    assert game.asteroids() == ["big"]
    for asteroids in (["big", "ice"], ["big", "big"]):
        game.frame().no_asteroids().frame(9)
        assert game.asteroids() == []
        game.frame(3)
        assert game.asteroids() == asteroids


def test_first_stage_is_easy(game):
    """One big stone in each wave, a saucer only in the last one."""
    game.frame()
    for wave in range(3):
        assert game.get("wave") == wave + 1 and game.asteroids() == ["big"]
        assert (game.get("enemies") > 0) == (wave == 2)
        if wave < 2:
            game.next_wave()


@pytest.mark.parametrize("x, side", [(20, "right"), (70, "right"), (90, "left"), (140, "left"), (252, "right")])
def test_asteroids_come_from_the_far_side_and_go_away_from_the_near_one(game, x, side):
    game.frame().put("stage", 2).put("wave", 2).place("ship", "ship", x, 12).next_wave()
    asteroids = [t for t in game.things("asteroids", 12) if t.type]
    assert len(asteroids) == 2
    for asteroid in asteroids:
        if side == "right":
            assert asteroid.dx < 0 and 150 <= asteroid.x < 156
        else:
            assert asteroid.dx > 0 and 243 <= asteroid.x <= 248


@pytest.mark.parametrize("stage, speed", [(0, 0.5), (2, 0.625), (4, 0.75)])
def test_later_asteroids_are_faster(game, stage, speed):
    game.frame().put("stage", stage).put("wave", 1).next_wave()
    for asteroid in (t for t in game.things("asteroids", 12) if t.type):
        assert abs((asteroid.dx ** 2 + asteroid.dy ** 2) ** 0.5 / 256 - speed) < 0.04


def test_every_wave_has_room_for_its_pieces(game):
    places = {"big": 4, "ice": 4, "iron": 1}
    game.frame()
    for stage in range(5):
        for wave in range(3):
            game.put("stage", stage).put("wave", wave).next_wave()
            asteroids = game.asteroids()
            assert 0 < sum(places[kind] for kind in asteroids) <= 12
            assert "ice" not in asteroids or stage >= 1                    # what is new, in its stage and not before
            assert "iron" not in asteroids or stage >= 3
            assert wave or (stage, set(asteroids)) not in [(1, {"big"}), (3, {"big"})]


def finish_stage(game, seconds=3):
    game.put("wave", 3).no_asteroids()
    return game.run(seconds)


def test_stage_done(game):
    game.frame().put("sdkScore", 0x18, 0x0B)
    finish_stage(game).shows("Stage done", "| Score  2840   Ships 3+1 | Next: Pluto 39 AU |")
    game.start()
    assert (game.get("stage"), game.get("lives"), game.get("wave"), game.score) == (1, 4, 0, 2840)
    assert game.things("ship")[0].type == "fresh"
    game.put("lives", 5)
    finish_stage(game.frame()).shows("Haumea 43 AU", "Ships 5")
    assert "5+1" not in " ".join(game.machine.lcd)
    game.tap("on").shows("Stage:", "Haumea 43 AU")


def test_only_a_stage_without_a_loss_gives_a_ship(ship):
    ship.place("ship", "ship", 74, 12).asteroid("big", 72, 10).frame()
    ship.asteroid("small", 10, 26).frame(8)
    finish_stage(ship).shows("Stage done", "Ships 2")
    assert "2+1" not in " ".join(ship.machine.lcd)
    finish_stage(ship.start().frame()).shows("Stage done", "Ships 2+1")     # the next one counts anew
    assert ship.start().get("lives") == 3


def test_ship_hit_at_the_very_end_of_a_stage(ship):
    ship.put("wave", 3).put("rest", 1)
    ship.place("ship", "ship", 74, 12).asteroid("small", 74, 12).frame()
    assert ship.things("ship")[0].type == "burst"
    ship.put("rest", 1)                                                     # the end comes before the explosion is over
    finish_stage(ship).shows("Stage done")
    assert "+1" not in " ".join(ship.machine.lcd)


def test_end_of_the_journey(game):
    game.frame().put("stage", 4).put("best", 0xFF, 0xFF)
    finish_stage(game, 10).shows("CONGRATULATIONS!", "The belt is behind you!", "Score  3000   Ships 3+1")
    game.tap("on").shows("Stage:", "Neptune 30 AU")


def test_after_the_last_stage_it_goes_on_with_the_first(game):
    game.frame().put("stage", 4).put("lives", 2)
    finish_stage(game, 10).start()
    assert (game.get("stage"), game.get("wave"), game.get("lives"), game.score) == (0, 0, 3, 2000)
    assert game.frame().asteroids() == ["big"]
    lose(game).shows("Score  2000   Best  2000")


def test_score_stops_at_its_highest_value(ship):
    score(ship, 65500).frame().asteroid("small", 75, 0).down("space").frame(4).up("space")
    assert ship.score == 65535
    for _ in range(2):                                                      # and stays there
        ship.no_asteroids().frame()
        ship.asteroid("mid", 74, 0).down("space").frame(4).up("space")
        assert ship.score == 65535


def test_ship_points_do_not_run_over(game):
    score(game.frame(), 64000).put("stage", 4).frame()
    finish_stage(game, 10).shows("Score 65535   Ships 3+1")


def test_rapid_fire_does_not_skip_a_page(game):
    game.frame().put("wave", 3).no_asteroids().machine.send("resume")
    for _ in range(25):
        game.down("space").machine.wait(0.1)
        game.up("space").machine.wait(0.1)
    game.shows("Stage done", "Press ENTER").tap("8", "space", "p").shows("Stage done")
    game.start().frame()
    assert (game.get("stage"), game.get("lives"), game.asteroids()) == (1, 4, ["ice"])


def test_enter_does_not_shoot(ship):
    ship.asteroid("small", 10, 26).down("enter").frame(3).up("enter")
    assert not any(t.type for t in ship.things("shots", 4))


def test_space_does_not_start(page):
    page.tap("space").shows("Stage:", "Start:ENTER")


def test_record_counts_when_it_ends_on_a_page(game):
    finish_stage(score(game.frame(), 700)).tap("on").shows("Best   700")


def test_final_scene(game):
    """The ship flies out to the right, past the five places, on a dark screen."""
    game.frame().put("stage", 4).put("wave", 3).no_asteroids()
    while not game.get("leaving"):
        game.frame()
    ways = []
    while game.things("ship")[0].type:
        assert game.took < PERIOD + 0.03
        ways.append(game.things("ship")[0].x)
        assert len(game.dots()) > 156 * 32 * 0.8
        assert game.asteroids() == ["iron", "big", "mid", "ice", "small", "mid"]
        game.frame()
        if len(ways) > 100:
            break
    assert ways == sorted(ways) and ways[-1] > 145 and 25 < len(ways) < 60


def test_fanfare_only_with_sound(page):
    """Until the page is there: the notes take 1.6 s."""
    def seconds():
        page.start().frame().put("stage", 4).put("wave", 3).no_asteroids()
        page.machine.send("resume")
        for n in range(100):
            page.machine.wait(0.2)
            if "CONGRATULATIONS" in page.machine.lcd[0]:
                break
        page.machine.wait(1.2)
        page.tap("on")
        return n * 0.2
    loud = seconds()
    page.tap("s")
    assert 1.2 < loud - seconds() < 2.2


def test_stages_reached_can_be_chosen(page):
    page.tap("right").shows("Neptune")
    finish_stage(page.start().frame())
    page.tap("on").shows("Pluto")
    page.tap("right").shows("Pluto")
    page.tap("left").shows("Neptune")
    page.tap("left").shows("Neptune")
    page.tap("6").shows("Pluto")                                            # the keys of the game as well
    page.tap("4").shows("Neptune")
    page.tap("on").machine.wait(1)
    page.machine.type(f"CALL &{START:04X}").wait(1)
    page.shows("Pluto")                                                     # it lasts


def score(game, points):
    return game.put("sdkScore", points & 0xFF, points >> 8)


def lose(game):
    game.put("lives", 1).put("ship", 0, 0)
    return game.run(2)


def leave(game):
    game.down("on").run(0.3).up("on").machine.wait(0.5)
    return game


def test_highest_score(page):
    page.shows("Best     0   Start:ENTER")
    lose(score(page.start().frame(), 12340)).shows("GAME OVER - NEW RECORD!", "Score 12340   Best 12340")
    page.tap("enter").shows("Best 12340")
    lose(score(page.start().frame(), 12340)).shows("GAME OVER   ", "Score 12340   Best 12340")   # the same is none
    page.tap("enter")
    leave(score(page.start().frame(), 40000)).shows("Best 40000")                               # BREAK counts too
    page.tap("on").machine.wait(1)
    page.machine.type(f"CALL &{START:04X}").wait(1)
    page.shows("Best 40000")                                                                    # it lasts


def test_record_at_the_end_of_the_journey(game):
    score(game.frame(), 500).put("stage", 4)
    finish_stage(game, 10).shows("CONGRATULATIONS!", "New record!", "Score  3500   Ships 3+1")
    game.tap("on").shows("Best  3500")


def test_no_record_in_the_god_mode(page):
    leave(score(page.tap("g").start().frame(), 500)).shows("GOD MODE", "Best     0")


def test_pause(game):
    game.frame(3).down("p").run(0.3).up("p").shows("PAUSE  Any key = go on")
    before = game.peek("asteroids", 14), game.things("ship")[0].life
    game.machine.wait(1)
    assert (game.peek("asteroids", 14), game.things("ship")[0].life) == before
    game.machine.send("pause")
    game.down("space").frame(3).up("space")
    assert game.peek("asteroids", 14) != before[0]
    assert not any(t.type for t in game.things("shots", 4))                 # the key only ends the pause
    assert game.took < PERIOD + 0.03


def tap_shortly(game, name):
    """Within the first second of a page. key() is too slow, it waits until the machine rests."""
    game.down(name).machine.wait(0.06)
    game.up(name).machine.wait(0.06)
    return game


def test_pause_does_not_end_at_once_with_a_key_of_the_game(game):
    """The player may still be using it."""
    tap_shortly(game.frame(3).down("p").run(0.1), "p")
    for key in ("space", "8", "4", "p"):
        tap_shortly(game, key).shows("PAUSE")
    game.machine.wait(1)
    tap_shortly(game.shows("PAUSE"), "8")
    assert "PAUSE" not in game.machine.lcd[0]


def test_enter_and_break_do_not_end_the_pause_at_once(game):
    tap_shortly(game.frame(3).down("p").run(0.1), "p").shows("PAUSE")
    tap_shortly(tap_shortly(game, "enter"), "on").machine.wait(1)
    game.shows("PAUSE")
    assert "PAUSE" not in tap_shortly(game, "enter").machine.lcd[0]


def test_break_in_the_pause(game):
    game.frame(3).down("p").run(0.3).up("p").machine.wait(1)
    game.tap("on").shows("Stage:")


def test_enter_and_break_do_not_leave_a_page_at_once(game):
    game.frame().put("wave", 3).no_asteroids().machine.send("resume")
    for _ in range(200):
        if "Press ENTER" in game.machine.wait(0.05).lcd[3]:
            break
    tap_shortly(tap_shortly(game, "enter"), "on").machine.wait(1)
    game.shows("Stage done").tap("on").shows("Stage:")


@pytest.mark.parametrize("beep_off", (0, 1))
def test_sound_key(page, beep_off):
    """BEEP OFF of BASIC holds in the game and comes back at its end."""
    bit = lambda: page.machine.peek(CPU, "memory", MODEF, 1)[0] & 1
    page.tap("on").machine.wait(1)
    page.machine.type("BEEP OFF" if beep_off else "BEEP ON").wait(0.5)
    page.machine.type(f"CALL &{START:04X}").wait(1)
    names = ["Mute:S", "Sound:S"]
    page.shows(names[beep_off])
    page.tap("s").shows(names[1 - beep_off])
    assert bit() == 1 - beep_off
    page.start().frame().down("s").frame(3).up("s").frame()
    assert bit() == beep_off
    page.down("s").frame(3).up("s").frame()
    leave(page).shows(names[1 - beep_off]).tap("on").machine.wait(1)
    assert bit() == beep_off


def test_god_mode(page):
    page.tap("g", "right", "right", "right", "right", "right").shows("GOD MODE", "Eris 68 AU")
    page.start().frame()
    assert page.get("stage") == 4
    for _ in range(8):                                                      # more ships than a game has
        page.place("ship", "ship", 74, 12).asteroid("big", 72, 10).frame()
        assert page.things("ship")[0].type == "burst"
        page.asteroid("small", 10, 26).frame(8)
        assert page.things("ship")[0].type == "fresh" and page.get("lives") == 3
    leave(page).tap("g").shows("KUIPER BELT", "Neptune")           # nothing counts as reached


def test_games_differ(page):
    seen = set()
    for pause in (0.11, 0.23):
        page.machine.wait(pause)
        page.start().frame().put("stage", 2).put("wave", 2).next_wave()
        seen.add(tuple((t.dx, t.dy, t.y) for t in page.things("asteroids", 2)))
        leave(page)
    assert len(seen) == 2


def test_lost_ship_new_ship_end(ship):
    for lives in (2, 1):
        ship.place("ship", "ship", 74, 12).asteroid("big", 72, 10).frame()
        assert ship.things("ship")[0].type == "burst"
        ship.asteroid("small", 10, 26).frame(7)
        assert ship.get("lives") == lives and ship.things("ship")[0].type == "fresh"
    ship.place("ship", "ship", 74, 12).asteroid("big", 72, 10).frame()
    ship.run(2).shows("GAME OVER", "Neptune 30 AU", "NEW RECORD!", "Score    60   Best    60")
    ship.tap("enter").shows("Stage:")
    ship.start()                                                        # and once more
    assert (ship.get("lives"), ship.score) == (3, 0)


def enemies(game, stage, wave, frames=400):
    """Flies a wave with one asteroid far away and a safe ship. The frames in which enemies appear, and all
    of their places."""
    seen, there = {"saucer": [], "hunter": []}, {"saucer": None, "hunter": None}
    ways = []
    game.frame().put("stage", stage).put("wave", wave).next_wave().put("saucer", 0, 0)
    for n in range(frames):
        game.place("ship", "fresh", 74, 27).asteroid("small", 10, 14).frame()
        for name in seen:
            thing = game.things(name)[0]
            if thing.type and thing.type != "burst":
                if not there[name]:
                    seen[name].append(n)
                    ways.append((thing.type, thing.x, thing.dx))
                if name == "hunter" and n % 60 == 59:       # shot, so the next one can come
                    game.put("hunter", 0, 0)
                    thing.type = None
            there[name] = thing.type
    return seen, ways


@pytest.mark.parametrize("stage, wave, saucers, hunters", [(1, 0, 0, 0), (1, 2, 2, 0), (2, 0, 2, 0), (2, 1, 2, 0),
                                                           (2, 2, 2, 2), (3, 0, 2, 0), (3, 1, 2, 2), (3, 2, 2, 2),
                                                           (4, 0, 0, 2), (4, 1, 2, 2)])
def test_two_enemies_of_a_kind_in_a_wave(game, stage, wave, saucers, hunters):
    seen, _ = enemies(game, stage, wave)
    assert (len(seen["saucer"]), len(seen["hunter"])) == (saucers, hunters), seen


def test_saucer_and_hunter_never_meet(game):
    """Neither if the hunter is left alone, nor if it is shot soon."""
    game.frame().put("stage", 4).put("wave", 1).next_wave()
    kinds = set()
    for n in range(600):
        game.place("ship", "fresh", 74, 27).asteroid("small", 10, 14).frame()
        there = [name for name in ("saucer", "hunter") if game.things(name)[0].type]
        assert len(there) < 2
        kinds.update(there)
        if n % 150 == 149:
            game.put("hunter", 0, 0)
    assert kinds == {"saucer", "hunter"}


def test_saucers_come_from_both_sides(game):
    ways = {way for wave in (0, 1, 2) for way in enemies(game, 2, wave, 210)[1] if way[0] != "hunter"}
    assert ways == {("saucer", 250, 512), ("leftSaucer", 153, -512)}


def test_saucers_come_at_any_height(game):
    game.frame().put("stage", 2).put("wave", 0).next_wave()
    heights = []
    for _ in range(200):
        game.put("saucer", *bytes(Thing.SIZE)).put("enemyTime", 100).put("_sdkSpawnFrames", 99, 0)
        game.place("ship", "fresh", 74, 12).asteroid("small", 10, 14).frame()
        saucer = game.things("saucer")[0]
        assert saucer.type in ("saucer", "leftSaucer")
        heights.append(saucer.y)
    assert 1 <= min(heights) <= 3 and 25 <= max(heights) <= 27              # a line is free above and below
    assert len(set(heights)) == 27


@pytest.mark.parametrize("stage", (0, 1, 4))
def test_saucer_shoots(ship, stage):
    """At the ship, only in the first stage at random."""
    ship.put("stage", stage)
    hits = 0
    for n in range(12):
        x, y = random.Random(n).choice([(40, 2), (110, 2), (40, 24), (110, 24)])
        ship.put("enemyShots", *bytes(2 * Thing.SIZE)).place("ship", "fresh", 74, 12)
        ship.asteroid("small", 10, 14).place("saucer", "saucer", x, y).frame()
        shots = [t for t in ship.things("enemyShots", 2) if t.type]
        assert len(shots) == 1 and shots[0].type == "enemy"
        toward = (shots[0].dx * (74 - x) + shots[0].dy * (12 - y)) / (((74 - x) ** 2 + (12 - y) ** 2) ** 0.5 * 762)
        hits += toward > 0.9
    assert hits == 12 if stage else hits < 8


@pytest.mark.parametrize("stage, mean", [(1, 9), (2, 5), (4, 5)])
def test_how_exactly_a_saucer_aims(ship, stage, mean):
    """Roughly in the second stage, then in the 32 headings of the ship: the mean error in degrees."""
    errors = []
    for x, y in [(x, y) for x in (5, 25, 45, 65, 85, 105, 125, 142) for y in (2, 9, 16, 23)]:
        ship.put("stage", stage).put("enemyShots", *bytes(2 * Thing.SIZE)).place("ship", "fresh", 74, 12)
        ship.asteroid("small", 10, 28).place("saucer", "saucer", x, y).frame()
        shot = ship.things("enemyShots")[0]
        found = math.degrees(math.atan2(shot.dy, shot.dx) - math.atan2(12 - y, 74 - x))
        errors.append(abs((found + 180) % 360 - 180))
    assert sum(errors) / len(errors) < mean and max(errors) < (12 if stage > 1 else 23)
    assert stage > 1 or sum(errors) / len(errors) > 5


@pytest.mark.parametrize("stage, wave, frames", [(0, 3, [8, 24, 40, 56, 72]), (1, 2, [8]), (1, 3, [8]), (2, 1, [8]),
                                                 (2, 2, [8]), (2, 3, [8]), (3, 1, [8, 48]),
                                                 (4, 2, [8, 44, 80])])
def test_shots_of_a_saucer_in_one_flight(ship, stage, wave, frames):
    """Up to the third stage the player gets away with evading once. wave counts from 1."""
    ship.put("stage", stage).put("wave", wave).place("saucer", "saucer", 40, 1).put("saucer", 8, offset=12)
    seen = []
    for n in range(1, 83):                                      # the frames of a flight
        ship.put("enemyShots", *bytes(2 * Thing.SIZE)).place("ship", "fresh", 74, 24).asteroid("small", 10, 14).frame()
        if ship.things("enemyShots")[0].type:
            seen.append(n)
    assert seen == frames


def test_enemy_shot_reaches_over_half_the_screen(ship):
    ship.place("ship", "ship", 145, 12).put("stage", 1).place("saucer", "saucer", 66, 11).frame()
    ship.put("saucer", 0, 0)
    for _ in range(30):
        ship.asteroid("small", 10, 26).frame()
        if ship.things("ship")[0].type == "burst":
            break
    assert ship.things("ship")[0].type == "burst"


@pytest.mark.parametrize("group, kind, width, height", [("enemyShots", "enemy", 2, 2), ("asteroids", "small", 5, 5),
                                                        ("asteroids", "big", 14, 12), ("hunter", "hunter", 5, 5),
                                                        ("saucer", "saucer", 9, 4)])
def test_margin_of_the_ship_is_not_hit(ship, group, kind, width, height):
    """The ship is 7 x 7 dots, the 5 x 5 in the middle count."""
    def is_hit(x, y):
        ship.put("enemyShots", *bytes(2 * Thing.SIZE)).put("hunter", 0, 0).put("saucer", 0, 0).put("lives", 3)
        ship.place("ship", "ship", 74, 12).asteroid("small", 10, 14)
        ship.place(group, kind, x, y).put(group, 9, offset=12)  # no act: the saucer does not shoot, the hunter rests
        ship.frame()
        return ship.things("ship")[0].type == "burst"

    for x, y, hit in ((74 - width, 12, False), (75 - width, 12, False), (76 - width, 12, True),
                      (79, 12, True), (80, 12, False), (74, 12 - height, False), (74, 13 - height, False),
                      (74, 14 - height, True), (74, 17, True), (74, 18, False)):
        assert is_hit(x, y) == hit, (x, y)


def test_saucer_shot_down(ship):
    ship.place("ship", "fresh", 74, 12).place("saucer", "saucer", 74, 2).down("space").frame(4)
    assert ship.score == 200 and ship.things("saucer")[0].type == "burst"


@pytest.mark.parametrize("x, y", [(20, 12), (130, 12), (74, 1), (74, 26), (50, 1), (60, 27), (85, 2), (100, 25),
                                  (90, 13)])
def test_hunter_flies_at_the_ship(ship, x, y):
    ship.put("stage", 4).place("hunter", "hunter", x, y).frame()
    hunter = ship.things("hunter")[0]
    way, speed = (74 - x, 12 - y), (hunter.dx, hunter.dy)
    length = lambda v: (v[0] ** 2 + v[1] ** 2) ** 0.5
    assert length(speed) > 20
    assert (way[0] * speed[0] + way[1] * speed[1]) / length(way) / length(speed) > 0.93


@pytest.mark.parametrize("stage", [2, 3, 4])
def test_hunter_is_slower_than_the_ship_and_overshoots(ship, stage):
    ship.put("stage", stage).place("hunter", "hunter", 5, 12)
    places, fastest = [], 0
    for _ in range(150):
        ship.place("ship", "fresh", 74, 12).asteroid("small", 10, 26).frame()
        hunter = ship.things("hunter")[0]
        places.append(hunter.x)
        fastest = max(fastest, abs(hunter.dx))
    assert max(places) > 76 and 400 < fastest < 512                   # the ship reaches 1008
    assert places.index(max(places)) < 149 and places[-1] < max(places)  # it turned back


def test_hunter_shot_or_against_the_ship(ship):
    ship.put("stage", 4)
    ship.place("ship", "ship", 74, 12).place("hunter", "hunter", 74, 1).down("space").frame(4).up("space")
    assert ship.score == 300 and ship.things("hunter")[0].type == "burst"
    ship.frame(8).place("ship", "ship", 74, 12).place("hunter", "hunter", 74, 13).frame()
    assert ship.things("ship")[0].type == "burst" and ship.things("hunter")[0].type == "burst"


@pytest.mark.parametrize("stage", [2, 3, 4])
def test_hunter_shoots_at_the_ship(ship, stage):
    """Soon after it appears and then every 3 seconds, in all stages alike, roughly at the ship."""
    ship.put("stage", stage).place("hunter", "hunter", 5, 5)
    seen = []
    for n in range(1, 101):
        ship.put("enemyShots", *bytes(2 * Thing.SIZE)).place("ship", "fresh", 74, 24).asteroid("small", 10, 14)
        before = ship.things("hunter")[0]
        shot = ship.frame().things("enemyShots")[0]
        if shot.type:
            seen.append(n)
            way = (74 - before.x, 24 - before.y)
            if abs(way[0]) > 20:                                # from close by the angle says nothing
                found = math.degrees(math.atan2(shot.dy, shot.dx) - math.atan2(way[1], way[0]))
                assert abs((found + 180) % 360 - 180) < 23
    assert seen == [8, 40, 72]


def test_each_hunter_begins_anew_to_shoot(game):
    game.frame().put("stage", 4).put("wave", 0).next_wave()
    since, times = None, []
    for n in range(260):
        game.put("enemyShots", *bytes(2 * Thing.SIZE)).place("ship", "fresh", 74, 27).asteroid("small", 10, 14).frame()
        if game.things("hunter")[0].type != "hunter":
            since = None
            continue
        since = 0 if since is None else since + 1
        if game.things("enemyShots")[0].type:
            times.append(since)
            game.put("hunter", 0, 0)                            # shot down after its first shot
    assert len(times) == 2 and times[0] == times[1] < 10


@pytest.mark.parametrize("kind", ["small", "splinter", "mid", "big", "ice", "iron"])
def test_asteroids_do_not_harm_a_hunter(ship, kind):
    ship.put("stage", 4).asteroid(kind, 30, 10).place("hunter", "hunter", 30, 11).frame()
    assert (ship.things("hunter")[0].type, ship.asteroids(), ship.score) == ("hunter", [kind], 0)


def test_enemies_stay_in_the_stage_and_vanish_with_it(ship):
    ship.put("stage", 4).put("wave", 1).place("ship", "fresh", 74, 26).place("hunter", "hunter", 5, 5).next_wave()
    assert ship.things("hunter")[0].type
    finish_stage(ship.put("stage", 3)).start()
    assert ship.things("hunter")[0].type is None and ship.things("saucer")[0].type is None


@pytest.mark.parametrize("stage", (0, 4))
@pytest.mark.parametrize("seed", range(4))
def test_random_keys_keep_the_pace(game, stage, seed):
    """No frame is late, whatever happens: the time from one LCD output to the next."""
    rng, held, clear = random.Random(seed), set(), game.at["sdkClearControls"]
    late, places = [], set()
    game.frame().put("stage", stage).put("wave", 2).next_wave()
    for n in range(300):
        game.put("lives", 3).put("wave", 2)                             # the last wave comes again and again
        if n % 3 == 0:
            new = {k for k, chance in (("4", 0.3), ("6", 0.3), ("8", 0.4), ("space", 0.5)) if rng.random() < chance}
            for key in held - new:
                game.up(key)
            for key in new - held:
                game.down(key)
            held = new
        took = game.machine.run_to(CPU, clear, 1, **BANK) + game.frame().took
        places.add((game.things("ship")[0].x, game.things("ship")[0].y))
        late += [took] * (took > PERIOD + 0.03)
    assert not late and len(places) > 50
