#pragma once
#include <string_view>
namespace light_types {
inline constexpr std::wstring_view lightType=L"/Game/Product/Character/Enemy/EN/EN012/BC_EN012_A_WHG_01.BC_EN012_A_WHG_01_C";
inline constexpr std::wstring_view baseLightType=L"/Game/Product/Character/Enemy/EN/EN012/BC_EN012_A_WHG.BC_EN012_A_WHG_C";
inline constexpr std::wstring_view coopLightType=L"/Game/Product/Asset/Quest/CoopEXQuest/Enemy/EXCoop02/BC_EN012_A_WHG_01_EX.BC_EN012_A_WHG_01_EX_C";
// Only these two blueprints use the verified Light aim correction.
constexpr bool aimCandidate(std::wstring_view cls){
    return cls==lightType || cls==coopLightType;
}
constexpr bool supported(std::wstring_view cls){
    return aimCandidate(cls) || cls==baseLightType;
}
constexpr bool inspect(std::wstring_view cls){
    return cls.starts_with(L"/Game/Product/Character/") || cls==coopLightType;
}
}
