#pragma once
#include <cmath>
#include <algorithm>
#include <string_view>
namespace handgun {
constexpr bool fourRankVariant(std::wstring_view id){
    for(auto variant:{L"0000",L"0001",L"0002",L"0003",L"0104",L"0105",
                      L"0106",L"0207",L"0208",L"0209",L"0310"})
        if(id==variant) return true;
    return false;
}
// WSR03 and WHG02 both specify 225. Keep the rifle identity separate
// from the numeric rate so mismatched trigger data cannot enable bursts.
constexpr bool mebr(std::wstring_view path){
    constexpr std::wstring_view prefix=L"/Game/Product/Weapon/WSR/WSR03_";
    if(!path.starts_with(prefix)) return false;
    path.remove_prefix(prefix.size());
    if(path.size()!=34 || path.substr(2,11)!=L"/WPA_WSR03_" ||
       path.substr(17,11)!=L".WPA_WSR03_" || !path.ends_with(L"_C")) return false;
    auto id=path.substr(13,4);
    if(id.substr(0,2)!=path.substr(0,2) || path.substr(28,4)!=id) return false;
    return fourRankVariant(id);
}
constexpr std::wstring_view weaponCode(std::wstring_view path,std::wstring_view prefix){
    if(!path.starts_with(prefix)) return {};
    path.remove_prefix(prefix.size());
    // WHGxx_yy/WPA_WHGxx_yyzz.WPA_WHGxx_yyzz_C
    if(path.size()!=40 || path.substr(8,5)!=L"/WPA_" || path.substr(23,5)!=L".WPA_" ||
       !path.ends_with(L"_C")) return {};
    auto code=path.substr(13,10);
    if(code.substr(0,8)!=path.substr(0,8) || code!=path.substr(28,10)) return {};
    return code;
}
constexpr bool standardVariant(std::wstring_view id){
    for(auto variant:{L"0000",L"0001",L"0002",L"0103",L"0104",L"0105",
                      L"0206",L"0207",L"0208",L"0309",L"0310"})
        if(id==variant) return true;
    return false;
}
constexpr int dualPumpRate(std::wstring_view path){
    auto code=weaponCode(path,L"/Game/Product/Weapon/WSG/");
    if(code.starts_with(L"WSG01_") && standardVariant(code.substr(6))) return 66;
    if(code.starts_with(L"WSG02_") && fourRankVariant(code.substr(6))) return 78;
    return 0;
}
constexpr bool glNinja(std::wstring_view path){
    auto code=weaponCode(path,L"/Game/Product/Weapon/WLC/");
    if(!code.starts_with(L"WLC52_")) return false;
    for(auto id:{L"0000",L"0001",L"0002",L"0003",L"0004",L"0105",
                 L"0106",L"0107",L"0208",L"0209",L"0210"})
        if(code.substr(6)==id) return true;
    return false;
}
constexpr bool launcherRank(std::wstring_view id){
    for(auto rank:{L"0000",L"0001",L"0002",L"0003",L"0004",L"0005",
                   L"0106",L"0107",L"0108",L"0209",L"0210"})
        if(id==rank) return true;
    return false;
}
constexpr bool crimsonRoar(std::wstring_view path){
    auto code=weaponCode(path,L"/Game/Product/Weapon/WLC/");
    return code.starts_with(L"WLC53_") && launcherRank(code.substr(6));
}
// WLC01 carries only one round per launcher. Leave single-shot reloads alone.
constexpr bool dualOnlyLauncher(std::wstring_view path){
    auto code=weaponCode(path,L"/Game/Product/Weapon/WLC/");
    return code.starts_with(L"WLC01_") && fourRankVariant(code.substr(6));
}
constexpr bool isWG3Semi(std::wstring_view path){
    auto code=weaponCode(path,L"/Game/Product/Weapon/WLC/");
    if(code.starts_with(L"WLC00_")) return standardVariant(code.substr(6));
    if(code.starts_with(L"WLC04_")){
        for(auto id:{L"0001",L"0002",L"0003",L"0207",L"0208",L"0209"})
            if(code.substr(6)==id) return true;
        return false;
    }
    return code.starts_with(L"WLC51_") && (fourRankVariant(code.substr(6)) || code==L"WLC51_0510");
}
constexpr int wg1Rate(std::wstring_view path){
    auto rifle=weaponCode(path,L"/Game/Product/Weapon/WAS/");
    if(rifle.starts_with(L"WAS51_") && standardVariant(rifle.substr(6))) return 250;
    if(glNinja(path)) return 158;
    if(mebr(path)) return 225;
    const auto launcher=weaponCode(path,L"/Game/Product/Weapon/WLC/");
    if(launcher.starts_with(L"WLC05_") && launcherRank(launcher.substr(6)))
        return launcher==L"WLC05_0000" ? 120 : 105;
    if(launcher.starts_with(L"WLC02_")){
        for(auto id:{L"0000",L"0001",L"0002",L"0003",L"0004",L"0105",
                     L"0106",L"0107",L"0208",L"0209",L"0210",L"0510"})
            if(launcher.substr(6)==id) return 60;
    }
    if(launcher.starts_with(L"WLC03_") && fourRankVariant(launcher.substr(6))) return 60;
    auto code=weaponCode(path,L"/Game/Product/Weapon/WSR/");
    if(code.starts_with(L"WSR02_") && fourRankVariant(code.substr(6))) return 195;
    if(code.starts_with(L"WSR51_") && standardVariant(code.substr(6))) return 160;
    auto shotgun=weaponCode(path,L"/Game/Product/Weapon/WSG/");
    if(shotgun.starts_with(L"WSG51_") && standardVariant(shotgun.substr(6))) return 150;
    if(shotgun.starts_with(L"WSG52_")){
        for(auto id:{L"0000",L"0001",L"0002",L"0003",L"0004",L"0005",
                     L"0106",L"0107",L"0108",L"0209",L"0210"})
            if(shotgun.substr(6)==id) return 110;
    }
    if(shotgun.starts_with(L"WSG00_") &&
       (fourRankVariant(shotgun.substr(6)) || shotgun==L"WSG00_0510")) return 158;
    return 0;
}
constexpr bool miasmaEdge(std::wstring_view path){
    auto code=weaponCode(path,L"/Game/Product/Weapon/WHG/");
    return code==L"WHG06_0208" || code==L"WHG06_0209" || code==L"WHG06_0210";
}
constexpr bool miasma(std::wstring_view path){
    auto code=weaponCode(path,L"/Game/Product/Weapon/WHG/");
    if(!code.starts_with(L"WHG06_")) return false;
    for(auto id:{L"0002",L"0003",L"0004",L"0105",L"0106",L"0107",L"0208",L"0209",L"0210"})
        if(code.substr(6)==id) return true;
    return false;
}
constexpr int rate(std::wstring_view path){
    auto code=weaponCode(path,L"/Game/Product/Weapon/WHG/");
    if(code.empty()) return 0;
    if(code==L"WHG04_0510") return 240; // Long Stroke Type Z
    auto id=code.substr(6);
    if(miasma(path)) return 360;
    if(code.starts_with(L"WHG07_")){
        for(auto variant:{L"0000",L"0001",L"0002",L"0003",L"0004",L"0005",
                          L"0106",L"0107",L"0108",L"0209",L"0210"})
            if(id==variant) return 112;
    }
    // Kusanagi, Asuka, Shigure and Kamui share both three-round actions.
    if(code.starts_with(L"WHG02_") && standardVariant(id)) return 225;
    // Prosti, Doverie and Prochnost start at 0001 in the weapon table.
    if(code.starts_with(L"WHG05_") && id!=L"0000" && fourRankVariant(id)) return 360;
    if(code.starts_with(L"WHG01_")){ // SPB Night Sky
        if(standardVariant(id)) return 341;
    }
    // Long Stroke and Betelgeuse share the same standard upgrade numbers.
    if(code.starts_with(L"WHG04_") || code.starts_with(L"WHG52_")){
        if(fourRankVariant(id)) return code.starts_with(L"WHG04_") ? 240 : 270;
    }
    return 0;
}
// Account for the three observed processing frames and the native cooldown's
// whole-frame rounding. Only defer completion after a confirmed fire action.
constexpr int burstGaps(bool wg1,int rpm){
    if(wg1) return rpm==160 ? 1 : rpm==250 ? 2 : 0;
    if(rpm==90) return 1;
    return rpm==225 ? 2 : 0;
}
// Only called with rates from the exact weapon class allowlist.
// Missing 240 Hz updates per shot relative to the measured 30 Hz cycle.
constexpr int dualPistolFrames(int rate){
    switch(rate){
        case 360: return 48-24; // Prochnost and Miasma
        case 112: return 96-68; // HG Kuroneko, 400 ms vs 283.3 ms
        case 341: return 48-25; // SPB Night Sky
        case 240: return 56-34; // Long Stroke
        case 270: return 56-30; // Betelgeuse
        default: return 0;
    }
}
constexpr bool dualPistol(int rate){return dualPistolFrames(rate)!=0;}
// WG3 semi-auto launchers and Crimson Roar share the launcher-specific WG5 action.
constexpr std::wstring_view dualFirePath(bool dual,int rate){
    if(!dual) return {};
    if(rate==90) return L"/Game/Product/Character/Human/Common/Action/WLC_R/ACT_AF1_WLC_WG5_R_Fire.ACT_AF1_WLC_WG5_R_Fire";
    return L"/Game/Product/Character/Human/Common/Action/WHG/ACT_AF1_WHG_WG5_Fire.ACT_AF1_WHG_WG5_Fire";
}
constexpr bool supportsDualBurst(bool wg1,int rate){
    return wg1 ? rate==250 : (rate==225 || rate==90);
}
constexpr bool dualWG1(bool wg1,int rate){
    return wg1 && (rate==60 || rate==105 || rate==120 || rate==110 || rate==158 || rate==150);
}
constexpr bool dualPosture(int posture){return posture==3 || posture==4;}
struct RepeatWindow {
    int phase=-1,holds{};
    int edgeRemainder=37;
    double lastEdgeShot=-1;
    double lastBlastShot=-1;
    bool blastExtraFrame=false;
    double start=-1,deadline=-1;
    float residual{};
    // Kamui 30 Hz captures: 122.7 ms mean bullet gap, 613.75 ms
    // between burst starts. Measure the first gap to offset frame rounding.
    double burstStart=-1;
    int gaps{};
    bool armed{};
    float bullet(int state,int rpm,int trigger,int posture,double fps,double dt,
                 double now,float left,bool matched,bool wg1=false,bool dual=false){
        const int expected=burstGaps(wg1,rpm);
        if(state!=2 || !expected || trigger!=expected+2 || !matched ||
           (dual ? (!supportsDualBurst(wg1,rpm) || !dualPosture(posture)) : posture!=0) ||
           !(fps>=45 && fps<=500 && dt>0 && dt<.025)){
            burstStart=-1;return 0;
        }
        if(phase==0){
            gaps=0;armed=true;burstStart=now;
        }
        if(burstStart<0 || now<burstStart || now-burstStart>.3 || gaps>=expected) return 0;
        // A running timer can pass through 0.1 again. Require the previous
        // countdown to approach zero before accepting the next native reset.
        if(left>=0 && left<.05f) armed=true;
        if(!armed || left!=.1f) return 0;
        armed=false;
        ++gaps;
        // Al-Nassr at 30 Hz: ten pairs had 32 frames of total bullet spacing.
        // Bias by half a frame because the native timer fires on crossing zero.
        if(wg1 && rpm==160)return float(32./300.-.5/fps);
        // 30 Hz captures: Lupus 3063 ms over 26 gaps, Crimson 14 frames over four.
        // Dual captures at 30 Hz: 53 Lupus gaps and 12 Crimson Roar gaps.
        const double gap=rpm==250 ? (dual ? .12075 : 3.063/26) :
                         rpm==90 ? (dual ? .12217 : 14./120) :
                         dual ? .1204 : .1227;
        const double target=gaps*gap-(now-burstStart);
        return float(std::clamp(target-.5/fps,.100,.130));
    }
    // Some actions can enter with a small residual from the
    // preceding cooldown left. Never carry the mask into a fresh timer.
    bool sameCooldown(float left) const {return left>=0 && left<=residual;}
    bool step(int state,int rpm,int trigger,int posture,double fps,double dt,double now,
              bool fired,int recovering,float remaining,bool matchedAction,bool wg1=false,bool dual=false,bool edge=false,bool ninja=false,bool wg3Semi=false,
              bool blastSpear=false){
        const int prior=phase;
        phase=state;
        if(state!=2 && state!=3) burstStart=-1;
        if(state==3 && prior!=3){start=now;holds=0;deadline=-1;}
        // Burst fire waits in phase 2 for the native 100 ms bullet timer.
        // Only phase 2 -> 3 completes the burst. Never hold individual shots.
        const int expected=wg3Semi ? 0 : burstGaps(wg1,rpm);
        const bool burst=expected!=0;
        const bool entering=prior==(burst?2:0);
        const bool abaddon=wg1 && (rpm==105 || rpm==120);
        const bool supported=wg3Semi ? (!wg1 && rpm==90 && trigger==2) :
            abaddon ? trigger==2 :
            burst ? ((!dual || supportsDualBurst(wg1,rpm)) && trigger==expected+2) :
            dual ? (trigger==2 && (wg1 ? dualWG1(wg1,rpm) :
                                    (rpm==66 || rpm==78 || dualPistol(rpm)))) : wg1 ? ((rpm==225 || rpm==195 || rpm==158 || rpm==110 || rpm==60) && trigger==2) :
            trigger==2 && (rpm==360 || rpm==270 || rpm==240 || rpm==341 || rpm==112);
        // Require the native timer reset before changing Al-Nassr recovery.
        const bool pair=burst && expected==1;
        const bool lupus=burst && rpm==250;
        const bool longStroke=rpm==240;
        const bool dragon=wg1 && rpm==195;
        // GL Ninja uses the full 158-rate timer (15 frames at 30 Hz).
        const bool valkyrie=!dual && wg1 && rpm==158 && !ninja;
        // GL6 can repeat after 899 ms against a one-second RPM timer.
        // Accept a decreasing tail only, with room for one additional tick.
        const bool gl6=wg1 && rpm==60;
        // Shortest MK4 HUD interval was 346 ms against a 380 ms timer.
        // Allow one extra 240 Hz tick for the timer's start offset.
        if(entering) residual=recovering!=1 ? 0.f : gl6 && !dual ? .110f : abaddon && rpm==105 ? .070f : valkyrie ? .040f :
                              (longStroke || dragon) ? 1.f/30 : 0.f;
        if(((pair || lupus || (dual && burst)) && (burstStart<0 || gaps!=expected)) || state!=3 || !supported || (dual ? !dualPosture(posture) : posture!=0) ||
           !(fps>=45 && fps<=500 && dt>0 && dt<.025) ||
           !fired || (recovering!=0 && recovering!=1) || !sameCooldown(remaining) || !matchedAction){
            deadline=-1;return false;
        }
        residual=remaining;
        if(entering){
            const double hz=std::round(fps);
            // The burst counter is checked on the update after the final bullet.
            const int frames=burst ? 4 : 3;
            // The WSR02 family can repeat at 9 frames (300 ms) before its
            // 195-rate timer expires. The measured 30 Hz cycle is 12 frames.
            // MK4 repeats every 14 frames at 30 Hz, including processing.
            // Miasma at steady 240 Hz fits the standard semi-auto model:
            // 40 timer frames plus 3 processing frames, targeting 64 total.
            // Dual Holy Arrow and GL Ninja halve the timer before frame rounding.
            // At 30/240 Hz this gives 12/69 and 9/49 frames including processing.
            const double interval=dual && wg1 ? 30./rpm : valkyrie ? 11./30 : dragon ? .300 : 60./rpm;
            const double reference=(std::ceil(30*interval)+frames)/30.;
            const double native=(std::ceil(hz*interval)+frames)/hz;
            // Long Stroke repeats after 10 frames at 30 Hz, despite its
            // nominal 250 ms timer. At 240 Hz the measured gap is ~233 ms.
            // Interpolate the missing time by frame duration between caps.
            double delay=longStroke ? .100*(1./30-1./hz)/(1./30-1./240)
                                          : reference-native;
            // GL6 measured 30 frames at 30 Hz and 219 at 240 Hz.
            // Both fit 900 ms plus three updates. Only restore the missing
            // update time, independent of the preceding timer's remainder.
            if(gl6 && !dual) delay=3*(1./30-1./hz);
            // Abaddon lost 25 frames at 240 Hz. At 60 Hz a four-frame
            // hold averaged 635 ms vs 620.1 ms at 30 Hz, so hold three.
            // Dual GL6 averaged 516.4 ms at 240 Hz and 622.7 ms at 30 Hz,
            // close to single Abaddon. Use its measured compensation curve.
            if((abaddon && !dual) || (gl6 && dual)) delay=hz==60 ? 3./hz : 25./240*(1./30-1./hz)/(1./30-1./240);
            // WG5 halves the native RPM interval. Scale the observed
            // deficit by the frame time lost relative to 30 Hz.
            // Dual Abaddon and Deneb lost 100.9 and 99.7 ms at 240 Hz.
            // Dual Peacock averaged 317.4 ms at 30 Hz and 216.5 ms at
            // 240 Hz. Its 9/10-frame mix needs the same ~100 ms correction.
            if(dual && (abaddon || wg3Semi || (wg1 && rpm==150))){
                delay=.100*(1./30-1./hz)/(1./30-1./240);
                // Dual WLC01 has two shots. Alternate between firing sequences
                // so the extra frame doesn't always fall on the same hand.
                // Observed gaps: 0.43-0.47 s within a pair, >1.4 s on reload.
                if(wg3Semi && blastSpear && hz==60){
                    if(lastBlastShot<0 || now<lastBlastShot || now-lastBlastShot>.75)
                        blastExtraFrame=!blastExtraFrame;
                    lastBlastShot=now;
                    delay=(blastExtraFrame ? 4. : 3.)/hz;
                }
            }else if(dual && !burst && !wg1){
                const double highFrames=rpm==78 ? 17 : rpm==66 ? 21 : dualPistolFrames(rpm);
                delay=highFrames/240*(1./30-1./hz)/(1./30-1./240);
                // Dual Edge lost 23 frames over 74 intervals at 60 Hz.
                // Round cumulative compensation to whole updates, once per
                // confirmed shot. Restart after a pause or rate change.
                if(edge && rpm==360 && hz==60){
                    if(lastEdgeShot<0 || now<lastEdgeShot || now-lastEdgeShot>.35)
                        edgeRemainder=37;
                    lastEdgeShot=now;
                    edgeRemainder+=23;
                    delay=(3+edgeRemainder/74)/hz;
                    edgeRemainder%=74;
                }else lastEdgeShot=-1;
                // Honeycomb measured 29 and 57 frames with holds of 2 and 7.
                // Target 500 ms by interpolating the corrected holds between
                // measured caps. Preserve the existing curve above 240 Hz.
                if(rpm==78 && hz<240){
                    const double framesHeld=hz<=60 ? (hz-30)/10 :
                        hz<=120 ? std::lerp(3.,10.,(hz-60)/60) :
                                  std::lerp(10.,17.,(hz-120)/120);
                    delay=framesHeld/hz;
                }
            }
            // WSR02 starts its RPM timer one update after release. When the
            // next shot overlaps it, estimate the elapsed native portion from
            // that countdown. Sample once at entry, never extend a live hold.
            if((dragon || valkyrie) && remaining>0){
                const double elapsedNative=60./rpm-remaining+1./hz;
                delay=std::max(delay,reference-elapsedNative);
            }
            if(burst && burstStart>=0 && gaps==expected){
                const double elapsed=now-burstStart;
                // Phase 2 already includes the burst completion update.
                // Keep the original estimate on an interruption or hitch.
                // Dual Kamui halves the RPM timer, while the three
                // processing updates still run once per burst.
                const double cooldown=(std::ceil(hz*(dual ? 30. : 60.)/rpm)+3)/hz;
                if(lupus){
                    if(!(elapsed>=.19 && elapsed<=.30))return false;
                    // 43 recovery frames at 240 Hz, including three processing
                    // updates. Target 13 complete cycles in 6634 ms at 30 Hz.
                    // Dual uses the half-rate timer (32 recovery frames at 240 Hz).
                    delay=dual ? 12.367/26-elapsed-cooldown :
                                6.634/13-elapsed-(std::ceil(hz/6.)+3)/hz;
                }else if(pair && rpm==90){
                    if(!(elapsed>=.09 && elapsed<=.18))return false;
                    // Crimson Roar: 23 frames from second shot to next burst.
                    // Dual measured 5266 ms over nine cycles and typically 84
                    // recovery frames at 240 Hz, one more than the timer model.
                    delay=dual ? 5.266/9-elapsed-cooldown-1./hz : 23./30-cooldown;
                }else if(pair){
                    if(!(elapsed>=.09 && elapsed<=.18))return false;
                    // WSR51 already recovered in ~434 ms with the old 600 ms
                    // cycle estimate and 122.7 ms gap. Keep that hold independent
                    // of bullet spacing so shortening the gap shortens the cycle.
                    const double priorGap=std::round(.1227*hz)/hz;
                    delay=.600-priorGap-cooldown;
                }else if(elapsed>=.19 && elapsed<=.30){
                    // Dual 30 Hz capture: 13 burst starts apart over 6267 ms.
                    delay=(dual ? .4821 : .61375)-elapsed-cooldown;
                }else if(dual){
                    return false;
                }
            }
            deadline=start+std::clamp(delay,0.,burst?.13:(valkyrie || rpm==112 || (dual && wg1))?.125:.11)-.5/hz;
        }
        if(deadline<0 || now<start || now>=deadline){deadline=-1;return false;}
        ++holds;
        return true;
    }
};
}
