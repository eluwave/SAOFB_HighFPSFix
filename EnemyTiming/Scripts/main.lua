-- High FPS Fix | Fatal Bullet 1.9.0 | AI timing
local prefix = "/Game/Product/Character/Enemy/EN/"
local function valid(obj) return obj and obj:IsValid() end
local function path(obj) return obj:GetFullName():match("^%S+ (.+)$") end
local function classPath(obj) return path(obj:GetClass()) or "" end
if not LoopInGameThreadAfterFrames or EngineTickAvailable==false or not os or not os.clock then
    return
end

-- Only paths and numeric state survive a callback. IDs overlap other bosses.
local profiles,byPath={},{}
local function add(asset,id,layer,windows)
    local name=asset:match("([^/]+)$")
    local key=asset.."."..name
    assert(not byPath[key],"duplicate aim profile")
    local spec={name=name,key=key,id=id,layer=layer,windows=windows,pending=true}
    profiles[#profiles+1]=spec
    byPath[key]=spec
end
-- Generated stock windows: start, length, start rate, end rate, loop.
add("/Game/Product/Character/Enemy/BO/BO002/Action/ACT/ACT_BO002_Aim",20,1,{{0,73,0.5,0.5,true}})
add("/Game/Product/Character/Enemy/BO/BO002/Action/ACT/ACT_BO002_AttackBeam",605,0,{{17,53,0.2,0.2,false},{70,30,0.2,0.3,false},{100,33,0.3,0.3,false},{133,12,0.3,0.5,false}})
add("/Game/Product/Character/Enemy/BO/BO002/Action/ACT/ACT_BO002_AttackBeam2",612,0,{{17,53,0.2,0.2,false},{70,30,0.2,0.3,false},{100,93,0.3,0.3,false},{193,12,0.3,0.5,false}})
add("/Game/Product/Character/Enemy/BO/BO002/Action/ACT/ACT_BO002_AttackLauncher",611,0,{{0,62,0.2,0.2,false},{62,48,0.4,0.6,false},{110,57,0.7,0.8,false},{167,17,0.5,0.5,false}})
add("/Game/Product/Character/Enemy/BO/BO002/Action/ACT/ACT_BO002_AttackLauncher2",613,0,{{0,62,0.2,0.2,false},{62,48,0.4,0.6,false},{110,95,0.7,0.8,false},{205,17,0.5,0.5,false}})
add("/Game/Product/Character/Enemy/BO/BO002/Action/ACT/ACT_BO002_AttackMissile",605,0,{{0,62,0.2,0.2,false},{62,48,0.2,0.3,false},{110,38,0.4,0.5,false},{148,36,0.5,0.5,false}})
add("/Game/Product/Character/Enemy/BO/BO002/Action/ACT/ACT_BO002_AttackMissile2",611,0,{{0,62,0.2,0.2,false},{62,29,0.3,0.4,false},{91,19,0.5,0.6,false},{110,57,0.7,0.8,false},{167,17,0.5,0.5,false}})
add("/Game/Product/Character/Enemy/BO/BO003/Action/ACT/ACT_BO003_AttackBeam",600,0,{{6,38,0.2,0.2,false},{44,60,0.1,0.3,false},{104,30,0.3,0.3,false},{134,30,0.3,0.4,false}})
add("/Game/Product/Character/Enemy/BO/BO003/Action/ACT/ACT_BO003_AttackBeamEnd",601,0,{{0,3,0.1,0,false}})
add("/Game/Product/Character/Enemy/BO/BO004/Action/ACT/ACT_BO004_AttackBeam",606,0,{{73,45,0.1,0.2,false},{118,43,0.2,0.3,false},{161,28,0.3,0.3,false},{189,27,0.4,0.4,false}})
add("/Game/Product/Character/Enemy/BO/BO006/Action/ACT/ACT_BO006_FireBeam",302,1,{{0,61,0.3,0.3,true}})
add("/Game/Product/Character/Enemy/BO/BO007/Action/ACT/ACT_BO007_AttackBeam",600,0,{{55,65,0.1,0.2,true}})
add("/Game/Product/Character/Enemy/BO/BO007/Action/ACT/ACT_BO007_AttackBeam2",602,0,{{55,65,0.1,0.2,true}})
add("/Game/Product/Character/Enemy/BO/BO010/Action/ACT/ACT_BO010_AttackFireBall2_2",601,0,{{0,10,0.4,0.4,false},{10,8,0,0,false}})
add("/Game/Product/Character/Enemy/BO/BO010/Action/ACT/ACT_BO010_AttackFireBall3",602,0,{{20,35,0.4,0.4,false},{55,8,0,0,false}})
add("/Game/Product/Character/Enemy/BO/BO010/Action/ACT/ACT_BO010_AttackFireBall_2",600,0,{{18,35,0.4,0.4,false},{53,8,0,0,false}})
add("/Game/Product/Character/Enemy/BO/BO012/Action/ACT/ACT_BO012_AttackBeamPhalanxFL",604,1,{{0,14,0.1,0.7,false},{14,23,0.7,0.7,true}})
add("/Game/Product/Character/Enemy/BO/BO012/Action/ACT/ACT_BO012_AttackBeamPhalanxFR",605,1,{{0,14,0.1,0.7,false},{14,23,0.7,0.7,true}})
add("/Game/Product/Character/Enemy/BO/BO012/Action/ACT/ACT_BO012_AttackBeamPhalanxRL",607,1,{{0,14,0.1,0.7,false},{14,23,0.7,0.7,true}})
add("/Game/Product/Character/Enemy/BO/BO012/Action/ACT/ACT_BO012_AttackBeamPhalanxRR",606,1,{{0,14,0.1,0.7,false},{14,23,0.7,0.7,true}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam",601,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,21,0.2,0.2,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam2",605,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,30,0.2,0.2,false},{117,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam2_2",605,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,36,0.2,0.2,false},{123,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam2_3",605,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,36,0.2,0.2,false},{123,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam3",609,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,30,0.2,0.2,false},{117,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam3_2",609,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,36,0.2,0.2,false},{123,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam3_3",609,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,36,0.2,0.2,false},{123,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam4",613,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,30,0.2,0.2,false},{117,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam4_2",613,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,36,0.2,0.2,false},{123,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam4_3",613,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,36,0.2,0.2,false},{123,36,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/BO/BO013/Action/ACT/ACT_BO013_AttackBeam_3",601,0,{{0,57,0.1,0.1,false},{57,30,0.1,0.2,false},{87,21,0.2,0.2,false}})
add("/Game/Product/Character/Enemy/BO/BO014/Action/ACT/ACT_BO014_AttackUnderBeamShot",601,1,{{0,3,0.7,0.7,false},{3,5,0,0,false}})
add("/Game/Product/Character/Enemy/BO/BO014/Action/ACT/ACT_BO014_AttackUnderBeamShot2",601,1,{{0,3,0.7,0.7,false},{3,5,0,0,false}})
add("/Game/Product/Character/Enemy/BO/BO014/Action/ACT/ACT_BO014_AttackUnderBeamShotStart",600,1,{{0,30,0.1,0.7,false}})
add("/Game/Product/Character/Enemy/EN/EN001/Action/A/ACT_EN001_A_Aim",20,1,{{0,60,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN001/Action/A/ACT_EN001_A_AimJump",25,1,{{0,15,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN001/Action/A/ACT_EN001_A_Fire",300,1,{{0,60,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN003/Action/ACT/ACT_EN003_Aim",20,0,{{0,41,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN003/Action/ACT/ACT_EN003_Fire",300,0,{{0,41,0.2,0.2,false}})
add("/Game/Product/Character/Enemy/EN/EN007/Action/ACT/ACT_EN007_AttackUnderBeam",609,1,{{0,33,0.2,0.3,false},{33,36,0.1,0.2,false}})
add("/Game/Product/Character/Enemy/EN/EN007/Action/ACT/ACT_EN007_AttackUnderBurstFIre",609,1,{{0,35,0.2,0.4,false}})
add("/Game/Product/Character/Enemy/EN/EN007/Action/ACT/ACT_EN007_AttackUnderBurstFIre02",609,1,{{0,35,0.2,0.4,false}})
add("/Game/Product/Character/Enemy/EN/EN007/Action/ACT/ACT_EN007_AttackUnderGatling",609,1,{{0,70,0.2,0.3,true}})
add("/Game/Product/Character/Enemy/EN/EN007/Action/ACT/ACT_EN007_AttackUnderMissile",609,1,{{0,34,0.2,0.3,false}})
add("/Game/Product/Character/Enemy/EN/EN009/Action/ACT/ACT_EN009_Attack_Shot_01",600,1,{{0,50,0.01,0.1,false}})
add("/Game/Product/Character/Enemy/EN/EN009/Action/ACT/ACT_EN009_Attack_Shot_02",600,1,{{0,50,0.01,0.1,false}})
add("/Game/Product/Character/Enemy/EN/EN009/Action/ACT/ACT_EN009_Attack_Shot_03",600,1,{{0,50,0.01,0.1,false}})
add("/Game/Product/Character/Enemy/EN/EN009/Action/ACT/ACT_EN009_Attack_Shot_Beam",600,1,{{0,52,0.01,0.1,false},{52,30,0.1,0.25,false}})
add("/Game/Product/Character/Enemy/EN/EN009/Action/ACT/ACT_EN009_Attack_Shot_Beam_Long",620,1,{{71,68,0.1,0.25,false}})
add("/Game/Product/Character/Enemy/EN/EN010/Action/ACT/ACT_EN010_Aim",20,1,{{0,30,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN010/Action/ACT/ACT_EN010_AimNBLMove",502,1,{{0,30,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN010/Action/ACT/ACT_EN010_AimNoBulletLine",22,1,{{0,30,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN010/Action/ACT/ACT_EN010_Fire",300,1,{{0,30,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN010/Action/ACT/ACT_EN010_Topmount_Aim",20,1,{{0,30,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN010/Action/ACT/ACT_EN010_Topmount_AimNoBulletLine",22,1,{{0,30,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN010/Action/ACT/ACT_EN010_Topmount_Fire",300,1,{{0,30,0.2,0.2,true}})
add("/Game/Product/Character/Enemy/EN/EN013/Action/ACT/ACT_EN013_FireBeam",302,1,{{0,61,0.3,0.3,true}})
local function close(a,b) return type(a)=="number" and math.abs(a-b)<0.00001 end
local function scaled(rate,power)
    if power==1 then return rate end
    return 1-(1-rate)^power
end

local function resolve(spec,power)
    local asset=StaticFindObject(spec.key)
    if not valid(asset) then return end
    assert(path(asset)==spec.key and asset.action_id==spec.id
        and asset.layer_index==spec.layer,"unexpected action")
    local edits,seen,addresses={},{},{}
    asset.action_events:ForEach(function(_,param)
        local e=param:get()
        if not valid(e) or e.is_invalidate then return end
        local n=e.notify_state
        if not valid(n) or classPath(n)~="/Script/VOS_Product.VGANSAimHoming" then return end
        local index
        for i,w in ipairs(spec.windows) do
            if e.start_frame==w[1] and e.num_frames==w[2] and e.is_loop_event==w[5] then
                index=i
                break
            end
        end
        local addr=n:GetAddress()
        assert(index and not seen[index] and not addresses[addr],"unexpected or duplicate homing event")
        seen[index],addresses[addr]=true,true
        local w=spec.windows[index]
        local a,b=n.start_rate,n.end_rate
        local stock=close(a,w[3]) and close(b,w[4])
        local ours=spec.power and w.address==addr and close(a,scaled(w[3],spec.power))
            and close(b,scaled(w[4],spec.power))
        assert(stock or ours,"custom homing rates preserved")
        edits[#edits+1]={state=n,window=w,address=addr,a=a,b=b,
            first=scaled(w[3],power),last=scaled(w[4],power)}
    end)
    assert(#edits==#spec.windows,"missing homing event")
    return edits
end

local function update(spec,power)
    local edits=resolve(spec,power)
    if not edits then
        spec.pending,spec.active=false,false
        return
    end
    -- Preflight the complete action. Undo earlier windows if any setter fails.
    local ok,err=pcall(function()
        for _,e in ipairs(edits) do
            if not close(e.a,e.first) or not close(e.b,e.last) then
                e.touched=true
                e.state.start_rate=e.first
                e.state.end_rate=e.last
                assert(close(e.state.start_rate,e.first) and close(e.state.end_rate,e.last),"readback failed")
            end
        end
    end)
    if not ok then
        for _,e in ipairs(edits) do
            if e.touched then
                pcall(function() e.state.start_rate=e.a end)
                pcall(function() e.state.end_rate=e.b end)
            end
        end
        error("attempted rollback "..tostring(err))
    end
    for _,e in ipairs(edits) do e.window.address=e.address end
    spec.power=power
    spec.pending,spec.active=false,true
end

-- Wake only the matching asset on map changes. Never poll for missing assets.
pcall(NotifyOnNewObject,"/Script/VOS_Product.VGActionAsset",function(obj)
    local spec=byPath[path(obj)]
    if spec then
        spec.pending,spec.stopped,spec.active=true,false,false
        spec.power,spec.reported=nil,nil
    end
end)

-- Each stock class has its own speed limit. BO002 really uses Projectlie.
local missileLimits={
    ["/Game/Product/Character/Enemy/BO/BO002/Projectlie/PRJ_BO002_Missile.PRJ_BO002_Missile_C"]=6000,
    [prefix.."EN007/Projectile/PRJ_EN007_Missile.PRJ_EN007_Missile_C"]=4000
}
local measuredFPS=0
local pendingFlights={}
-- Resolve on the next game-thread frame, after actor construction.

local function adjustFlight(job,now)
    if now-job.born>0.15 then return end
    local actor=StaticFindObject(job.name)
    if not valid(actor) or actor:GetAddress()~=job.addr or path(actor)~=job.name
        or classPath(actor)~=job.class then return end
    if not close(actor.m_acceleration,800) or not close(actor.m_velocity,1000)
        or not close(actor.m_velocity_limit,missileLimits[job.class]) then
        return
    end
    local value=800*30/job.fps
    local success,err=pcall(function()
        actor.m_acceleration=value
        assert(math.abs(actor.m_acceleration-value)<0.001,"acceleration readback failed")
    end)
    if not success then
        pcall(function() actor.m_acceleration=800 end)
        error(err)
    end
end
local function launched(obj)
    if measuredFPS<=31 then return end
    local name=path(obj)
    if not name or not name:find("PersistentLevel.",1,true) then return end
    local class=classPath(obj)
    if not missileLimits[class] then return end
    pendingFlights[#pendingFlights+1]={name=name,addr=obj:GetAddress(),born=os.clock(),
        fps=measuredFPS,class=class}
end
pcall(NotifyOnNewObject,"/Script/VOS_Product.VGGuidedMissile",launched)


-- Track one matching BO008 controller until despawn. Keep no UObject across callbacks.
local bossRoot="/Game/Product/Character/Enemy/BO/BO008/"
local bossAI=bossRoot.."AI/AIC_BO008_00.AIC_BO008_00_C"
local bossProfiles={
    [bossAI]={pawn=bossRoot.."BC_BO008_00.BC_BO008_00_C",recovery=true,clockVariant="00"},
    -- Bloody Butcher shares RunLoop but has separate swing subtrees.
    [bossRoot.."AI/AIC_BO008_01.AIC_BO008_01_C"]={
        pawn=bossRoot.."BC_BO008_01.BC_BO008_01_C",recovery=false,clockVariant="01"}
}
local boss
local function aimLog(s) print("[HighFPSFix] "..s.."\n") end
local syncPress,sampleInterest,finishInterest

-- Only the manager-owned R2 task under the semi/burst selector.
-- Task names are renumbered when UE duplicates a behavior tree.
local inputJobs={}
local inputClass="/Script/VOS_Product.VGBTT_InputKey"
local fireTree="/Game/Product/AI/BehaviorTree/BT_Human_Fire.BT_Human_Fire"
local function queueInput(obj)
    local key=path(obj)
    if not key or not key:find("BehaviorTreeManager_",1,true) then return end
    inputJobs[key]={key=key,addr=obj:GetAddress(),due=os.clock()+0.35}
end
if not pcall(NotifyOnNewObject,inputClass,queueInput) then aimLog("LightPress subscription failed") end

local function checkInput(job,desired)
    local s=StaticFindObject(job.key)
    if not valid(s) or s:GetAddress()~=job.addr or classPath(s)~=inputClass then return false end
    local tree=s.TreeAsset
    if not valid(tree) then
        job.wait=(job.wait or 0)+1
        return job.wait<5
    end
    if path(tree)~=fireTree then return false end
    local owner=s:GetOuter()
    if not valid(owner) or classPath(owner)~="/Script/AIModule.BehaviorTreeManager" then return false end
    local current=s.m_press_time
    if not close(current,job.value or 0.05) then
        if job.value then aimLog("LightPress conflict "..job.key) end
        return false
    end
    local parent=s.ParentNode
    local eligible=s.m_key==20 and s.m_option==0 and s.m_dodge_action==true
        and close(s.m_random_press_time,0) and valid(parent)
        and classPath(parent)=="/Script/AIModule.BTComposite_Selector"
    if not eligible then desired=0.05 end
    if not close(current,desired) then
        if not job.value then return false end
        local ok=pcall(function()
            s.m_press_time=desired
            assert(close(s.m_press_time,desired))
        end)
        if not ok then
            pcall(function() s.m_press_time=0.05 end)
            error("press readback failed")
        end
    end
    if eligible and ArmLightFire13 then
        local seq=parent.ParentNode
        local root=valid(seq) and seq.ParentNode
        if valid(root) and classPath(seq)=="/Script/AIModule.BTComposite_Sequence"
            and classPath(root)=="/Script/AIModule.BTComposite_Selector"
            and not valid(root.ParentNode) then
            job.root=root:GetAddress()
        else job.root=nil end
    end
    job.value=desired
    return eligible
end


-- Only engage while tracking a player-targeting S-Type Light.
-- The live task is shared, so other AI using this same branch can be affected.
local lastLight,verified,desired=nil,nil,0.05
local previousFPS,previousTime
local function timing(fps)
    if fps<=61 then return 0.05 end
    -- Allow normal callback jitter near the test caps. Never go below
    -- the shortest duration validated in the fixed 240 FPS transition.
    if fps>=228 then return 0.0125 end
    if math.abs(fps-120)<=3 then return 0.025 end
    return 3/fps
end
syncPress=function(now)
    local engaged=lastLight and now>=lastLight and now-lastLight<=2
    local nextValue=engaged and timing(measuredFPS) or 0.05
    -- A half-second sample can straddle two caps. Re-anchor after a
    -- second stable measurement even if that first estimate was close.
    local stable=previousFPS==measuredFPS and now-previousTime>=0.55
    if previousFPS~=measuredFPS then previousFPS,previousTime=measuredFPS,now end
    if stable or nextValue==0.05 or nextValue==0.0125 or nextValue==0.025 or math.abs(nextValue-desired)>desired*0.03 then
        desired=nextValue
    end
    local found,consistent=false,true
    for key,job in pairs(inputJobs) do
        if now>=job.due or (job.value and job.requested~=desired) then
            job.due=now+0.5
            job.requested=job.value and desired or 0.05
            local ok,keep=pcall(checkInput,job,job.requested)
            if not ok then
                if not job.failed then aimLog("LightScale error "..tostring(keep)) end
                job.failed=true
            elseif not keep then
                inputJobs[key]=nil
            else
                job.failed=false
            end
        end
        if inputJobs[key] and job.value then
            found=true
            if job.failed or job.value~=desired then consistent=false end
        end
    end
    verified=found and consistent and desired or nil
end

local paceLight

-- S-Type Light. No synthetic presses or brain tick changes.
local pistolPath="/Game/Product/Character/Human/Common/Action/WHG/ACT_AF1_WHG_WG2_Fire.ACT_AF1_WHG_WG2_Fire"
local function isPistol(comp)
    local found=false
    comp.m_actions:ForEach(function(_,param)
        local asset=param:get().action
        if valid(asset) and asset.layer_index==1 and asset.action_id==300 and path(asset)==pistolPath then
            found=true
        end
    end)
    return found
end
local function pace(p,c,pawn,comp,q,now,dt,air,fire,onset)
    local job=p.job
    local h=job.repeatGate
    job.repeatGate=nil
    local trace=TraceLightFire15
    local reference=measuredFPS<=40 or dt>=.025
    if not verified or (reference and not trace) or dt<=0 or dt>=.05 or air
        or pawn.m_team_id~=3 or pawn.m_ai_team:IsPlayerTeam()~=false
        or comp:HasActionState(14) or comp:HasActionState(17)
        or comp:HasActionState(18) or comp:HasActionState(5) then return end
    local brain=c.BrainComponent
    if not valid(brain) or not ArmLightFire13 then return end
    local root,task
    for _,input in pairs(inputJobs) do
        if input.root and not input.failed and input.value==verified then
            if root then return end -- ambiguous manager copies
            root,task=input.root,input.addr
        end
    end
    if not root then return end
    if reference then h=nil end
    if onset and not reference then
        h=nil
        if isPistol(comp) then
            h={start=now,last=now,pawn=p.pawn,target=p.target}
            q.armed=q.armed+1
        end
    end
    local remaining=0
    if h and h.pawn==p.pawn and h.target==p.target and now>=h.last and now-h.last<0.025 then
        remaining=math.max(0,math.floor((0.290-(now-h.start))*1000000+0.5))
        if remaining>0 or (sampleInterest and now-h.start<.35) then h.last=now job.repeatGate=h end
    end
    -- Authorize one component tick only. Even outside the repeat window
    -- sample counters so that a missed decision path can be distinguished.
    local ticks,requests,roots,held,tasks,passed,phase,active,caller,worker,reply,issued
    if trace then
        ticks,requests,roots,held,tasks,passed,phase,active,caller,worker,reply,issued=
            trace(brain:GetAddress(),root,task,remaining,c:GetAddress(),p.pawn,p.target)
    else
        ticks,requests,roots,held,tasks,passed=ArmLightFire13(brain:GetAddress(),root,task,remaining)
    end
    q.phase,q.active,q.caller,q.worker,q.reply,q.issued=phase,active,caller,worker,reply,issued
    if not ticks then return end
    q.nativeTime,q.held,q.passed=now,held,passed
end
paceLight=function(p,c,pawn,comp,q,now,dt,air,fire,onset)
    if p.job.paceFailed then return end
    local ok,err=pcall(pace,p,c,pawn,comp,q,now,dt,air,fire,onset)
    if not ok then
        p.job.repeatGate=nil
        p.job.paceFailed=true
        aimLog("LightPace disabled "..tostring(err))
    end
end


-- Only game-thread calls, with numeric snapshots kept between samples.
local function samePoint(a,b)
    return a.X==b.X and a.Y==b.Y and a.Z==b.Z
end
local function swapInterest(pawn,v,saved)
    local o={}
    pawn:GetAimPosition(o)
    return ApplyLightInterest17(pawn:GetAddress(),v.X,v.Y,v.Z,o.X,o.Y,o.Z,saved.X,saved.Y,saved.Z)
end
local function restoreInterest(p)
    local f=p.savedAim
    p.savedAim=nil
    if not f or not f.undo then return end
    local c=StaticFindObject(p.job.key)
    if not valid(c) or c:GetAddress()~=p.job.addr then return end
    local pawn=c.Pawn
    if not valid(pawn) or pawn:GetAddress()~=p.pawn then return end
    local v={}
    pawn:GetAimInterest(v)
    if samePoint(v,f) then
        local result=swapInterest(pawn,v,f.undo)
        if result<0 then aimLog("LightInterest restore skipped "..result) end
    end
end
finishInterest=function(p)
    local ok,err=pcall(restoreInterest,p)
    if not ok then aimLog("LightInterest restore failed "..tostring(err)) end
end
local function updateInterest(p,pawn,now,dt,air,onset,v,point)
    local q,h,f=p.scale,p.job.repeatGate,p.savedAim
    local paired=q.nativeTime==now and q.reply and q.reply>0 and q.reply==p.aimSerial
    local held=paired and p.aimHeld and q.held==p.aimHeld+1
    p.aimSerial,p.aimHeld=q.issued,q.held
    if f and f.done then restoreInterest(p); return end
    if air or dt<=0 or dt>=.025 or measuredFPS<55 or not paired or not h or h.last~=now
        or h.pawn~=p.pawn or h.target~=p.target or not v.Z or not v.X or not v.Y
        or (v.X==0 and v.Y==0) or (v.X-point.X)^2+(v.Y-point.Y)^2>250^2 then
        restoreInterest(p)
        return
    end
    if not f then
        local elapsed=now-h.start
        if onset or not held or elapsed<.290-2/30-dt*.5 or elapsed>.245 then return end
        p.savedAim={X=v.X,Y=v.Y,Z=v.Z,time=now,start=h.start,writes=0}
        return
    end
    if now-f.time>.095 or (not onset and h.start~=f.start) then restoreInterest(p); return end
    if onset then
        f.done=true
        return
    end
    if q.phase==2 and q.active==1 then f.entry=true end
    if not held and not f.entry then restoreInterest(p); return end
    if samePoint(v,f) then return end
    local result=swapInterest(pawn,v,f)
    if result~=1 then
        restoreInterest(p)
        if result==-3 then return end
        error("native guard "..tostring(result))
    end
    f.undo={X=v.X,Y=v.Y,Z=v.Z}
    f.writes=f.writes+1
    local check={}
    pawn:GetAimInterest(check)
    if not samePoint(check,f) then error("getter mismatch") end
end
sampleInterest=function(p,...)
    if p.job.interestFailed then return end
    local ok,err=pcall(updateInterest,p,...)
    if not ok then
        p.job.interestFailed=true
        finishInterest(p)
        aimLog("LightInterest disabled "..tostring(err))
    end
end

-- UE4 duplicates services under BehaviorTreeManager. Only edit those live
-- templates, never package objects, player input, or the AI tick itself.
local aimTrees={}
for name,interval in pairs({Human_Battle=0.001,Human_AimAttack=0.001,Human_MoveAttack=0.03}) do
    aimTrees["/Game/Product/AI/BehaviorTree/BT_"..name..".BT_"..name]=interval
end
local interval30=1/30-0.000001 -- allow float countdown roundoff at exact multiples
local services={}
local reportedMiss=false
local function queueService(obj)
    local key=path(obj)
    if not key or key:find("/Game/Product/AI/BehaviorTree/",1,true)==1
        or key:find("Default__",1,true) then return end
    local addr=obj:GetAddress()
    for i,job in ipairs(services) do
        if job.key==key then
            if job.addr==addr then return end
            table.remove(services,i)
            break
        end
    end
    if #services<64 then services[#services+1]={key=key,addr=addr,due=os.clock()+0.5} end
end
local subscribed=pcall(NotifyOnNewObject,"/Script/VOS_Product.VGBTS_UpdateAim",queueService)
if not subscribed then aimLog("runtime service subscription failed") end

local function syncService(job,high)
    local s=StaticFindObject(job.key)
    if not valid(s) or s:GetAddress()~=job.addr or classPath(s)~="/Script/VOS_Product.VGBTS_UpdateAim" then
        if not job.tree and not reportedMiss then
            reportedMiss=true
            aimLog("runtime lookup missed "..job.key)
        end
        return false
    end
    local tree=s.TreeAsset
    if not valid(tree) then
        job.wait=(job.wait or 0)+1
        return job.wait<5
    end
    local key=path(tree)
    local stock=aimTrees[key]
    if not stock or (job.tree and job.tree~=key) then return false end
    local owner=s:GetOuter()
    if not valid(owner) or classPath(owner)~="/Script/AIModule.BehaviorTreeManager" then
        aimLog("unexpected service owner "..job.key)
        return false
    end
    local current=s.Interval
    local expected=job.interval or stock
    if not close(current,expected) then
        aimLog("interval conflict "..job.key.." value="..tostring(current))
        return false
    end
    local compatible=close(s.RandomDeviation,0) and close(s.m_homing_rate,0)
    local enable=high and compatible
    local desired=enable and interval30 or stock
    if not close(current,desired) then
        local ok=pcall(function()
            s.Interval=desired
            assert(close(s.Interval,desired))
        end)
        if not ok then
            if enable then pcall(function() s.Interval=current end) end
            aimLog("interval write failed "..job.key)
            return job.active==true
        end
    end
    job.tree,job.active,job.interval=key,enable,desired
    return compatible
end
local function syncAimServices(now)
    local enable=measuredFPS>31
    for i=#services,1,-1 do
        local job=services[i]
        if now>=job.due or (job.tree and job.active~=enable and job.requested~=enable) then
            job.due,job.requested=now+0.5,enable
            local ok,keep=pcall(syncService,job,enable)
            job.checked=ok and keep and job.tree~=nil
            if not ok then aimLog("service error "..tostring(keep)) end
            if (not ok and not job.active) or (ok and not keep) then table.remove(services,i) end
        end
    end
end

-- Only controllers delivered by the VGAIController subscription are eligible.
-- Discover one loadout per frame. Native code revalidates possession each tick.
local controllers,cursor={},0
local light,reported,failed=nil,{},false
local lightClass="/Game/Product/Character/Enemy/EN/EN012/BC_EN012_A_WHG_01.BC_EN012_A_WHG_01_C"
local function watchAI(c)
    local key=path(c)
    if not key or not key:find("PersistentLevel.",1,true) then return end
    for i,job in ipairs(controllers) do
        if job.key==key then
            if job.addr==c:GetAddress() then return end
            table.remove(controllers,i)
            break
        end
    end
    if #controllers<128 then
        controllers[#controllers+1]={key=key,addr=c:GetAddress(),due=os.clock()+0.1}
    end
end
local function resolveController(job)
    local c=StaticFindObject(job.key)
    if not valid(c) or c:GetAddress()~=job.addr then return end
    return c
end
local function inspectController(job,now)
    local c=resolveController(job)
    if not c then return false end
    local pawn=c.Pawn
    if not valid(pawn) or pawn:IsPlayerControlled()~=false then return true end
    local cls=classPath(pawn)
    if not cls:find("/Game/Product/Character/",1,true) then return true end
    if not light and cls==lightClass and valid(pawn.m_ai_team) and not pawn.m_ai_team:IsPlayerTeam() then
        local target=c.m_current_target
        if not valid(target) then target=c:GetCurrentTarget() end
        if valid(target) and target:IsPlayerControlled() then
            light={job=job,pawn=pawn:GetAddress(),target=target:GetAddress(),last=now,scale={armed=0}}
        end
    end
    return true,c:GetAddress(),pawn:GetAddress(),cls
end
local function updateLight(p,now)
    local c=resolveController(p.job)
    local pawn=c and c.Pawn
    if not valid(pawn) or pawn:GetAddress()~=p.pawn or pawn:IsPlayerControlled()~=false then return false end
    local target=c.m_current_target
    if not valid(target) then target=c:GetCurrentTarget() end
    if not valid(target) or target:GetAddress()~=p.target or not target:IsPlayerControlled() then return false end
    local dt=now-p.last
    if dt<0 or dt>.15 then return false end
    if dt==0 then return true end
    local comp=pawn.m_action_component
    if not valid(comp) then return false end
    local fire=comp:HasActionState(13)
    local onset=fire and p.wasFire==false
    local air=comp:HasActionState(6) or comp:HasActionState(7) or comp:HasActionState(8)
    local v={}
    pawn:GetAimInterest(v)
    lastLight=now
    paceLight(p,c,pawn,comp,p.scale,now,dt,air,fire,onset)
    sampleInterest(p,pawn,now,dt,air,onset,v,target:K2_GetActorLocation())
    p.wasFire,p.last=fire,now
    return true
end
local function aimTick(now)
    local controller,pawn,cls
    if cursor<1 or cursor>#controllers then cursor=#controllers end
    local job=controllers[cursor]
    if job and now>=job.due then
        job.due=now+0.4
        local ok,keep,a,b,name=pcall(inspectController,job,now)
        if not ok or not keep then table.remove(controllers,cursor)
        else controller,pawn,cls=a,b,name end
    end
    cursor=cursor-1
    if SyncAIProjectiles and not failed then
        local ok,n=pcall(SyncAIProjectiles,controller or 0,pawn or 0,math.floor(measuredFPS+0.5))
        if not ok or n<0 then
            failed=true
            aimLog("AI projectile pacing unavailable for this build")
        elseif n>0 and cls and not reported[cls] then
            reported[cls]=true
            aimLog("AI projectile timing enabled for "..cls)
        end
    end
    if light then
        local ok,keep=pcall(updateLight,light,now)
        if not ok or not keep then
            finishInterest(light)
            light.job.repeatGate=nil
            light=nil
        end
    end
end

local function spawnedBoss(obj)
    pcall(watchAI,obj)
    local name=path(obj)
    if not name or not name:find("PersistentLevel.",1,true) then return end
    local profile=bossProfiles[classPath(obj)]
    if not profile then return end
    local now=os.clock()
    boss={profile=profile,name=name,addr=obj:GetAddress(),due=now+0.25,expires=now+6}
end

local function readAction(comp)
    local id,finished=-1,false
    comp.m_actions:ForEach(function(_,param)
        local slot=param:get()
        local asset=slot.action
        if valid(asset) and asset.layer_index==0 then
            id,finished=asset.action_id,slot.is_anim_finished
        end
    end)
    return id,finished
end
-- Add only the missing time for the observed transition. Never delay a direct combo.
local hold
local function releaseBrain(h)
    local c=StaticFindObject(h.controller)
    local brain=valid(c) and c.BrainComponent
    if not valid(brain) or brain:GetAddress()~=h.address then
        brain=StaticFindObject(h.path)
    end
    if not valid(brain) or brain:GetAddress()~=h.address or path(brain)~=h.path then
        return false
    end
    if not brain:IsComponentTickEnabled() then brain:SetComponentTickEnabled(true) end
    return brain:IsComponentTickEnabled()
end

-- Independent of the boss lifetime, including possession changes and errors.
local function serviceHold(now)
    local h=hold
    if not h then return end
    if boss==h.owner and not h.cancel and now<h.due then return end
    local ok,resumed=pcall(releaseBrain,h)
    if ok and resumed then
        hold=nil
    else
        h.retries=h.retries+1
        if h.retries>=5 then
            hold=nil
        end
    end
end

local function checkTransition(p,c,pawn,now,id,move,normalRun,targetId,distance,dt,recovery,calm)
    if hold then
        if hold.owner==p and (not valid(c.BrainComponent) or c.BrainComponent:GetAddress()~=hold.address
            or targetId~=hold.target or move~="0" or id<0 or id>5
            or (hold.recovery and (id~=0 or not calm))
            or (not p.profile.recovery and not calm)
            or pawn.m_team_id~=3 or pawn.m_ai_team:IsPlayerTeam()~=false) then
            hold.cancel=true
        end
        return
    end
    if move~="0" or targetId==0 or targetId~=p.target
        or measuredFPS<=40 or dt<=0 or dt>0.04
        or pawn.m_team_id~=3 or pawn.m_ai_team:IsPlayerTeam()~=false then return end
    local arrival=p.move=="3" and normalRun and id==5 and p.lastId==5
        and p.motion=="moving" and distance>=0 and distance<=850
    if not arrival and not recovery then return end
    local brain=c.BrainComponent
    if not valid(brain) or not brain:IsComponentTickEnabled()
        or brain:GetComponentTickInterval()~=0 then return end
    local key=path(brain)
    if not key then return end
    local extra=recovery and (12/30-12/measuredFPS) or (4/30-5/measuredFPS)
    if extra<0.5/measuredFPS then return end
    -- Record recovery information before calling the setter.
    hold={owner=p,recovery=recovery,controller=p.name,address=brain:GetAddress(),path=key,target=targetId,
        due=now+extra-0.5/measuredFPS,retries=0}
    brain:SetComponentTickEnabled(false)
    assert(not brain:IsComponentTickEnabled(),"BO008 tree remained enabled")
end

-- Use the native clock result to
-- exclude the existing arrival and recovery holds for this controller.
-- BO008_01 can retain secondary state 1 across normal actions 1-5.
-- Its special movement uses a separate primary sequence (9).
local function normalSecondary(profile,value)
    return value==0 or (profile.clockVariant=="01" and value==1)
end

local function updateBossClock(p,c,pawn,now,id,finished,move,targetId,arrival,completed,board)
    if not ArmBO008Clock12 or p.reject or not p.profile.clockVariant or hold or pawn.m_team_id~=3
        or pawn.m_ai_team:IsPlayerTeam()~=false then return false end
    local brain=c.BrainComponent
    if not valid(brain) or not brain:IsComponentTickEnabled()
        or brain:GetComponentTickInterval()~=0 then return false end
    -- Drop partial measurements across loading stalls or a clock reset.
    if p.sampleTime and (now-p.sampleTime>0.2 or now<p.sampleTime) then
        p.transition,p.sampleTime=nil,nil
    end
    local pending=p.transition
    local left,choice=0,0
    if pending and pending.kind=="recovery" and not pending.nav and id==0 and move=="0"
        and targetId~=0 and targetId==pending.target and now>=pending.time
        and board:GetValueAsBool(FName("AngryMode"))==false then
        if normalSecondary(p.profile,board:GetValueAsInt(FName("ActionSequence2"))) then
            choice=board:GetValueAsInt(FName("ActionSequence"))
            pending.choice=choice
        end
        -- Butcher's extra EQS movement (9) and unverified states have
        -- no measured recovery target. Keep the base clock on those paths.
        if p.profile.clockVariant=="00" or (choice>=1 and choice<=5) then
            left=math.max(0,math.floor(400000-(now-pending.time)*1000000+0.5))
        end
    end
    local arrivalUs,expected,swingUs=0,-1,0
    if pending and pending.paceArrival then
        if id<0 or id>5 or move~="0" or targetId~=pending.target
            or now<pending.time or now-pending.time>=6/30 or measuredFPS<=40
            or board:GetValueAsBool(FName("AngryMode"))~=false then
            pending.paceArrival=false
        else
            arrivalUs=math.max(0,math.floor((5/30-(now-pending.time))*1000000+0.5))
            swingUs=math.floor((6/30-(now-pending.time))*1000000+0.5)
            expected=pending.passed+2
        end
    end
    local ticks,slots,delayed,passed,urgent,calls,matches,foreign,skipped,parallel,arrivalSlots,hits,followSlots,lastChoice,preHits,preSlots,prior,swingStarts,swingFrames=
        ArmBO008Clock12(brain:GetAddress(),left,arrivalUs,expected,choice,swingUs)
    swingStarts,swingFrames=swingStarts or 0,swingFrames or 0
    preHits,preSlots,prior=preHits or 0,preSlots or 0,prior or 0
    hits,followSlots,lastChoice=hits or 0,followSlots or 0,lastChoice or 0
    arrivalSlots=arrivalSlots or 0
    skipped,parallel=skipped or 0,parallel or 0
    if not ticks then
        if not p.reject then print("[HighFPSFix] native rejected, using previous timing\n") end
        p.reject=true
        return false
    end
    if p.clockBrain~=brain:GetAddress() then
        p.clockBrain=brain:GetAddress()
        p.clockStart,p.nextReport,p.clockTicks=now,now+1,ticks
        p.alive,p.transition,p.lastProgress=nil,nil,nil
        p.sampleTime=nil
    end
    if ticks>p.clockTicks then p.lastProgress=now end
    p.clockTicks=ticks
    local alive=p.lastProgress~=nil and now-p.lastProgress<0.25
    -- Keep observing even if the pawn was possessed before its first tick.
    if not alive then p.transition,p.sampleTime=nil,nil return false end
    local transition=p.transition
    if transition and (targetId~=transition.target or now-transition.time>2.5 or now<transition.time
        or board:GetValueAsBool(FName("AngryMode"))~=false) then
        transition=nil
        p.transition=nil
    end
    if transition then
        if passed>transition.lastPass then
            transition.first=transition.first or now
            transition.lastPass=passed
            if #transition.stages<14 then
                transition.stages[#transition.stages+1]=("%.0f"):format((now-transition.time)*1000)
            end
        end
        if urgent>transition.urgent or parallel>transition.parallel then transition.paceArrival=false end
        local attack=id>=600 and id<=609
        if not transition.nav and move=="3" then transition.nav=now end
        if (transition.kind=="arrival" and attack) or (transition.kind=="recovery" and id~=0) then
            p.transition=nil
        elseif id<0 or id>5 then p.transition=nil end
    end
    if p.sampleTime and (arrival or completed) and targetId~=0 and targetId==p.target
        and board:GetValueAsBool(FName("AngryMode"))==false then
        -- Recovery starts at the finished attack sample, one frame before idle.
        local startSecondary=board:GetValueAsInt(FName("ActionSequence2"))
        local pace=false
        if arrival and measuredFPS>40 and p.motion=="moving"
            and board:GetValueAsInt(FName("ActionSequence"))==1
            and normalSecondary(p.profile,startSecondary)
            and board:GetValueAsBool(FName("RunMove"))==true then
            local target=board:GetValueAsObject(FName("AttackTargetActor"))
            if not valid(target) then target=c.m_current_target end
            if valid(target) and target:GetAddress()==targetId then
                local a,b=pawn:K2_GetActorLocation(),target:K2_GetActorLocation()
                pace=(a.X-b.X)^2+(a.Y-b.Y)^2<=850^2
            end
        end
        p.transition={startSecondary=startSecondary,swingStarts=swingStarts,swingFrames=swingFrames,preHits=preHits,preSlots=preSlots,fromId=p.lastId,hits=hits,followSlots=followSlots,eligible=pace,paceArrival=pace,arrivalSlots=arrivalSlots,stages={},lastPass=passed,startHz=measuredFPS,skipped=skipped,parallel=parallel,kind=arrival and "arrival" or "recovery",target=targetId,
            time=completed and p.sampleTime or now,ticks=completed and p.sampleTicks or ticks,
            slots=completed and p.sampleSlots or slots,delayed=completed and p.sampleDelayed or delayed,
            passed=completed and p.samplePassed or passed,urgent=completed and p.sampleUrgent or urgent}
    end
    p.sampleTime,p.sampleTicks,p.sampleSlots,p.sampleDelayed,p.samplePassed,p.sampleUrgent=now,ticks,slots,delayed,passed,urgent
    return true
end


local function sampleBoss(p,now)
    if now<p.due then return end
    local c=StaticFindObject(p.name)
    if not valid(c) or c:GetAddress()~=p.addr then return "controller gone" end
    local pawn=c.Pawn
    if not valid(pawn) or not valid(pawn.m_ai_team) or not valid(pawn.m_action_component)
        or pawn.m_team_id==0 then
        if p.pawn or now>=p.expires then return "not possessed" end
        p.due=now+0.25
        return
    end
    if not p.pawn then
        if classPath(pawn)~=p.profile.pawn or pawn.m_team_id~=3 or pawn.m_ai_team:IsPlayerTeam()~=false then
            return "unmatched pawn or team"
        end
        p.pawn=pawn:GetAddress()
    end
    if pawn:GetAddress()~=p.pawn then return "pawn changed" end
    local dt=now-(p.prev or now)
    if dt>0.2 or dt<0 then
        p.motion,p.lastId,p.move,p.target=nil,nil,nil,nil
    end
    p.prev=now
    local board=c.m_bb_component
    if not valid(board) then
        if hold and hold.owner==p then hold.cancel=true end
        p.lastId,p.move,p.target=nil,nil,nil
        return
    end
    local target=board:GetValueAsObject(FName("AttackTargetActor"))
    if not valid(target) then target=c.m_current_target end
    local targetId=valid(target) and target:GetAddress() or 0
    local pos=pawn:K2_GetActorLocation()
    local id,finished=readAction(pawn.m_action_component)
    local move=tostring(c:GetMoveStatus())
    local speed=-1
    if p.x and dt>0 and dt<=0.2 then
        speed=math.sqrt((pos.X-p.x)^2+(pos.Y-p.y)^2)/dt
    end
    p.x,p.y=pos.X,pos.Y
    local motion=speed<0 and "unknown" or (speed>=20 and "moving" or "still")
    local arrival=p.move=="3" and move=="0" and id==5 and p.lastId==5
    local completed=id==0 and p.lastId and p.lastId>=600 and p.lastId<=609
        and p.finished==true and p.move=="0" and move=="0" and motion=="still"
    local paced=updateBossClock(p,c,pawn,now,id,finished,move,targetId,arrival,completed,board)
    completed=completed and p.profile.recovery
    if not paced and (hold or arrival or completed) then
        local calm=board:GetValueAsBool(FName("AngryMode"))==false
        local normalRun=arrival and calm and board:GetValueAsInt(FName("ActionSequence"))==1
            and board:GetValueAsInt(FName("ActionSequence2"))==0 and board:GetValueAsBool(FName("RunMove"))==true
        local distance=-1
        if normalRun and targetId~=0 then
            local other=target:K2_GetActorLocation()
            distance=math.sqrt((other.X-pos.X)^2+(other.Y-pos.Y)^2)
        end
        checkTransition(p,c,pawn,now,id,move,normalRun,targetId,distance,dt,completed and calm,calm)
    end
    p.lastId,p.motion,p.move,p.target,p.finished=id,motion,move,targetId,finished
end
pcall(NotifyOnNewObject,"/Script/VOS_Product.VGAIController",spawnedBoss)

local start,prev,frames=nil,nil,0
LoopInGameThreadAfterFrames(1,function()
    local now=os.clock()
    serviceHold(now)
    syncAimServices(now)
    if syncPress then syncPress(now) end
    if aimTick then
        local ok,err=pcall(aimTick,now)
        if not ok then
            aimLog("AI timing stopped "..tostring(err))
            aimTick=nil
        end
    end
    if #pendingFlights>0 then
        local jobs=pendingFlights
        pendingFlights={}
        for _,job in ipairs(jobs) do
            pcall(adjustFlight,job,now)
        end
    end
    if boss then
        local ok,result=pcall(sampleBoss,boss,now)
        if not ok or result then
            boss=nil
        end
    end
    if hold and (hold.cancel or hold.owner~=boss) then serviceHold(now) end
    if not prev or now<prev or now-prev>0.15 then
        start,frames=now,0
    else
        frames=frames+1
    end
    prev=now
    if now-start<0.5 then return end
    local fps=frames/(now-start)
    measuredFPS=fps
    start,frames=now,0
    -- Preserve the fraction remaining after 1/30 s. Allow small timing jitter at 30.
    local power=fps<=31 and 1 or 30/fps
    for _,spec in ipairs(profiles) do
        local changed=spec.active and (math.abs(power-spec.power)>spec.power*0.03
            or (power==1 and spec.power~=1))
        if not spec.stopped and (spec.pending or changed) then
            local success,err=pcall(update,spec,power)
            if not success then
                aimLog("skipped "..spec.name.." "..tostring(err))
            end
            if not success then
                spec.stopped=true
            end
        end
    end
end)

if not SyncAIProjectiles then aimLog("Native module unavailable. Check DecisionReader and UE4SS.") end
aimLog(("Loaded %d enemy action profiles"):format(#profiles))
