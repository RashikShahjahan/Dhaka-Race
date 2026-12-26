#pragma once
#include "LifeTypes.h"
#include <string_view>

namespace Dhaka
{
struct Scene;
namespace Food
{
// Same order as SERVINGS in models.py. The cup, pot and takeaway box keep
// their original IDs and hand pivots on the street and indoors.
enum Model
{
    EggRice = 560, MorogPolao, ChuiJhal, Kacchi, Tehari, RezalaPolao,
    Omelette, Paratha, Singara, Firni, Naru, Bakarkhani, Payesh, MilkToast,
    Lassi, Borhani, RiceSack, MilkCarton, BiscuitTin, DalRice
};
inline constexpr int First = EggRice, Last = DalRice;
inline constexpr V3 cupScale{1.75f, 1.75f, 1.75f};

int model(std::string_view product);
void atHome(Scene& scene);
void atCafe(Scene& scene, const Store& shop);
int groceries(Scene& scene, const Store& shop);
}
} // namespace Dhaka
