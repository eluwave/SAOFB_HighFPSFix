"""Run without the game with Python and lupa."""

from pathlib import Path
from lupa import LuaRuntime


def setup():
    lua = LuaRuntime()
    lua.execute("""
        logs={}; objects={}; now=0; scans=0; writes=0
        os.clock=function() return now end
        function print(msg) table.insert(logs,msg) end
        function NotifyOnNewObject(c,fn)
            if c=="/Script/VOS_Product.VGGuidedMissile" then launch=fn
            elseif c=="/Script/VOS_Product.VGAIController" then bossSpawn=fn
            elseif c=="/Script/VOS_Product.VGBTS_UpdateAim" then serviceSpawn=fn
            elseif c=="/Script/VOS_Product.VGBTT_InputKey" then inputSpawn=fn
            else assert(c=="/Script/VOS_Product.VGActionAsset"); spawn=fn end
        end
        function projectile(id,other,curve,laelaps)
            local path="/Game/Map.Map:PersistentLevel.PRJ_BO002_Missile_C_"..id
            local class="/Game/Product/Character/Enemy/BO/BO002/Projectlie/PRJ_BO002_Missile.PRJ_BO002_Missile_C"
            if laelaps then
                path=path:gsub("BO002","EN007")
                class="/Game/Product/Character/Enemy/EN/EN007/Projectile/PRJ_EN007_Missile.PRJ_EN007_Missile_C"
            end
            local a=obj(other and class.."_Other" or class)
            a.m_velocity=1000; a.m_acceleration=800; a.m_velocity_limit=laelaps and 4000 or 6000; a.m_homing_rate=0.3
            local start=now
            a.GetFullName=function() return "PRJ_BO002_Missile_C "..path end
            a.GetAddress=function() return id end
            a.K2_GetActorLocation=function()
                local t=now-start
                if curve=="reset" then
                    if t>=0.25 then return {X=0,Y=0,Z=0} end
                    return {X=5000+1000*t,Y=10,Z=50}
                end
                if curve then return {X=1000*math.cos(t),Y=1000*math.sin(t),Z=0} end
                return {X=1000*t,Y=0,Z=0}
            end
            objects[path]=a
            launch(a)
            return path
        end
        function LoopInGameThreadAfterFrames(n,fn) assert(n==1); step=fn end
        function StaticFindObject(name) scans=scans+1; return objects[name] end
        function valid() return true end
        function obj(class)
            return {IsValid=valid, GetClass=function() return {GetFullName=function() return "Class "..class end} end}
        end
        states={}
        function array(values)
            return {ForEach=function(self,callback)
                for i,v in ipairs(values) do callback(i,{get=function() return v end}) end
            end}
        end
        function advance(fps,seconds,c)
            for i=1,fps*seconds do
                now=now+1/fps
                step()
            end
        end
    """)
    lua.execute("function SyncAIProjectiles() return 0 end")
    lua.execute(source)
    lua.globals().makeRows = lambda rows: lua.table_from(
        [lua.table_from(row) for row in rows]
    )
    return lua


source=(Path(__file__).resolve().parents[1]/"EnemyTiming/Scripts/main.lua").read_text()
lua=setup()
g=lua.globals()
lua.execute("""
function makeAction(asset,id,layer,rows)
    local key="/Game/Product/"..asset.."."..asset:match("([^/]+)$")
    local a=obj("/Script/VOS_Product.VGActionAsset")
    a.GetFullName=function() return "VGActionAsset "..key end
    a.action_id=id; a.layer_index=layer
    local events={}
    for i,w in ipairs(rows) do
        local n=obj("/Script/VOS_Product.VGANSAimHoming")
        n.GetAddress=function() return i end
        n.start_rate=w[3]; n.end_rate=w[4]
        events[i]={IsValid=valid,notify_state=n,start_frame=w[1],num_frames=w[2],is_loop_event=w[5]}
    end
    a.action_events=array(events)
    objects[key]=a
    spawn(a)
    return events
end
""")
lua.execute("""
seen={}
function SyncAIProjectiles(c,p,fps)
    if c~=0 then
        assert(c~=3 and p==c+100)
        seen[c]=fps
    end
    return 0
end
function createAI(id,player)
    local key="/Game/Map.Map:PersistentLevel.AIC_Battle_C_"..id
    local c=obj("/Game/Product/AI/Controller/AIC_Battle.AIC_Battle_C")
    c.GetFullName=function() return "AIC_Battle_C "..key end
    c.GetAddress=function() return id end
    c.Pawn=obj("/Game/Product/Character/Human/Example.Example_C")
    c.Pawn.GetAddress=function() return id+100 end
    c.Pawn.IsPlayerControlled=function() return player end
    objects[key]=c
    bossSpawn(c)
    return key
end
""")
profiles=[]
lua.globals().add=lambda asset,id,layer,w:profiles.append((asset,id,layer,w))
lua.execute("\n".join(line for line in source.splitlines() if line.startswith("add(")))
assert len(profiles)==57
loaded=[g.makeAction(asset.removeprefix("/Game/Product/"),id,layer,w) for asset,id,layer,w in profiles]
for fps in (30,60,120,240,30):
    g.advance(fps,2)
    for (_,_,_,windows),events in zip(profiles,loaded):
        for i in range(1,len(windows)+1):
            n=events[i].notify_state
            for value,stock in [(n.start_rate,windows[i][3]),(n.end_rate,windows[i][4])]:
                assert abs(value-(1-(1-stock)**min(1,30/fps)))<1e-6
first=g.createAI(1,False)
g.createAI(2,False)
g.createAI(3,True)
g.advance(240,2)
assert g.seen[1]==240 and g.seen[2]==240 and not g.seen[3]
g.objects[first]=None
g.seen[1]=None
g.advance(60,2)
assert not g.seen[1] and g.seen[2]==60
assert not any("unavailable" in x or "stopped" in x for x in g.logs.values())
print("57 profiles, simultaneous AI selection, player exclusion and despawn passed")

for fps in (30,60,120,240):
    g.advance(fps,2)
    for laelaps in (False,True):
        path=g.projectile(55,False,None,laelaps)
        foreign=g.projectile(56,True,None,laelaps)
        g.advance(fps,1)
        assert abs(g.objects[path].m_acceleration-800*30/fps)<1e-4
        assert g.objects[foreign].m_acceleration==800
print("Missile timing and variant exclusion passed")
