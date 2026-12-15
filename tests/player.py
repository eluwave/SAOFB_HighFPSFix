"""Run with Python and lupa. Simulate the installed UE4SS Lua API, without a game."""

from pathlib import Path
from lupa import LuaRuntime


def setup(a=9, b=10):
    lua = LuaRuntime()
    lua.execute("""
        logs = {}
        actionLookups=0
        assets={}
        function unload() assets={} end
        function NotifyOnNewObject(class,fn) assert(not created); created=fn end
        function load(frame)
            local folder=frame==1 and "WSG" or "WSR"
            local suffix=({[1]="",[4]="_WSR06",[8]="_WSR04",[15]=""})[frame]
            local name="ACT_AF1_"..folder.."_WG1_FireAdditive"..suffix
            local path="/Game/Product/Character/Human/Common/Action/"..folder.."/"..name.."."..name
            local function valid() return true end
            local span=frame==1 and 21 or 1
            local e={IsValid=valid,start_frame=frame,num_frames=span,start_time=frame/30,end_time=(frame+span)/30,
                notify_state={IsValid=valid,action_id=frame==1 and 43 or 42,early_frame=6,early_time=.2}}
            local obj={IsValid=valid,GetFullName=function() return "VGActionAsset "..path end,
                action_id=301,layer_index=2,action_events={ForEach=function(self,fn)
                    fn(1,{get=function() return e end})
                end}}
            assets[path]=obj
            created(obj)
            return e
        end
        function print(s) table.insert(logs,s) end
        function LoopInGameThreadAfterFrames(n, cb) assert(n==1 and not step); step=cb end
        function asset(n) return {IsValid=function() return true end,m_button_keep_frame=n} end
        function StaticFindObject(path)
            if path:match("WeaponChange%.CMD_Human_WeaponChange$") then return tap end
            if path:match("WeaponDisarm%.CMD_Human_WeaponDisarm$") then return hold end
            actionLookups=actionLookups+1
            return assets[path]
        end
        os.clock=function() return time end
    """)
    g = lua.globals()
    g.tap, g.hold = g.asset(a), g.asset(b)
    lua.execute(
        (Path(__file__).resolve().parents[1]/"HighFPSFix").joinpath("Scripts/main.lua").read_text()
    )
    return g


def frames(g, start, fps, count):
    for i in range(count):
        g.time = round(start + i / fps, 3)
        g.step()
    return start + count / fps


def pair(g):
    return g.tap.m_button_keep_frame, g.hold.m_button_keep_frame


for fps in [30, 60, 90, 120, 144, 165, 177, 180, 183, 200, 210, 213, 240, 300, 480]:
    g = setup()
    t = frames(g, 0, fps, 6 * fps)
    h = min(60, round(fps / 3))
    assert pair(g) == (h - 1, h), (fps, pair(g))
    print(fps, pair(g))
g = setup()
t = frames(g, 0, 60, 60)
t = frames(g, t, 240, 41)
assert pair(g) == (49, 50), pair(g)
t = frames(g, t, 240, 100)
assert pair(g) == (59, 60)
g.tap, g.hold = None, None
t = frames(g, t + 2, 60, 60)
g.tap, g.hold = g.asset(9), g.asset(10)
frames(g, t, 60, 60)
assert pair(g) == (19, 20)
g = setup()
t = frames(g, 0, 180, 180)
for i in range(1200):
    t = frames(g, t, (175, 240, 205, 360)[i % 4], 1)
    assert pair(g)[0] + 1 == pair(g)[1] <= 60
frames(g, t, 120, 120)
assert pair(g) == (39, 40)
g = setup(65536, 15)
frames(g, 0, 120, 120)
assert pair(g) == (65536, 15) and "Stopped" in g.logs[len(g.logs)]
print("Passed transitions, stalls, asset replacement and conflict detection")
g = setup(9, 12)
t = 0
for fps in (120, 180, 240, 30, 180):
    t = frames(g, t, fps, 2 * fps)
    assert pair(g) == (min(60, fps // 3) - 1, min(60, fps // 3)), (fps, pair(g))
assert "WeaponsPack-compatible" in "".join(g.logs.values())
g.hold = g.asset(12)
t = frames(g, t + 1, 240, 240)
assert pair(g) == (59, 60)
g.tap, g.hold = g.asset(9), g.asset(12)
frames(g, t, 240, 240)
assert pair(g) == (59, 60)
for a, b in [(9, 15), (65536, 12), (37, 10)]:
    g = setup(a, b)
    frames(g, 0, 180, 360)
    assert pair(g) == (a, b) and "Stopped" in g.logs[len(g.logs)]
print("Passed WeaponsPack startup, cap changes, partial/full reload and unknown pairs")

# No keybinding API is supplied. Exercise all fixes in the same VM.
g = setup()
t = frames(g, 0, 120, 7200)
assert g.actionLookups == 4
events = {i: g.load(i) for i in [1, 4, 8, 15]}
for fps in (30, 60, 120, 240, 300, 30, 240):
    t = frames(g, t, fps, 2 * fps)
    shift = 4 / 30 - 4 / min(fps, 240)
    assert pair(g) == (min(60, round(fps / 3)) - 1, min(60, round(fps / 3)))
    for i, e in events.items():
        assert abs(e.start_time - i / 30 - shift) < 0.002
        end = 22 / 30 if i == 1 else (i + 1) / 30 + shift
        assert abs(e.end_time - end) < 0.002
before = g.actionLookups
t = frames(g, t, 240, 2400)
assert g.actionLookups == before
g.unload()
g.tap = None
t = frames(g, t + 2, 30, 60)
e = g.load(1)
g.tap = g.asset(9)
e.notify_state.early_frame = 0
t = frames(g, t, 240, 1200)
assert e.start_time == 1 / 30
e = g.load(1)
t = frames(g, t, 240, 240)
assert abs(e.start_time - 0.15) < 0.002 and pair(g) == (59, 60)
g = setup(65536, 15)
e = g.load(4)
foreign = g.load(8)
foreign.start_time = 0.111
frames(g, 0, 240, 480)
assert (
    foreign.start_time == 0.111
    and pair(g) == (65536, 15)
    and abs(e.start_time - 0.25) < 0.002
)
print(
    "Combined timing, stable lookups, travel, branch guards and conflict isolation passed"
)
