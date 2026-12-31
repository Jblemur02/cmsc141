#include "FarLand.h"
#include <array>
#include <iterator>

// The land beyond the strait. Ridges, plains and coast are drawn by hand as lines; each region then wears that ground in its own way.
// Metres: x north, y east. Works of people, such as roads, yards and pads, are laid on top in FarPlan.cpp.
namespace ab
{
namespace
{
// ---- What is drawn by hand -------------------------------------------------------------------------------------------
/** A ridge, a valley or a plain: calm height, and how far the hills may rise and fall around it. */
struct Guide { float x, y, h, rough; };
struct Line { int n; const Guide* p; };
template <int N> constexpr Line Drawn(const Guide (&p)[N]) { return {N, p}; }
constexpr Guide kStrand[] = {{650.f, 2480.f, 1.f, 0.f}, {300.f, 2420.f, 1.f, 0.f}, {-150.f, 2440.f, 1.f, 0.f}, {-450.f, 2500.f, 1.2f, 0.f}};
constexpr Guide kMarsh[] = {{620.f, 2740.f, 1.2f, 0.f}, {250.f, 2740.f, 1.f, 0.f}, {-150.f, 2720.f, 1.1f, 0.f}, {-400.f, 2720.f, 1.6f, 0.f}};
constexpr Guide kMarshMid[] = {{600.f, 2600.f, 1.f, 0.f}, {250.f, 2600.f, 1.f, 0.f}, {-150.f, 2590.f, 1.f, 0.f}, {-420.f, 2610.f, 1.2f, 0.f}};
constexpr Guide kMarshEast[] = {{600.f, 2870.f, 1.6f, 0.f}, {250.f, 2880.f, 1.2f, 0.f}, {-150.f, 2860.f, 1.4f, 0.f}, {-380.f, 2840.f, 2.f, 0.f}};
constexpr Guide kMarshHead[] = {{560.f, 2980.f, 2.2f, 0.f}, {250.f, 3020.f, 1.4f, 0.f}, {-60.f, 2980.f, 2.f, 0.f}, {-300.f, 2930.f, 3.f, 1.f}};
constexpr Guide kPaddyFoot[] = {{640.f, 3180.f, 16.f, 1.f}, {430.f, 3210.f, 14.f, 1.f}, {260.f, 3230.f, 15.f, 1.f}, {80.f, 3220.f, 15.f, 1.f}, {-190.f, 3180.f, 18.f, 2.f}};
constexpr Guide kPaddyHead[] = {{640.f, 3380.f, 46.f, 6.f}, {420.f, 3400.f, 47.f, 4.f}, {260.f, 3400.f, 47.f, 3.f}, {90.f, 3400.f, 47.f, 4.f}, {-160.f, 3370.f, 48.f, 8.f}};
constexpr Guide kValley[] = {{230.f, 3620.f, 46.f, 8.f}, {150.f, 3800.f, 38.f, 10.f}, {110.f, 4000.f, 36.f, 10.f}, {180.f, 4250.f, 38.f, 10.f}, {100.f, 4500.f, 38.f, 9.f}, {80.f, 4750.f, 37.f, 6.f}, {80.f, 4980.f, 36.f, 4.f}};
constexpr Guide kNorthFells[] = {{780.f, 2600.f, 30.f, 10.f}, {860.f, 2850.f, 62.f, 20.f}, {770.f, 3130.f, 90.f, 30.f}, {660.f, 3430.f, 120.f, 42.f}, {580.f, 3730.f, 165.f, 62.f}, {510.f, 4030.f, 225.f, 85.f},
	{560.f, 4330.f, 205.f, 78.f}, {640.f, 4640.f, 150.f, 52.f}, {600.f, 4940.f, 120.f, 36.f}, {680.f, 5180.f, 120.f, 30.f}};
constexpr Guide kSouthFells[] = {{-530.f, 2620.f, 18.f, 8.f}, {-570.f, 2900.f, 52.f, 20.f}, {-520.f, 3180.f, 88.f, 32.f}, {-420.f, 3480.f, 124.f, 48.f}, {-330.f, 3780.f, 175.f, 70.f}, {-300.f, 4080.f, 222.f, 85.f},
	{-270.f, 4380.f, 175.f, 62.f}, {-340.f, 4680.f, 132.f, 38.f}, {-360.f, 4980.f, 122.f, 28.f}, {-430.f, 5230.f, 130.f, 30.f}};
constexpr Guide kOrchardShore[] = {{1100.f, 2620.f, 34.f, 8.f}, {1300.f, 2600.f, 24.f, 8.f}, {1560.f, 2620.f, 30.f, 8.f}, {1760.f, 2820.f, 44.f, 10.f}};
constexpr Guide kOrchardWest[] = {{1080.f, 2850.f, 66.f, 18.f}, {1300.f, 2920.f, 58.f, 14.f}, {1480.f, 2880.f, 84.f, 22.f}, {1720.f, 3060.f, 74.f, 16.f}};
constexpr Guide kOldCity[] = {{1290.f, 3400.f, 60.f, 3.f}, {1290.f, 3560.f, 61.f, 2.f}, {1290.f, 3720.f, 63.f, 3.f}};
constexpr Guide kOrchardHills[] = {{980.f, 3180.f, 84.f, 18.f}, {990.f, 3420.f, 98.f, 22.f}, {1040.f, 3740.f, 116.f, 26.f}, {1250.f, 3960.f, 108.f, 22.f}, {1540.f, 3860.f, 118.f, 22.f}, {1590.f, 3560.f, 104.f, 18.f}, {1540.f, 3300.f, 100.f, 18.f}, {1250.f, 3180.f, 78.f, 12.f}};
constexpr Guide kOrchardRim[] = {{1800.f, 3280.f, 66.f, 12.f}, {1800.f, 3560.f, 72.f, 14.f}, {1720.f, 3900.f, 92.f, 16.f}};
constexpr Guide kCliffTop[] = {{1700.f, 4180.f, 100.f, 14.f}, {1560.f, 4440.f, 108.f, 14.f}, {1540.f, 4700.f, 104.f, 12.f}, {1500.f, 4900.f, 92.f, 12.f}, {1580.f, 5100.f, 88.f, 10.f}};
constexpr Guide kMirrorDown[] = {{1080.f, 4200.f, 124.f, 26.f}, {1250.f, 4480.f, 92.f, 18.f}, {1240.f, 4850.f, 60.f, 10.f}, {1220.f, 5150.f, 44.f, 6.f}};
constexpr Guide kMirrorBack[] = {{960.f, 4560.f, 116.f, 26.f}, {980.f, 4920.f, 92.f, 20.f}, {980.f, 5260.f, 78.f, 16.f}, {1080.f, 5580.f, 70.f, 14.f}, {900.f, 5800.f, 74.f, 14.f}};
constexpr Guide kBowl[] = {{780.f, 5420.f, 136.f, 32.f}, {680.f, 5720.f, 128.f, 30.f}, {440.f, 5900.f, 96.f, 22.f}, {150.f, 5950.f, 74.f, 16.f}, {-160.f, 5920.f, 88.f, 20.f}, {-410.f, 5760.f, 124.f, 30.f}, {-510.f, 5500.f, 142.f, 34.f}};
constexpr Guide kLakeShore[] = {{440.f, 5150.f, 44.f, 3.f}, {560.f, 5450.f, 42.f, 3.f}, {430.f, 5740.f, 42.f, 3.f}, {150.f, 5850.f, 40.f, 3.f}, {-130.f, 5740.f, 42.f, 3.f}, {-250.f, 5450.f, 42.f, 3.f}, {-130.f, 5160.f, 44.f, 3.f}};
constexpr Guide kMarchHead[] = {{-600.f, 4330.f, 126.f, 28.f}, {-900.f, 4230.f, 98.f, 22.f}, {-1220.f, 4130.f, 70.f, 16.f}, {-1440.f, 4300.f, 78.f, 12.f}};
constexpr Guide kQuarryWest[] = {{-1300.f, 4480.f, 94.f, 8.f}, {-1000.f, 4440.f, 106.f, 6.f}, {-650.f, 4640.f, 116.f, 8.f}, {-620.f, 4900.f, 124.f, 14.f}, {-950.f, 4970.f, 108.f, 6.f}, {-1270.f, 4870.f, 92.f, 8.f}};
constexpr Guide kMarchEast[] = {{-660.f, 5120.f, 138.f, 24.f}, {-1000.f, 5200.f, 124.f, 26.f}, {-1300.f, 5180.f, 90.f, 16.f}, {-1500.f, 5400.f, 58.f, 14.f}};
constexpr Guide kMarchBack[] = {{-660.f, 5400.f, 152.f, 38.f}, {-900.f, 5580.f, 116.f, 32.f}, {-1200.f, 5620.f, 76.f, 22.f}, {-620.f, 5760.f, 112.f, 28.f}, {-900.f, 5820.f, 74.f, 18.f}};
constexpr Guide kShelf[] = {{-1780.f, 4180.f, 8.f, 1.f}, {-1800.f, 4500.f, 7.f, 1.f}, {-1780.f, 4800.f, 8.f, 1.f}, {-1700.f, 5060.f, 9.f, 1.f}};
constexpr Guide kScarp[] = {{-1590.f, 4180.f, 52.f, 8.f}, {-1600.f, 4480.f, 56.f, 6.f}, {-1590.f, 4780.f, 56.f, 6.f}, {-1530.f, 5060.f, 58.f, 8.f}};
constexpr Guide kPlaya[] = {{-1330.f, 3100.f, 26.f, 0.f}, {-1050.f, 3080.f, 26.f, 0.f}, {-1000.f, 3260.f, 26.f, 0.f}, {-1300.f, 3300.f, 26.f, 0.f}, {-1330.f, 3100.f, 26.f, 0.f}};
constexpr Guide kBazaar[] = {{-850.f, 3420.f, 44.f, 4.f}, {-1150.f, 3470.f, 36.f, 2.f}, {-1420.f, 3440.f, 35.f, 2.f}, {-1700.f, 3420.f, 28.f, 3.f}};
constexpr Guide kMesaland[] = {{-700.f, 3650.f, 78.f, 14.f}, {-920.f, 3780.f, 60.f, 6.f}, {-1200.f, 3740.f, 50.f, 4.f}, {-1480.f, 3720.f, 46.f, 4.f}, {-1760.f, 3700.f, 38.f, 5.f}, {-1500.f, 3960.f, 58.f, 8.f}, {-1050.f, 3980.f, 72.f, 10.f}, {-780.f, 3920.f, 92.f, 16.f}};
constexpr Guide kOchreShore[] = {{-760.f, 2620.f, 24.f, 5.f}, {-1000.f, 2640.f, 24.f, 3.f}, {-1330.f, 2640.f, 20.f, 3.f}, {-1650.f, 2640.f, 14.f, 2.f}, {-1780.f, 2900.f, 16.f, 2.f}, {-1740.f, 3180.f, 24.f, 3.f}};
constexpr Guide kOchreEast[] = {{-760.f, 2880.f, 40.f, 8.f}, {-720.f, 3180.f, 58.f, 12.f}, {-780.f, 3380.f, 60.f, 10.f}, {-1050.f, 2860.f, 30.f, 2.f}, {-1400.f, 2880.f, 26.f, 2.f}};
constexpr Line kGuides[] = {Drawn(kStrand), Drawn(kMarsh), Drawn(kMarshMid), Drawn(kMarshEast), Drawn(kMarshHead), Drawn(kPaddyFoot), Drawn(kPaddyHead), Drawn(kValley), Drawn(kNorthFells), Drawn(kSouthFells), Drawn(kOrchardShore), Drawn(kOrchardWest), Drawn(kOldCity),
	Drawn(kOrchardHills), Drawn(kOrchardRim), Drawn(kCliffTop), Drawn(kMirrorDown), Drawn(kMirrorBack), Drawn(kBowl), Drawn(kLakeShore), Drawn(kMarchHead), Drawn(kQuarryWest), Drawn(kMarchEast), Drawn(kMarchBack),
	Drawn(kShelf), Drawn(kScarp), Drawn(kPlaya), Drawn(kBazaar), Drawn(kMesaland), Drawn(kOchreShore), Drawn(kOchreEast)};

/** The outline, sunwise from the south-west. The last number is 0 for a beach and 1 for a cliff. */
struct Shore { float x, y, steep; };
constexpr Shore kCoast[] = {{-1890.f, 2650.f, 0.2f}, {-1790.f, 2550.f, 0.1f}, {-1620.f, 2500.f, 0.1f}, {-1460.f, 2540.f, 0.2f}, {-1330.f, 2620.f, 0.4f}, {-1190.f, 2570.f, 0.7f}, {-1020.f, 2520.f, 0.7f}, {-860.f, 2600.f, 0.6f}, {-700.f, 2700.f, 0.3f}, {-540.f, 2620.f, 0.1f},
	{-430.f, 2530.f, 0.f}, {-280.f, 2470.f, 0.f}, {-110.f, 2490.f, 0.f}, {40.f, 2450.f, 0.f}, {210.f, 2440.f, 0.f}, {380.f, 2470.f, 0.f}, {560.f, 2450.f, 0.f}, {700.f, 2530.f, 0.1f}, {800.f, 2630.f, 0.7f}, {900.f, 2710.f, 0.9f}, {1010.f, 2640.f, 1.f}, {1110.f, 2530.f, 1.f},
	{1250.f, 2570.f, 0.5f}, {1370.f, 2630.f, 0.2f}, {1490.f, 2620.f, 0.4f}, {1620.f, 2540.f, 0.8f}, {1770.f, 2500.f, 0.9f}, {1900.f, 2610.f, 0.9f}, {1950.f, 2780.f, 0.9f}, {1880.f, 2930.f, 0.7f}, {1790.f, 3070.f, 0.4f}, {1840.f, 3220.f, 0.6f}, {1930.f, 3330.f, 0.9f}, {1950.f, 3530.f, 1.f},
	{1880.f, 3720.f, 1.f}, {1790.f, 3850.f, 1.f}, {1850.f, 4010.f, 1.f}, {1880.f, 4140.f, 1.f}, {1770.f, 4250.f, 1.f}, {1650.f, 4330.f, 1.f}, {1680.f, 4460.f, 1.f}, {1580.f, 4590.f, 1.f}, {1660.f, 4720.f, 1.f}, {1720.f, 4800.f, 1.f}, {1610.f, 4890.f, 1.f}, {1580.f, 5010.f, 1.f},
	{1690.f, 5080.f, 1.f}, {1740.f, 5170.f, 1.f}, {1650.f, 5270.f, 0.6f}, {1640.f, 5420.f, 0.f}, {1600.f, 5560.f, 0.f}, {1500.f, 5650.f, 0.5f}, {1420.f, 5780.f, 1.f}, {1270.f, 5840.f, 1.f}, {1130.f, 5760.f, 1.f}, {1010.f, 5870.f, 1.f}, {860.f, 5970.f, 0.9f}, {690.f, 5920.f, 0.8f},
	{540.f, 6010.f, 0.9f}, {380.f, 6050.f, 0.8f}, {150.f, 6010.f, 0.7f}, {-60.f, 6050.f, 0.8f}, {-300.f, 6000.f, 0.9f}, {-480.f, 5900.f, 0.9f}, {-640.f, 5990.f, 1.f}, {-830.f, 6040.f, 1.f}, {-990.f, 5930.f, 0.8f}, {-1070.f, 5770.f, 0.6f}, {-1200.f, 5850.f, 0.8f}, {-1400.f, 5900.f, 0.8f},
	{-1560.f, 5790.f, 0.7f}, {-1590.f, 5620.f, 0.5f}, {-1500.f, 5480.f, 0.3f}, {-1620.f, 5370.f, 0.6f}, {-1780.f, 5330.f, 0.7f}, {-1840.f, 5180.f, 0.4f}, {-1830.f, 5000.f, 0.2f}, {-1930.f, 4800.f, 0.25f}, {-1950.f, 4580.f, 0.3f}, {-1920.f, 4380.f, 0.2f}, {-1940.f, 4230.f, 0.4f},
	{-1830.f, 4120.f, 0.6f}, {-1640.f, 4070.f, 0.7f}, {-1480.f, 4040.f, 0.4f}, {-1610.f, 3990.f, 0.6f}, {-1780.f, 3960.f, 0.8f}, {-1930.f, 3860.f, 0.8f}, {-1960.f, 3660.f, 0.7f}, {-1880.f, 3480.f, 0.5f}, {-1840.f, 3330.f, 0.3f}, {-1930.f, 3180.f, 0.3f}, {-1970.f, 2960.f, 0.2f}, {-1950.f, 2740.f, 0.2f}};

/** Kinds of country. The first six are the regions in their own order, the last is the fells between them. */
enum : int { kDelta, kOchre, kMarch, kOrchard, kMirror, kLake, kFells, kLands };
/** Where each kind of country lies: circles whose edges blend. */
struct Seat { int land; float x, y, r; };
constexpr Seat kSeats[] = {{kDelta, 450.f, 2560.f, 300.f}, {kDelta, 0.f, 2620.f, 320.f}, {kDelta, 380.f, 2950.f, 300.f}, {kDelta, 0.f, 2980.f, 300.f}, {kDelta, 200.f, 3250.f, 260.f}, {kDelta, 520.f, 3230.f, 160.f}, {kDelta, -120.f, 3230.f, 140.f},
	{kOchre, -1200.f, 3200.f, 500.f}, {kOchre, -1600.f, 2850.f, 420.f}, {kOchre, -1000.f, 2750.f, 320.f}, {kOchre, -1550.f, 3650.f, 420.f}, {kOchre, -1000.f, 3700.f, 330.f},
	{kMarch, -950.f, 4700.f, 480.f}, {kMarch, -1550.f, 4600.f, 480.f}, {kMarch, -1400.f, 5150.f, 420.f}, {kMarch, -900.f, 5250.f, 260.f},
	{kOrchard, 1280.f, 3500.f, 480.f}, {kOrchard, 1450.f, 2950.f, 430.f}, {kOrchard, 1650.f, 3650.f, 320.f}, {kOrchard, 1150.f, 2750.f, 260.f},
	{kMirror, 1450.f, 4500.f, 420.f}, {kMirror, 1350.f, 5000.f, 400.f}, {kMirror, 1350.f, 5450.f, 330.f}, {kMirror, 1000.f, 5650.f, 200.f},
	{kLake, 150.f, 5450.f, 560.f},
	{kFells, 520.f, 3950.f, 460.f}, {kFells, -300.f, 4000.f, 460.f}, {kFells, 100.f, 4400.f, 460.f}, {kFells, 100.f, 3750.f, 300.f}, {kFells, 650.f, 4750.f, 300.f}, {kFells, -350.f, 4800.f, 260.f}, {kFells, -550.f, 3250.f, 200.f}, {kFells, 760.f, 3200.f, 180.f},
	{kFells, 700.f, 5650.f, 180.f}, {kFells, -650.f, 5650.f, 260.f}};

/** Running water: the way from the lake to the sluice gorge, then three arms through the reeds. `wall` is how steeply the banks rise. */
struct Stream { float x, y, level, half, wall; };
constexpr Stream kRiver[] = {{120.f, 5200.f, 28.f, 30.f, 0.5f}, {90.f, 5060.f, 28.f, 22.f, 0.5f}, {40.f, 4900.f, 27.2f, 16.f, 0.5f}, {110.f, 4740.f, 26.4f, 15.f, 0.5f}, {60.f, 4580.f, 25.4f, 15.f, 0.6f}, {150.f, 4420.f, 24.6f, 15.f, 0.8f}, {210.f, 4260.f, 23.6f, 15.f, 0.8f},
	{150.f, 4080.f, 22.4f, 14.f, 0.7f}, {60.f, 3930.f, 21.2f, 14.f, 0.6f}, {110.f, 3780.f, 19.8f, 14.f, 0.7f}, {210.f, 3660.f, 18.f, 13.f, 1.1f}, {230.f, 3540.f, 15.5f, 12.f, 1.8f}, {290.f, 3430.f, 11.f, 11.f, 2.6f}, {262.f, 3330.f, 7.f, 11.f, 2.6f},
	{275.f, 3240.f, 3.2f, 12.f, 1.8f}, {260.f, 3160.f, 0.9f, 15.f, 0.6f}, {250.f, 3070.f, 0.f, 18.f, 0.2f}};
constexpr Stream kArmNorth[] = {{250.f, 3070.f, 0.f, 18.f, 0.f}, {340.f, 2960.f, 0.f, 15.f, 0.f}, {310.f, 2820.f, 0.f, 14.f, 0.f}, {430.f, 2690.f, 0.f, 15.f, 0.f}, {470.f, 2540.f, 0.f, 17.f, 0.f}, {560.f, 2380.f, 0.f, 24.f, 0.f}};
constexpr Stream kArmMiddle[] = {{250.f, 3070.f, 0.f, 18.f, 0.f}, {170.f, 2950.f, 0.f, 15.f, 0.f}, {215.f, 2800.f, 0.f, 13.f, 0.f}, {110.f, 2640.f, 0.f, 14.f, 0.f}, {165.f, 2500.f, 0.f, 17.f, 0.f}, {120.f, 2340.f, 0.f, 26.f, 0.f}};
constexpr Stream kArmSouth[] = {{170.f, 2950.f, 0.f, 13.f, 0.f}, {20.f, 2870.f, 0.f, 12.f, 0.f}, {-80.f, 2730.f, 0.f, 12.f, 0.f}, {-50.f, 2600.f, 0.f, 14.f, 0.f}, {-210.f, 2490.f, 0.f, 16.f, 0.f}, {-270.f, 2360.f, 0.f, 24.f, 0.f}};
/** The fault through the quarry, from the lava shelf inland. `level` is its floor. */
constexpr Stream kFault[] = {{-1980.f, 4370.f, 0.5f, 24.f, 0.f}, {-1800.f, 4430.f, 2.6f, 20.f, 0.f}, {-1620.f, 4500.f, 5.f, 16.f, 0.f}, {-1440.f, 4540.f, 7.f, 15.f, 0.f}, {-1270.f, 4620.f, 9.f, 13.f, 0.f}, {-1100.f, 4645.f, 10.f, 14.f, 0.f}, {-950.f, 4715.f, 11.f, 14.f, 0.f},
	{-800.f, 4755.f, 13.f, 13.f, 0.f}, {-640.f, 4850.f, 18.f, 12.f, 0.f}, {-510.f, 4890.f, 30.f, 10.f, 0.f}, {-400.f, 4980.f, 56.f, 8.f, 0.f}, {-330.f, 5040.f, 92.f, 5.f, 0.f}};
/** The dry river. It has not run since the salt came. */
constexpr Stream kWadi[] = {{-640.f, 3560.f, 74.f, 5.f, 0.f}, {-790.f, 3560.f, 58.f, 8.f, 0.f}, {-930.f, 3650.f, 50.f, 11.f, 0.f}, {-1090.f, 3590.f, 42.f, 13.f, 0.f}, {-1270.f, 3630.f, 38.f, 14.f, 0.f}, {-1410.f, 3530.f, 33.f, 15.f, 0.f}, {-1570.f, 3500.f, 27.f, 16.f, 0.f},
	{-1640.f, 3320.f, 21.f, 17.f, 0.f}, {-1590.f, 3130.f, 17.f, 18.f, 0.f}, {-1700.f, 2980.f, 12.f, 19.f, 0.f}, {-1770.f, 2800.f, 7.f, 20.f, 0.f}, {-1830.f, 2620.f, 2.4f, 24.f, 0.f}, {-1900.f, 2460.f, -2.f, 34.f, 0.f}};

/** Flat-topped rock: mesas and buttes inland, stacks in the sea. `top` is the height of the cap above the sea. */
struct Block { float x, y, rx, ry, turn, top; };
constexpr Block kMesas[] = {{-1480.f, 3790.f, 100.f, 62.f, 25.f, 118.f}, {-1700.f, 3560.f, 62.f, 44.f, -30.f, 84.f}, {-1240.f, 3800.f, 92.f, 58.f, 70.f, 124.f}, {-1000.f, 3850.f, 66.f, 46.f, 10.f, 118.f}, {-900.f, 3480.f, 62.f, 40.f, 45.f, 92.f}, {-1640.f, 3860.f, 60.f, 48.f, 0.f, 96.f},
	{-1470.f, 3380.f, 40.f, 30.f, 60.f, 72.f}, {-760.f, 3010.f, 72.f, 46.f, 30.f, 86.f}, {-1080.f, 2740.f, 46.f, 32.f, 5.f, 58.f}, {-1240.f, 3490.f, 20.f, 16.f, 0.f, 66.f}, {-1040.f, 3480.f, 16.f, 13.f, 40.f, 58.f}, {-1330.f, 3700.f, 18.f, 15.f, 20.f, 82.f}, {-880.f, 3140.f, 24.f, 18.f, 80.f, 60.f},
	{-1600.f, 3240.f, 1.f, 1.f, 0.f, -20.f}};
constexpr Block kStacks[] = {{1790.f, 4420.f, 22.f, 16.f, 30.f, 74.f}, {1740.f, 4500.f, 13.f, 11.f, 0.f, 46.f}, {1830.f, 4560.f, 16.f, 12.f, 60.f, 58.f}, {1770.f, 4640.f, 11.f, 10.f, 0.f, 34.f}, {1840.f, 4720.f, 24.f, 15.f, -20.f, 82.f}, {1760.f, 4830.f, 17.f, 13.f, 10.f, 64.f}, {1720.f, 4930.f, 12.f, 10.f, 0.f, 40.f},
	{1850.f, 4900.f, 14.f, 11.f, 45.f, 48.f}, {1800.f, 5040.f, 20.f, 15.f, 70.f, 70.f}, {1770.f, 5170.f, 12.f, 10.f, 0.f, 38.f}, {1860.f, 5200.f, 15.f, 13.f, 0.f, 52.f}, {1740.f, 5380.f, 15.f, 12.f, 20.f, 36.f}, {1700.f, 5560.f, 18.f, 13.f, 50.f, 44.f}, {1880.f, 4330.f, 15.f, 11.f, 15.f, 50.f}, {1600.f, 5760.f, 16.f, 12.f, 0.f, 46.f}};

// ---- Tools -----------------------------------------------------------------------------------------------------------
/** Value noise with its slope. */
struct Tilt { float v, dx, dy; };
Tilt NoiseD(float x, float y, uint32_t seed)
{
	const float fx = std::floor(x), fy = std::floor(y), tx = x - fx, ty = y - fy;
	const int ix = static_cast<int>(fx), iy = static_cast<int>(fy);
	const float a = Hash2(ix, iy, seed), b = Hash2(ix + 1, iy, seed), c = Hash2(ix, iy + 1, seed), d = Hash2(ix + 1, iy + 1, seed);
	const float u = tx * tx * (3.f - 2.f * tx), v = ty * ty * (3.f - 2.f * ty), k = a - b - c + d;
	return {a + (b - a) * u + (c - a) * v + k * u * v, 6.f * tx * (1.f - tx) * (b - a + k * v), 6.f * ty * (1.f - ty) * (c - a + k * u)};
}
/** Hills as rain leaves them: steep ground sheds its small detail, so valleys run smooth and crests stay sharp. About -1..1. */
float Worn(float x, float y, int octaves, uint32_t seed)
{
	float v = 0.f, a = 0.5f, dx = 0.f, dy = 0.f, all = 0.f;
	for (int i = 0; i < octaves; ++i)
	{
		const Tilt n = NoiseD(x, y, seed + static_cast<uint32_t>(i));
		dx += n.dx; dy += n.dy;
		v += a * (n.v - 0.5f) / (1.f + dx * dx + dy * dy); all += a;
		a *= 0.5f;
		const float t = (0.8f * x - 0.6f * y) * 2.02f;
		y = (0.6f * x + 0.8f * y) * 2.02f; x = t;
	}
	return 3.2f * v / all;
}
/** Plain noise about zero, -1..1. */
float Stir(float x, float y, int octaves, uint32_t seed) { const float top = 1.f - std::ldexp(1.f, -octaves); return 2.f * Fbm(x, y, octaves, seed) / top - 1.f; }

/** Drawn streams are straight between their points; the water is not. */
struct Bend { float x, y; };
Bend Meander(float x, float y, float by) { return {x + by * Stir(x * 0.0085f, y * 0.0085f, 2, 727u), y + by * Stir(x * 0.0085f + 31.f, y * 0.0085f, 2, 729u)}; }
/** Nearest place on a drawn stream. Inside a bend two stretches are equally near, so level and banks are a mean that the nearer one rules. */
struct Bank { float d = 1e9f, level = 0.f, half = 1.f, wall = 0.f, side = 0.f, all = 0.f; };
template <int N> void Along(const Stream (&p)[N], float x, float y, Bank& best)
{
	for (int i = 0; i + 1 < N; ++i)
	{
		const Stream &a = p[i], &b = p[i + 1];
		const float dx = b.x - a.x, dy = b.y - a.y, px = x - a.x, py = y - a.y, t = Clamp01((px * dx + py * dy) / (dx * dx + dy * dy));
		const float ex = px - dx * t, ey = py - dy * t, d = std::sqrt(ex * ex + ey * ey), half = Lerp(a.half, b.half, t);
		if (d - half < best.d - best.half) { best.d = d; best.half = half; best.side = px * dy - py * dx; }
		const float k = 1.f / (1.f + d * d * d * d);
		best.all += k; best.level += (Lerp(a.level, b.level, t) - best.level) * k / best.all; best.wall += (Lerp(a.wall, b.wall, t) - best.wall) * k / best.all;
	}
}
/** Rock with a skirt of rubble, two cliffs and a ledge between them. `s` is metres inside the edge. Returns 0 at the foot, 1 on the cap. */
float Butte(float s, float skirt)
{
	const float foot = Clamp01((s + skirt) / skirt);
	return 0.34f * foot * foot + 0.36f * Smooth(0.f, 4.5f, s) + 0.30f * Smooth(10.f, 15.f, s);
}

// ---- The chart: what is drawn, sampled every 32 metres -----------------------------------------------------------------
constexpr float kKnotGap = 32.f, kSouthKnot = -2080.f, kWestKnot = 2016.f;
constexpr int kKnots = 131;
enum : int { kHigh, kRough, kInland, kSteep, kLand0, kFields = kLand0 + kLands };
struct Knot { float v[12]; };
static_assert(kFields <= 12);

Knot DrawKnot(float x, float y, const std::vector<Guide>& marks)
{
	Knot k{};
	float sum = 0.f;
	for (const Guide& g : marks)
	{
		const float d2 = (x - g.x) * (x - g.x) + (y - g.y) * (y - g.y) + 1600.f, w = 1.f / (d2 * d2);
		sum += w; k.v[kHigh] += w * g.h; k.v[kRough] += w * g.rough;
	}
	k.v[kHigh] /= sum; k.v[kRough] /= sum;
	// How far inland, and what the nearest coast is like.
	float best = 1e12f;
	bool in = false;
	for (size_t i = 0, j = std::size(kCoast) - 1; i < std::size(kCoast); j = i++)
	{
		const Shore &a = kCoast[j], &b = kCoast[i];
		const float dx = b.x - a.x, dy = b.y - a.y, t = Clamp01(((x - a.x) * dx + (y - a.y) * dy) / (dx * dx + dy * dy)), ex = x - a.x - dx * t, ey = y - a.y - dy * t, d = ex * ex + ey * ey;
		if (d < best) { best = d; k.v[kSteep] = Lerp(a.steep, b.steep, t); }
		if ((a.y > y) != (b.y > y) && x < a.x + dx * (y - a.y) / dy) { in = !in; }
	}
	k.v[kInland] = Clamp((in ? 1.f : -1.f) * std::sqrt(best), -200.f, 400.f);
	float near[kLands];
	std::fill(near, near + kLands, 1e9f);
	for (const Seat& s : kSeats) { near[s.land] = std::min(near[s.land], std::sqrt((x - s.x) * (x - s.x) + (y - s.y) * (y - s.y)) - s.r); }
	const float first = *std::min_element(near, near + kLands);
	float all = 0.f;
	for (int i = 0; i < kLands; ++i) { const float w = std::max(0.f, 1.f - (near[i] - first) / 170.f); k.v[kLand0 + i] = w * w; all += w * w; }
	for (int i = 0; i < kLands; ++i) { k.v[kLand0 + i] /= all; }
	return k;
}
const std::vector<Knot>& Chart()
{
	static const std::vector<Knot> chart = []
	{
		std::vector<Guide> marks;
		for (const Line& l : kGuides)
		{
			for (int i = 0; i + 1 < l.n; ++i)
			{
				const Guide &a = l.p[i], &b = l.p[i + 1];
				const int n = std::max(1, static_cast<int>(std::lround(std::hypot(b.x - a.x, b.y - a.y) / 90.f)));
				for (int s = 0; s < n; ++s) { const float t = static_cast<float>(s) / static_cast<float>(n); marks.push_back({Lerp(a.x, b.x, t), Lerp(a.y, b.y, t), Lerp(a.h, b.h, t), Lerp(a.rough, b.rough, t)}); }
			}
			marks.push_back(l.p[l.n - 1]);
		}
		std::vector<Knot> k(static_cast<size_t>(kKnots * kKnots));
		for (int j = 0; j < kKnots; ++j) { for (int i = 0; i < kKnots; ++i) { k[static_cast<size_t>(j * kKnots + i)] = DrawKnot(kSouthKnot + kKnotGap * static_cast<float>(i), kWestKnot + kKnotGap * static_cast<float>(j), marks); } }
		return k;
	}();
	return chart;
}
/** A smooth reading between the knots. */
Knot Read(float x, float y)
{
	const float fx = Clamp((x - kSouthKnot) / kKnotGap, 1.f, static_cast<float>(kKnots) - 2.01f), fy = Clamp((y - kWestKnot) / kKnotGap, 1.f, static_cast<float>(kKnots) - 2.01f);
	const int ix = static_cast<int>(fx), iy = static_cast<int>(fy);
	const auto Weights = [](float t, float (&w)[4]) { const float s = 1.f - t; w[0] = s * s * s / 6.f; w[1] = (3.f * t * t * t - 6.f * t * t + 4.f) / 6.f; w[2] = (3.f * s * s * s - 6.f * s * s + 4.f) / 6.f; w[3] = t * t * t / 6.f; };
	float wx[4], wy[4];
	Weights(fx - static_cast<float>(ix), wx); Weights(fy - static_cast<float>(iy), wy);
	Knot out{};
	const Knot* const k = Chart().data() + static_cast<size_t>((iy - 1) * kKnots + ix - 1);
	for (int j = 0; j < 4; ++j) { for (int i = 0; i < 4; ++i) { const float w = wx[i] * wy[j]; const Knot& from = k[j * kKnots + i]; for (int f = 0; f < 12; ++f) { out.v[f] += w * from.v[f]; } } }
	return out;
}

// ---- The six regions ---------------------------------------------------------------------------------------------------
/** Ponds, islands and pans: cells of an uneven net. `edge` is metres to the nearest border, `id` names the cell. */
struct Cell { float edge; uint32_t id; };
/** `rows` is how many to look at on either side in v: two where the cells are much shorter that way. */
Cell Net(float u, float v, float su, float sv, uint32_t seed, int rows = 1)
{
	const float fu = std::floor(u), fv = std::floor(v);
	const int iu = static_cast<int>(fu), iv = static_cast<int>(fv);
	const int n = 3 * (2 * rows + 1);
	float mx[15], my[15], best = 1e12f;
	int at = 0;
	for (int k = 0; k < n; ++k)
	{
		const int du = k % 3 - 1, dv = k / 3 - rows;
		mx[k] = (static_cast<float>(du) + 0.15f + 0.7f * Hash2(iu + du, iv + dv, seed) - (u - fu)) * su;
		my[k] = (static_cast<float>(dv) + 0.15f + 0.7f * Hash2(iu + du, iv + dv, seed + 1u) - (v - fv)) * sv;
		const float d = mx[k] * mx[k] + my[k] * my[k];
		if (d < best) { best = d; at = k; }
	}
	float edge = 1e9f;
	for (int k = 0; k < n; ++k)
	{
		if (k == at) { continue; }
		const float ax = mx[k] - mx[at], ay = my[k] - my[at], l = std::sqrt(ax * ax + ay * ay);
		edge = std::min(edge, (0.5f * (mx[k] + mx[at]) * ax + 0.5f * (my[k] + my[at]) * ay) / std::max(l, 0.01f));
	}
	return {edge, static_cast<uint32_t>((iu + at % 3 - 1) * 7919 + (iv + at / 3 - rows) * 104729)};
}

/** Reed islands between braided channels that fan out from the mouth of the gorge. */
float ReedLand(float x, float y, float calm, float n)
{
	const float dx = x - 262.f, dy = 3260.f - y, r = std::sqrt(dx * dx + dy * dy) + 30.f, turn = std::atan2(dx, dy);
	const float bend = Stir(x * 0.0065f + 3.f, y * 0.0065f, 2, 611u) * 0.34f;
	const Cell c = Net(r / 165.f + bend * 0.6f, turn * 7.f + bend * 1.2f + r * 0.002f, 165.f, r / 7.f, 613u, 2);
	// Some channels have silted up; the rest are four to eleven metres from bank to middle.
	const float wide = 7.f + 9.f * Stir(x * 0.011f, y * 0.011f + 9.f, 2, 617u);
	const float bank = calm * 0.55f + 0.95f * Smooth(wide + 1.f, wide + 6.f, c.edge) * (1.f - Smooth(wide + 8.f, wide + 24.f, c.edge));
	// Inside, the islands sag back into marsh, with pools where the reeds are thin.
	const float pool = Smooth(0.18f, 0.42f, Stir(x * 0.028f, y * 0.028f, 3, 619u));
	const float marsh = bank + n * 0.35f - 1.25f * pool * Smooth(wide + 12.f, wide + 30.f, c.edge);
	// Close to the gorge the fan is too narrow for islands: one marsh, and the arms that are cut into it afterwards.
	return Lerp(Lerp(calm * 0.55f + 0.4f + n * 0.35f, -1.9f, Smooth(190.f, 270.f, r)), Lerp(calm * 0.55f + 0.4f + n * 0.35f, marsh, Smooth(190.f, 270.f, r)), Smooth(wide - 5.f, wide + 3.f, c.edge));
}
/** Rice steps. Each holds a finger of water behind a low bank. */
constexpr float kPaddyStep = 1.7f;
struct Paddy { float h, water; };
Paddy RiceStep(float h, float x)
{
	const float t = h / kPaddyStep, k = std::floor(t), f = t - k, plot = x / 54.f + 0.37f * k, side = std::fabs(plot - std::floor(plot) - 0.5f) * 54.f;
	const bool wet = Hash2(static_cast<int>(k), static_cast<int>(std::floor(plot)), 631u) > 0.22f;
	const float lip = std::max(1.f - Smooth(0.05f, 0.14f, f), Smooth(25.f, 26.2f, side));
	return {kPaddyStep * (k + Smooth(0.80f, 1.f, f)) + 0.5f * std::max(lip * (1.f - Smooth(0.7f, 0.8f, f)), Smooth(0.86f, 1.f, f)), wet && f < 0.86f && lip < 0.95f ? kPaddyStep * k + 0.26f : 0.f};
}
/** Steps cut across a hillside: flat for most of the way, then a bank. */
float Terraces(float h, float step, float flat) { const float t = h / step, k = std::floor(t); return step * (k + 0.06f * (t - k) + 0.94f * Smooth(flat, 1.f, t - k)); }

/** The salt pan, with bays and tongues. Positive inside. */
float SaltEdge(float x, float y) { const float a = (x + 1160.f) / 365.f, b = (y - 3180.f) / 245.f; return 1.f - std::sqrt(a * a + b * b) + 0.42f * Stir(x * 0.0062f, y * 0.0062f, 3, 639u); }
/** Dunes lie across the wind from the strait: a long back, a short lee. */
float Dunes(float x, float y)
{
	const float sway = Stir(x * 0.0045f, y * 0.0045f, 2, 641u), size = 0.45f + 0.55f * Smooth(-0.5f, 0.5f, Stir(x * 0.006f + 7.f, y * 0.006f, 2, 643u));
	const float t = (y * 0.94f + x * 0.34f) / 96.f + sway * 1.5f, f = t - std::floor(t);
	const float up = f < 0.74f ? f / 0.74f : (1.f - f) / 0.26f;
	return size * (12.f * up * up * (3.f - 2.f * up) + 0.5f * std::sin((x * 0.2f + y) * 0.75f) * 0.35f);
}

/** The old city under the orchard: streets at one level, and blocks that have filled up with four hundred years of leaves. */
constexpr float kCityX = 1290.f, kCityY = 3560.f, kCityHigh = 61.f;
struct Street { float mask, off, block; };
Street CityAt(float x, float y)
{
	if (std::fabs(x - kCityX) > 310.f || std::fabs(y - kCityY) > 310.f) { return {0.f, 1e3f, 0.f}; }
	// Roots have pushed the lines about.
	const float bx = 9.f * Stir(x * 0.013f, y * 0.013f, 2, 647u), by = 9.f * Stir(x * 0.013f + 17.f, y * 0.013f, 2, 649u);
	const float c = 0.9703f, s = 0.2419f, px = x - kCityX + bx, py = y - kCityY + by, u = px * c + py * s, v = py * c - px * s;
	const float ex = std::max(0.f, std::fabs(u) - 150.f), ey = std::max(0.f, std::fabs(v) - 130.f), out = std::sqrt(ex * ex + ey * ey) - 45.f * Stir(x * 0.009f, y * 0.009f, 2, 651u);
	if (out > 90.f) { return {0.f, 1e3f, 0.f}; }
	// Two avenues run through; about every fourth side street has closed over. Nearest crossing first, then the streets and blocks that meet there.
	constexpr float du0 = 58.f, dv0 = 47.f;
	const float ku = std::floor(u / du0 + 0.5f), kv = std::floor(v / dv0 + 0.5f), fu = u - ku * du0, fv = v - kv * dv0;
	const int iu = static_cast<int>(ku), iv = static_cast<int>(kv);
	const auto Shut = [](int line, int part, uint32_t seed) { return line == 0 || Hash2(line, part, seed) > 0.26f ? 0.f : 30.f; };
	const float tu = Smooth(-5.f, 5.f, fu), tv = Smooth(-5.f, 5.f, fv);
	const float du = std::fabs(fu) - (iu == 0 ? 6.5f : 4.f) + Lerp(Shut(iu, iv - 1, 655u), Shut(iu, iv, 655u), tv), dv = std::fabs(fv) - (iv == 0 ? 6.f : 3.6f) + Lerp(Shut(iv, iu - 1, 657u), Shut(iv, iu, 657u), tu);
	const float block = Lerp(Lerp(Hash2(iu - 1, iv - 1, 653u), Hash2(iu, iv - 1, 653u), tu), Lerp(Hash2(iu - 1, iv, 653u), Hash2(iu, iv, 653u), tu), tv);
	return {1.f - Smooth(0.f, 90.f, out), std::min(du, dv), block};
}

/** Six-sided pillars in steps, where the lava cooled slowly. */
constexpr Block kPillars[] = {{-1330.f, 4330.f, 95.f, 70.f, 20.f, 16.f}, {-1180.f, 5030.f, 100.f, 66.f, 60.f, 18.f}, {-1770.f, 4640.f, 85.f, 60.f, 0.f, 13.f}, {-1650.f, 5180.f, 80.f, 62.f, 35.f, 15.f}, {-640.f, 4500.f, 70.f, 52.f, 80.f, 15.f}};
float Pillars(float x, float y, float h)
{
	for (const Block& b : kPillars)
	{
		const float dx = x - b.x, dy = y - b.y;
		if (dx * dx + dy * dy > 125.f * 125.f) { continue; }
		// Centre of the hexagon, on a net seven metres across.
		constexpr float w = 7.f, tall = 6.062f;
		const float row = std::floor(dy / tall + 0.5f);
		float hx = 0.f, hy = 0.f, best = 1e9f;
		for (int r = -1; r <= 1; ++r)
		{
			const float ry = row + static_cast<float>(r), odd = 0.5f * std::fabs(std::fmod(ry, 2.f)), col = std::floor(dx / w - odd + 0.5f) + odd, ex = dx - col * w, ey = dy - ry * tall, d = ex * ex + ey * ey;
			if (d < best) { best = d; hx = col * w; hy = ry * tall; }
		}
		const float c = std::cos(b.turn * kDeg), s = std::sin(b.turn * kDeg), u = (hx * c + hy * s) / b.rx, v = (hy * c - hx * s) / b.ry, q = 1.f - (u * u + v * v);
		const float lot = Hash2(static_cast<int>(std::lround(hx * 2.f)), static_cast<int>(std::lround(hy * 2.f)), 659u);
		if (q + 0.12f * lot > 0.f) { h += 1.6f * std::floor((b.top * std::max(q, 0.f) + 3.4f * lot) / 1.6f); }
	}
	return h;
}

/** The quarry: benches cut into the plateau, deep enough to lose the light. */
constexpr float kPitX = -950.f, kPitY = 4700.f, kPitFloor = 30.f, kBench = 9.5f, kBenchWide = 18.f;
float PitEdge(float x, float y)
{
	const float c = 0.9272f, s = 0.3746f, px = x - kPitX, py = y - kPitY, u = std::fabs(px * c + py * s) / 320.f, v = std::fabs(py * c - px * s) / 250.f;
	return (1.f - std::cbrt(u * u * u + v * v * v)) * 250.f;
}

// ---- Lake and mirrors --------------------------------------------------------------------------------------------------
constexpr float kLakeX = 150.f, kLakeY = 5450.f, kLakeLevel = 28.f;
constexpr float kMirrorX = 1430.f, kMirrorY = 5420.f;

/** Pillars of the old cliff that the sea has cut off. */
float Stacks(float x, float y, float h)
{
	for (const Block& b : kStacks)
	{
		const float dx = x - b.x, dy = y - b.y;
		if (dx * dx + dy * dy > 60.f * 60.f) { continue; }
		const float c = std::cos(b.turn * kDeg), s = std::sin(b.turn * kDeg), u = (dx * c + dy * s) / b.rx, v = (dy * c - dx * s) / b.ry;
		const float in = (1.f - std::sqrt(u * u + v * v)) * b.ry + 3.f * Stir(x * 0.09f, y * 0.09f, 2, 673u);
		h = Lerp(h, b.top + 3.f * Stir(x * 0.05f, y * 0.05f, 2, 677u), 0.2f * Smooth(-16.f, 0.f, in) + 0.55f * Smooth(-1.f, 4.f, in) + 0.25f * Smooth(5.f, 9.f, in));
	}
	return h;
}

} // namespace

Lie FarLie(float x, float y)
{
	const Knot k = Read(x, y);
	const float* const w = k.v + kLand0;
	if (k.v[kInland] < -90.f) { return {w[kMirror] > 0.f ? Stacks(x, y, -9.f) : -9.f, 0.f}; }
	const float n = Stir(x * 0.021f + 5.f, y * 0.021f, 3, 601u);
	const float rough = k.v[kRough];
	float h = k.v[kHigh], water = 0.f;
	if (rough > 0.05f)
	{
		const float crest = 1.f - std::fabs(Stir(x * 0.0021f + 3.f, y * 0.0021f, 3, 577u));
		h += rough * (1.7f * Worn(x * 0.0034f + 2.f, y * 0.0034f + 5.f, 7, 571u) + 1.3f * (crest * crest - 0.62f) + 0.10f * n);
	}
	h = std::max(h, k.v[kHigh] * 0.35f + n * 0.4f);

	// Ochre: dunes by the strait, mesas inland, and salt where the last lake dried.
	if (w[kOchre] > 0.f)
	{
		const float o = w[kOchre];
		const float dune = Smooth(0.f, 160.f, 420.f - std::hypot((x + 1600.f) * 0.9f, (y - 2780.f) * 0.8f) + 60.f * n) * o;
		if (dune > 0.f) { h = Lerp(h, h * 0.8f + Dunes(x, y), dune); }
		const float salt = Smooth(0.f, 0.10f, SaltEdge(x, y) + 0.05f * n) * o;
		if (salt > 0.f) { h = Lerp(h, 26.f, salt); }
		for (const Block& b : kMesas)
		{
			const float dx = x - b.x, dy = y - b.y, skirt = 14.f + 0.5f * b.ry, far = b.rx * (1.f + (skirt + 12.f) / b.ry);
			if (dx * dx + dy * dy > far * far) { continue; }
			const float c = std::cos(b.turn * kDeg), s = std::sin(b.turn * kDeg), u = (dx * c + dy * s) / b.rx, v = (dy * c - dx * s) / b.ry;
			const float in = (1.f - std::sqrt(u * u + v * v)) * b.ry + 9.f * Stir(x * 0.03f, y * 0.03f, 2, 681u) + 2.5f * Stir(x * 0.13f, y * 0.13f, 2, 683u);
			h = Lerp(h, std::max(h, b.top + 2.f * n), Butte(in, skirt) * o);
		}
		Bank dry;
		const Bend at = Meander(x, y, 34.f);
		Along(kWadi, at.x, at.y, dry);
		const float side = dry.d - dry.half - 6.f * n;
		if (side < 60.f)
		{
			// Undercut banks, a shelf, and a bed of gravel bars.
			const float bed = dry.level + 0.5f * Stir(x * 0.06f, y * 0.06f, 2, 687u), wall = bed + 2.6f * Smooth(-2.f, 2.f, side) + 0.4f * std::max(0.f, side) + 3.f * Smooth(8.f, 12.f, side) + 6.f * Smooth(24.f, 44.f, side);
			h = Lerp(std::min(h, wall), h, Smooth(30.f, 60.f, side));
			h = Lerp(h, std::min(h, bed), o * (1.f - Smooth(-3.f, 0.f, side)));
		}
	}
	// Orchard: terraces round every hill, and the old streets in the hollow between them.
	if (w[kOrchard] > 0.f)
	{
		const float o = w[kOrchard];
		h = Lerp(h, Terraces(h + 1.2f * n, 3.4f, 0.78f), o * Smooth(0.2f, 0.7f, o));
		const Street c = CityAt(x, y);
		if (c.mask > 0.f)
		{
			const float block = 1.5f + 2.3f * c.block + 0.5f * n;
			h = Lerp(h, kCityHigh + (y - kCityY) * 0.008f + block * Smooth(0.f, 3.6f, c.off + 0.6f * n), c.mask * o);
		}
	}
	// Basalt: a stepped plateau that a fault has split and people have dug out.
	if (w[kMarch] > 0.f)
	{
		const float o = w[kMarch];
		if (h < 24.f)
		{
			// The shelf: ropes of cooled lava, and cracks where the crust gave way.
			const float rope = std::fabs(Stir(x * 0.016f, y * 0.022f, 3, 691u)), crack = std::fabs(Stir(x * 0.021f + 4.f, y * 0.021f, 2, 693u));
			h += o * (1.f - Smooth(14.f, 24.f, h)) * (2.6f * (1.f - Smooth(0.f, 0.35f, rope)) - 2.4f * (1.f - Smooth(0.02f, 0.06f, crack)) * Smooth(2.f, 5.f, h));
		}
		else { h = Lerp(h, Terraces(h + 2.f * n, 7.5f, 0.62f), o * 0.75f * Smooth(24.f, 40.f, h)); }
		h = Pillars(x, y, h);
		const float in = PitEdge(x, y) + 2.5f * n;
		if (in > 0.f)
		{
			const float t = in / kBenchWide, b = std::floor(t), down = 107.f - kBench * (b + Smooth(0.74f, 0.98f, t - b));
			h = std::min(h, std::max(down, kPitFloor + 0.4f * n) + 70.f * (1.f - Smooth(0.f, 3.5f, in)));
		}
		Bank split;
		const Bend at = Meander(x, y, 15.f);
		Along(kFault, at.x, at.y, split);
		if (split.d < 240.f)
		{
			// The north side stands higher than the south.
			h += (split.side < 0.f ? 7.f : -5.f) * Smooth(110.f, 70.f, split.level) * Smooth(4940.f, 4840.f, y) * o * (1.f - Smooth(40.f, 240.f, split.d)) * Smooth(26.f, 46.f, h);
			const float s = split.d - split.half + 2.5f * n + 1.2f * Stir(x * 0.11f, y * 0.11f, 2, 697u);
			const float wall = split.level + 0.8f * std::max(0.f, n) + 24.f * Smooth(0.f, 3.f, s) + 22.f * Smooth(8.f, 11.f, s) + 24.f * Smooth(16.f, 19.f, s) + 22.f * Smooth(24.f, 27.f, s) + 60.f * Smooth(31.f, 36.f, s);
			h = Lerp(h, std::min(h, wall), Smooth(0.f, 0.3f, o));
		}
	}
	// The river has cut a valley from the lake to the reeds, and a gorge where the rice hills stood in its way.
	Bank bank;
	float along = 1e9f;
	if (y > 3040.f && x > -300.f && x < 700.f)
	{
		const Bend at = Meander(x, y, 30.f);
		Along(kRiver, at.x, at.y, bank);
		along = bank.d - bank.half - 1.5f * n;
	}
	const float sheer = Smooth(1.1f, 1.7f, bank.wall), begun = Smooth(3040.f, 3110.f, y);
	const auto Valley = [&bank, along, n, sheer, begun](float z)
	{
		if (along > 130.f) { return z; }
		const float gorge = 15.f * Smooth(1.f, 5.f, along) + 14.f * Smooth(9.f, 13.f, along) + 40.f * Smooth(17.f, 28.f, along) + 0.5f * std::max(0.f, along - 28.f);
		const float rise = Lerp(bank.wall * std::max(0.f, along - 9.f) + 0.004f * std::max(0.f, along) * along, gorge, sheer);
		return Lerp(z, std::min(z, bank.level + 1.3f * Smooth(-2.f, 5.f, along) + 0.5f * n * Smooth(0.f, 8.f, along) + rise), begun * (1.f - Smooth(70.f, 130.f, along)));
	};
	h = Valley(h);
	// Delta: rice steps on the rise, reeds and channels below.
	if (w[kDelta] > 0.f)
	{
		const float o = w[kDelta], calm = k.v[kHigh], step = o * Smooth(3000.f, 3060.f, y) * Smooth(5.f, 8.f, calm) * (1.f - Smooth(46.f, 56.f, calm)) * Smooth(Lerp(5.f, 34.f, sheer), Lerp(16.f, 62.f, sheer), along);
		const float low = o * (1.f - Smooth(5.f, 9.f, calm));
		if (step > 0.f)
		{
			// The last step on every side ends in a bank, and nothing is flooded where the marsh takes over.
			const Paddy p = RiceStep(h + 1.5f * n, x);
			h = Lerp(h, p.h, Smooth(0.f, 0.5f, step));
			if (p.water > 0.f)
			{
				const float bankUp = std::max(Smooth(0.42f, 0.5f, step) * (1.f - Smooth(0.60f, 0.70f, step)), Smooth(0.f, 0.004f, low)) * (1.f - Smooth(0.012f, 0.04f, low));
				h = std::max(h, Lerp(h, p.water + 0.22f, bankUp));
				water = step > 0.55f && low < 0.006f ? p.water : 0.f;
			}
		}
		if (low > 0.f) { h = Lerp(h, ReedLand(x, y, std::min(calm, 2.4f), n), low); }
		if (y < 3120.f)
		{
			Bank arm;
			const Bend at = Meander(x, y, 30.f);
			Along(kArmNorth, at.x, at.y, arm); Along(kArmMiddle, at.x, at.y, arm); Along(kArmSouth, at.x, at.y, arm);
			const float s = arm.d - arm.half - 2.f * n;
			if (s < 16.f) { h = Lerp(-2.8f, std::max(h, Lerp(1.5f, h, Smooth(2.f, 16.f, s))), Smooth(-9.f, 2.f, s)); if (s < 0.f) { water = 0.f; } }
		}
	}
	// Stillwater: the bowl steps down to the lake along its old shorelines.
	if (y > 4880.f && w[kLake] > 0.f)
	{
		const float dx = (x - kLakeX) / 1.08f, dy = y - kLakeY, r = std::sqrt(dx * dx + dy * dy), out = r - 318.f - 78.f * Stir(x * 0.0055f, y * 0.0055f, 3, 709u) - 3.f * n;
		const float bowl = 215.f + 85.f * Stir(x * 0.0048f, y * 0.0048f + 11.f, 2, 711u);
		if (out < bowl)
		{
			const float t = std::max(0.f, out) / 23.f, b = std::floor(t), strand = 28.7f + 2.7f * (b + Smooth(0.70f, 1.f, t - b)) + 0.25f * n;
			const float shore = out > 0.f ? strand : 28.7f - 0.16f * std::min(-out, 12.f) - 0.13f * Clamp(-out - 12.f, 0.f, 90.f);
			h = Lerp(shore, h, Smooth(90.f, bowl, out));
			const float isle = 1.f - std::sqrt((x - 150.f) * (x - 150.f) / (76.f * 76.f) + (y - 5450.f) * (y - 5450.f) / (62.f * 62.f)) + 0.05f * n;
			h = std::max(h, Lerp(h, 31.4f + 0.3f * n, Smooth(-0.10f, 0.08f, isle)));
			// A spit from the north shore and an islet lead most of the way there.
			const float way = Clamp01((x - 322.f) / 200.f), spit = std::hypot(x - 322.f - 200.f * way, y - 5446.f - 26.f * way - 14.f * std::sin(way * 5.f)) - 9.f - 12.f * way + 4.f * n, isletA = std::hypot(x - 268.f, y - 5450.f) - 11.f + 2.f * n;
			h = std::max(h, Lerp(h, 30.4f + 0.3f * n, 1.f - Smooth(0.f, 9.f, spit)));
			h = std::max(h, Lerp(h, 28.7f + 0.3f * n, 1.f - Smooth(0.f, 9.f, isletA)));
			if (h < kLakeLevel && out < 6.f) { water = kLakeLevel; }
		}
	}
	if (y > 4880.f) { h = Valley(h); }
	if (along < 24.f)
	{
		h = std::min(h, Lerp(bank.level - 2.8f, h, Smooth(-8.f, 1.f, along)));
		if (h < bank.level + 0.6f) { water = bank.level; }
	}
	// Mirror Coast: long steps of pale rock behind the cliffs, and a cove whose floor the tide barely covers, cut into pans by ridges of salt.
	if (w[kMirror] > 0.f)
	{
		h = Lerp(h, Terraces(h + 3.f * n, 11.f, 0.86f), 0.55f * w[kMirror] * Smooth(30.f, 50.f, h));
		const float dx = x - kMirrorX, dy = y - kMirrorY, out = (std::sqrt(dx * dx / (205.f * 205.f) + dy * dy / (245.f * 245.f)) - 1.f) * 205.f + 62.f * Stir(x * 0.0065f, y * 0.0065f, 2, 703u) + 8.f * n;
		if (out < 60.f)
		{
			const Cell c = Net(x / 46.f + 0.3f * n, y / 46.f, 46.f, 46.f, 701u);
			const float pan = (c.id % 5u == 0u ? 0.22f : -0.16f) + 0.06f * n, flat = Lerp(0.42f, pan, Smooth(0.8f, 3.4f, c.edge));
			const float wall = 0.30f * Smooth(-6.f, 4.f, out) + 0.38f * Smooth(6.f, 12.f, out) + 0.32f * Smooth(18.f, 60.f, out);
			h = Lerp(h, Lerp(flat, h, wall), w[kMirror]);
		}
	}
	// The edge of the land: a beach that climbs slowly, or a cliff with rubble at its foot.
	if (k.v[kInland] < 170.f)
	{
		const float d = k.v[kInland] + 26.f * Stir(x * 0.0095f, y * 0.0095f + 3.f, 3, 719u) + 5.f * n;
		const float ledge = 9.f * Smooth(-0.35f, 0.45f, Stir(x * 0.0075f, y * 0.0075f, 2, 751u));
		const float beach = d > 0.f ? 0.5f + 0.04f * d + 0.0016f * d * d + 260.f * Smooth(80.f, 165.f, k.v[kInland]) : std::max(-9.f, 0.5f + 0.17f * d), cliff = Lerp(-9.f, h, 0.11f * Smooth(-28.f, -6.f, d) + 0.50f * Smooth(-6.f, 0.f, d) + 0.39f * Smooth(-1.f + ledge, 5.f + ledge, d));
		h = Lerp(std::min(h, beach), std::min(h, cliff), Smooth(0.15f, 0.75f, k.v[kSteep]));
		if (w[kMirror] > 0.f && k.v[kInland] < 20.f) { h = Stacks(x, y, h); }
	}
	return {h, water};
}

float FarHeight(float x, float y) { Lie l = FarLie(x, y); FarWorks(x, y, l); return l.h; }
bool FarFlow(float x, float y, Vec3& dir)
{
	float best = 18.f;
	const auto Look = [&](const Stream* p, int n)
	{
		for (int i = 0; i + 1 < n; ++i)
		{
			const float dx = p[i + 1].x - p[i].x, dy = p[i + 1].y - p[i].y, px = x - p[i].x, py = y - p[i].y, t = Clamp01((px * dx + py * dy) / (dx * dx + dy * dy));
			const float ex = px - dx * t, ey = py - dy * t, d = std::sqrt(ex * ex + ey * ey) - Lerp(p[i].half, p[i + 1].half, t);
			if (d < best) { best = d; dir = Norm(Vec3(dx, dy, 0.f)); }
		}
	};
	// All four are written down from the spring to the mouth.
	Look(kRiver, static_cast<int>(std::size(kRiver))); Look(kArmNorth, static_cast<int>(std::size(kArmNorth))); Look(kArmMiddle, static_cast<int>(std::size(kArmMiddle))); Look(kArmSouth, static_cast<int>(std::size(kArmSouth)));
	return best < 18.f;
}
float FarWater(float x, float y) { Lie l = FarLie(x, y); FarWorks(x, y, l); return l.water; }
Mat FarGround(float x, float y, float z, float up)
{
	const Knot k = Read(x, y);
	const float* const w = k.v + kLand0;
	const float n = Fbm(x * 0.03f, y * 0.03f, 3, 91u);
	const Mat tread = FarTread(x, y, n);
	// The borders between the regions wander, so no colour ends in a line.
	int land = 0;
	float most = -1.f;
	for (int i = 0; i < kLands; ++i) { const float v = w[i] > 0.f ? w[i] + 1.3f * Fbm(x * 0.011f, y * 0.011f, 4, 741u + 7u * static_cast<uint32_t>(i)) : -1.f; if (v > most) { most = v; land = i; } }
	if (tread != Mat::Count && up > 0.70f) { return land == kOchre ? Mat::RedEarth : land == kMirror && z < 2.5f ? Mat::Sand : land == kOrchard && CityAt(x, y).mask > 0.7f ? Mat::Cobble : tread; }
	if (land == kOchre)
	{
		if (up < 0.80f) { return Mat::RedRock; }
		if (z > 25.f && z < 26.35f && SaltEdge(x, y) > -0.02f) { return Mat::Salt; }
		if (z < 4.f || std::hypot((x + 1600.f) * 0.9f, (y - 2780.f) * 0.8f) < 400.f + n * 90.f) { return Mat::Sand; }
		return n > 0.62f ? Mat::Sand : Mat::RedEarth;
	}
	if (land == kMarch)
	{
		// Black rock wherever it is steep, dug or swept bare; thin soil in the lee, and grass only where water stays.
		const float bare = 0.55f * Fbm(x * 0.008f, y * 0.008f, 3, 761u) + 0.45f * n;
		return up < 0.86f || z < 22.f || PitEdge(x, y) > -14.f || bare > 0.41f ? Mat::Basalt : bare < 0.31f ? Mat::Grass : Mat::Earth;
	}
	if (land == kDelta) { return z < 0.95f || n > 0.64f ? Mat::Mud : up < 0.70f && z > 8.f ? Mat::Rock : Mat::Grass; }
	if (land == kOrchard && up > 0.62f && z > 4.f) { const Street c = CityAt(x, y); if (c.mask > 0.7f && c.off < 0.f) { return Mat::Cobble; } return up < 0.80f ? Mat::StoneMoss : n > 0.60f ? Mat::Earth : Mat::Grass; }
	if (up < 0.76f) { return Mat::Rock; }
	if (land == kMirror && z < 0.9f && z > -1.5f) { return Mat::Salt; }
	// The wind off the cliffs strips the headlands to pale rock.
	if (land == kMirror && z > 20.f && 0.55f * Fbm(x * 0.010f, y * 0.010f, 3, 765u) + 0.45f * n > 0.42f + 0.10f * Smooth(60.f, 420.f, k.v[kInland])) { return Mat::Rock; }
	if (land == kLake && z < 28.9f + 1.6f * Smooth(0.5f, 0.62f, Fbm(x * 0.009f, y * 0.009f, 2, 763u))) { return Mat::Sand; }
	if (z < 1.6f) { return Mat::Sand; }
	return n > 0.62f ? Mat::Earth : Mat::Grass;
}
Region FarRegion(float x, float y)
{
	// By the land itself. The fells between the regions belong to whichever is nearer.
	int best = 0;
	float d = 1e9f;
	for (const Seat& s : kSeats) { const float e = s.land == kFells ? 1e9f : std::sqrt((x - s.x) * (x - s.x) + (y - s.y) * (y - s.y)) - s.r; if (e < d) { d = e; best = s.land; } }
	return static_cast<Region>(kShoreRegions + best);
}
Vec3 FarCentre(Region r)
{
	// Reed Delta takes the aqueduct in. South: Ochre, then Basalt. North: the Orchard, then the Mirror Coast. All roads end at Stillwater.
	constexpr float c[kRegions - kShoreRegions][3] = {{262.f, 2865.f, 2.6f}, {-1130.f, 3490.f, 35.2f}, {-990.f, 4420.f, 105.8f}, {1290.f, 3560.f, 61.3f}, {1290.f, 4870.f, 64.7f}, {150.f, 5450.f, 31.4f}};
	const float* v = c[static_cast<int>(r) - kShoreRegions];
	return {v[0], v[1], v[2]};
}
} // namespace ab
