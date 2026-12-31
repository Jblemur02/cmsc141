#include "Builds.h"

namespace ab
{
namespace
{
/** A stag: a horse's height on thinner legs, a neck that stands up, and next to no tail. */
HorseShape Stag()
{
	HorseShape s;
	s.pelvis = {-49.f, 0.f, 133.f}; s.loin = {-11.f, 0.f, 135.f}; s.chest = {27.f, 0.f, 128.f};
	s.neck[0] = {47.f, 0.f, 137.f}; s.neck[1] = {59.f, 0.f, 161.f}; s.neck[2] = {68.f, 0.f, 185.f};
	s.head = {76.f, 0.f, 207.f}; s.muzzle = {116.f, 0.f, 180.f}; s.jaw = {83.f, 0.f, 196.f}; s.ear = {70.f, 8.f, 213.f};
	s.mane[0] = {53.f, 0.f, 118.f}; s.mane[1] = {68.f, 0.f, 138.f}; s.mane[2] = {78.f, 0.f, 160.f}; s.mane[3] = {84.f, 0.f, 182.f};      // the ruff hangs in front
	s.dock = {-88.f, 0.f, 141.f}; s.tail = 5.f;
	s.fore[0] = {25.f, 10.f, 152.f}; s.fore[1] = {56.f, 15.f, 113.f}; s.fore[2] = {38.f, 14.f, 93.f}; s.fore[3] = {41.f, 12.f, 54.f}; s.fore[4] = {41.f, 11.f, 21.f}; s.fore[5] = {48.f, 11.f, 7.5f}; s.fore[6] = {56.f, 11.f, 0.f};
	s.hind[0] = {-55.f, 13.f, 123.f}; s.hind[1] = {-41.f, 17.f, 93.f}; s.hind[2] = {-70.f, 12.f, 61.f}; s.hind[3] = {-66.f, 11.f, 21.f}; s.hind[4] = {-58.f, 11.f, 7.5f}; s.hind[5] = {-50.f, 11.f, 0.f};
	s.seat = {0.f, 0.f, 159.f}; s.stirrup = {11.f, 31.f, 92.f}; s.bit = {101.f, 6.f, 189.8f}; s.horn = {25.f, 0.f, 168.f};
	return s;
}
/** A wolf as high as a man's belt, long in the back, on its toes. */
HorseShape Wolf()
{
	HorseShape s;
	s.pelvis = {-48.f, 0.f, 111.f}; s.loin = {-9.f, 0.f, 114.f}; s.chest = {28.f, 0.f, 107.f};
	s.neck[0] = {48.f, 0.f, 114.f}; s.neck[1] = {64.f, 0.f, 128.f}; s.neck[2] = {77.f, 0.f, 141.f};
	s.head = {89.f, 0.f, 152.f}; s.muzzle = {132.f, 0.f, 138.f}; s.jaw = {95.f, 0.f, 142.f}; s.ear = {83.f, 9.f, 166.f};
	s.mane[0] = {36.f, 0.f, 134.f}; s.mane[1] = {50.f, 0.f, 143.f}; s.mane[2] = {64.f, 0.f, 153.f}; s.mane[3] = {77.f, 0.f, 163.f};
	s.dock = {-78.f, 0.f, 116.f}; s.tail = 18.f;
	s.fore[0] = {21.f, 10.f, 127.f}; s.fore[1] = {51.f, 16.f, 92.f}; s.fore[2] = {29.f, 15.f, 72.f}; s.fore[3] = {33.f, 13.f, 31.f}; s.fore[4] = {37.f, 13.f, 10.f}; s.fore[5] = {45.f, 13.f, 5.f}; s.fore[6] = {57.f, 13.f, 0.f};
	s.hind[0] = {-52.f, 13.f, 103.f}; s.hind[1] = {-36.f, 18.f, 75.f}; s.hind[2] = {-68.f, 13.f, 38.f}; s.hind[3] = {-63.f, 12.f, 10.f}; s.hind[4] = {-55.f, 12.f, 5.f}; s.hind[5] = {-43.f, 12.f, 0.f};
	s.seat = {2.f, 0.f, 137.f}; s.stirrup = {-6.f, 27.f, 74.f}; s.bit = {51.f, 20.f, 127.5f}; s.collar = true; s.horn = {28.f, 0.f, 146.f}; s.hold = {17.f, 13.f, 4.f};
	return s;
}
/** A caravan horse: shorter in the leg than Sable, deeper and wider everywhere. */
HorseShape Cob()
{
	HorseShape s;
	s.pelvis = {-52.f, 0.f, 119.f}; s.loin = {-12.f, 0.f, 122.f}; s.chest = {28.f, 0.f, 113.f};
	s.neck[0] = {50.f, 0.f, 121.f}; s.neck[1] = {66.f, 0.f, 141.f}; s.neck[2] = {79.f, 0.f, 160.f};
	s.head = {90.f, 0.f, 178.f}; s.muzzle = {131.f, 0.f, 133.f}; s.jaw = {99.f, 0.f, 165.f}; s.ear = {85.f, 6.f, 187.f};
	s.mane[0] = {36.f, 0.f, 155.f}; s.mane[1] = {50.f, 0.f, 167.f}; s.mane[2] = {63.f, 0.f, 178.f}; s.mane[3] = {76.f, 0.f, 188.f};
	s.dock = {-93.f, 0.f, 130.f}; s.tail = 22.f;
	s.fore[0] = {24.f, 13.f, 139.f}; s.fore[1] = {60.f, 21.f, 99.f}; s.fore[2] = {40.f, 20.f, 79.f}; s.fore[3] = {43.f, 17.f, 45.f}; s.fore[4] = {43.f, 16.f, 19.5f}; s.fore[5] = {52.f, 16.f, 8.5f}; s.fore[6] = {62.f, 16.f, 0.f};
	s.hind[0] = {-58.f, 18.f, 109.f}; s.hind[1] = {-44.f, 23.f, 80.f}; s.hind[2] = {-72.f, 17.f, 51.f}; s.hind[3] = {-69.f, 16.f, 20.f}; s.hind[4] = {-59.f, 16.f, 8.5f}; s.hind[5] = {-49.f, 16.f, 0.f};
	s.seat = {2.f, 0.f, 152.f}; s.stirrup = {14.f, 38.f, 82.f}; s.bit = {115.5f, 6.4f, 148.2f}; s.horn = {26.f, 0.f, 161.f};
	return s;
}
/** A ram of the high cliffs: a barrel under wool, short thick legs, the head carried low for its horns. */
HorseShape Ram()
{
	HorseShape s;
	s.pelvis = {-47.f, 0.f, 111.f}; s.loin = {-10.f, 0.f, 114.f}; s.chest = {27.f, 0.f, 107.f};
	s.neck[0] = {47.f, 0.f, 118.f}; s.neck[1] = {60.f, 0.f, 134.f}; s.neck[2] = {71.f, 0.f, 150.f};
	s.head = {80.f, 0.f, 165.f}; s.muzzle = {115.f, 0.f, 136.f}; s.jaw = {86.f, 0.f, 153.f}; s.ear = {76.f, 10.f, 164.f};
	s.mane[0] = {55.f, 0.f, 98.f}; s.mane[1] = {68.f, 0.f, 112.f}; s.mane[2] = {79.f, 0.f, 126.f}; s.mane[3] = {88.f, 0.f, 140.f};       // the beard of the chest
	s.dock = {-84.f, 0.f, 119.f}; s.tail = 5.f;
	s.fore[0] = {24.f, 12.f, 131.f}; s.fore[1] = {54.f, 20.f, 95.f}; s.fore[2] = {36.f, 19.f, 76.f}; s.fore[3] = {39.f, 16.f, 43.f}; s.fore[4] = {39.f, 15.f, 18.f}; s.fore[5] = {46.f, 15.f, 7.5f}; s.fore[6] = {55.f, 15.f, 0.f};
	s.hind[0] = {-53.f, 17.f, 102.f}; s.hind[1] = {-39.f, 21.f, 76.f}; s.hind[2] = {-66.f, 16.f, 48.f}; s.hind[3] = {-63.f, 15.f, 18.f}; s.hind[4] = {-55.f, 15.f, 7.5f}; s.hind[5] = {-46.f, 15.f, 0.f};
	s.seat = {0.f, 0.f, 141.f}; s.stirrup = {8.f, 37.f, 74.f}; s.bit = {102.3f, 7.6f, 148.1f}; s.horn = {27.f, 0.f, 151.f}; s.hold = {17.f, 13.f, 5.f};
	return s;
}
/** A lynx: high behind, short in the back, a round head and a stump of a tail. */
HorseShape Cat()
{
	HorseShape s;
	s.pelvis = {-44.f, 0.f, 115.f}; s.loin = {-8.f, 0.f, 113.f}; s.chest = {27.f, 0.f, 105.f};
	s.neck[0] = {46.f, 0.f, 113.f}; s.neck[1] = {59.f, 0.f, 129.f}; s.neck[2] = {69.f, 0.f, 144.f};
	s.head = {79.f, 0.f, 157.f}; s.muzzle = {108.f, 0.f, 147.f}; s.jaw = {83.f, 0.f, 147.f}; s.ear = {73.f, 10.f, 172.f};
	s.mane[0] = {42.f, 0.f, 96.f}; s.mane[1] = {56.f, 0.f, 108.f}; s.mane[2] = {68.f, 0.f, 121.f}; s.mane[3] = {78.f, 0.f, 135.f};        // chest and cheek ruff
	s.dock = {-72.f, 0.f, 121.f}; s.tail = 6.f;
	s.fore[0] = {21.f, 10.f, 124.f}; s.fore[1] = {49.f, 16.f, 90.f}; s.fore[2] = {28.f, 15.f, 70.f}; s.fore[3] = {32.f, 13.f, 30.f}; s.fore[4] = {36.f, 13.f, 10.f}; s.fore[5] = {44.f, 13.f, 5.5f}; s.fore[6] = {56.f, 13.f, 0.f};
	s.hind[0] = {-48.f, 13.f, 107.f}; s.hind[1] = {-31.f, 18.f, 79.f}; s.hind[2] = {-63.f, 13.f, 41.f}; s.hind[3] = {-58.f, 12.f, 10.f}; s.hind[4] = {-50.f, 12.f, 5.5f}; s.hind[5] = {-38.f, 12.f, 0.f};
	s.seat = {0.f, 0.f, 135.f}; s.stirrup = {-6.f, 27.f, 72.f}; s.bit = {47.f, 19.5f, 124.5f}; s.collar = true; s.horn = {27.f, 0.f, 143.f}; s.hold = {17.f, 13.f, 4.f};
	return s;
}

/** Four beats at a walk, two at a trot, three at a canter, four again at a gallop. */
Build Horse()
{
	Build b;
	b.land[0] = {{0.25f, 0.50f, 0.32f, 0.36f, 0.38f}}; b.land[1] = {{0.75f, 1.00f, 0.62f, 0.50f, 0.50f}}; b.land[2] = {{0.f, 0.f, 0.f, 0.f, 0.f}}; b.land[3] = {{0.50f, 0.50f, 0.30f, 0.14f, 0.12f}};
	b.duty = {{0.62f, 0.42f, 0.31f, 0.205f, 0.168f}}; b.reach = {{165.f, 250.f, 330.f, 500.f, 655.f}};
	b.liftFore = {{13.f, 23.f, 30.f, 42.f, 50.f}}; b.liftHind = {{10.f, 17.f, 22.f, 30.f, 35.f}}; b.foldFore = {{46.f, 62.f, 70.f, 84.f, 90.f}}; b.foldHind = {{34.f, 46.f, 50.f, 58.f, 62.f}};
	b.bob = {{0.f, 0.f, 4.5f, 6.f, 5.5f}}; b.bobAt = {{0.92f, 0.92f, 0.93f, 0.85f, 0.84f}}; b.bounce = {{1.1f, 3.8f, 0.f, 0.f, 0.f}};
	b.pitch = {{0.f, 0.f, 5.f, 3.8f, 3.2f}}; b.pitchAt = {{0.08f, 0.08f, 0.08f, 0.05f, 0.05f}}; b.flex = {{0.f, 0.f, 3.f, 5.f, 6.f}}; b.flexAt = {{0.90f, 0.90f, 0.90f, 0.90f, 0.90f}};
	b.neck = {{-6.f, 5.f, 1.f, -12.f, -20.f}}; b.nose = {{2.f, -4.f, 2.f, 12.f, 18.f}}; b.nod = {{0.f, 0.f, 4.f, 5.f, 5.f}}; b.nodTwice = {{3.4f, 0.8f, 0.f, 0.f, 0.f}};
	return b;
}
/** The horse's beats on heavier feet: shorter strides, more of them, and little daylight under the belly. */
Build Heavy()
{
	Build b = Horse();
	b.duty = {{0.64f, 0.46f, 0.34f, 0.225f, 0.180f}}; b.reach = {{150.f, 222.f, 295.f, 450.f, 590.f}};
	b.liftFore = {{14.f, 25.f, 27.f, 34.f, 39.f}}; b.liftHind = {{10.f, 17.f, 19.f, 24.f, 28.f}}; b.foldFore = {{50.f, 66.f, 66.f, 74.f, 78.f}}; b.foldHind = {{34.f, 46.f, 46.f, 50.f, 54.f}};
	b.bob = {{0.f, 0.f, 4.f, 5.f, 4.6f}}; b.bounce = {{1.4f, 4.6f, 0.f, 0.f, 0.f}}; b.pitch = {{0.f, 0.f, 4.2f, 3.4f, 3.f}}; b.flex = {{0.f, 0.f, 2.f, 3.5f, 4.f}};
	b.neck = {{-7.f, 3.f, 0.f, -9.f, -14.f}}; b.nod = {{0.f, 0.f, 5.f, 6.5f, 7.f}}; b.nodTwice = {{4.6f, 1.2f, 0.f, 0.f, 0.f}};
	b.step[0] = 106.f; b.step[1] = 109.f; b.size = 0.9f; b.narrow = 0.30f; b.look = 160.f; b.rear = 27.f; b.hair = 0.8f;
	b.tuckFore = {4.f, 0.f, 42.f}; b.reachDown = {30.f, 0.f, 5.f}; b.gather = {10.f, 0.f, 28.f}; b.trail = {-44.f, 0.f, 13.f};
	return b;
}
/** A stag trots high and gallops in long arcs, all four feet folded under it between them. */
Build Springing()
{
	Build b = Horse();
	b.land[0] = {{0.25f, 0.50f, 0.36f, 0.42f, 0.44f}}; b.land[1] = {{0.75f, 1.00f, 0.60f, 0.53f, 0.54f}}; b.land[3] = {{0.50f, 0.50f, 0.24f, 0.10f, 0.08f}};
	b.duty = {{0.60f, 0.37f, 0.265f, 0.180f, 0.155f}}; b.reach = {{170.f, 280.f, 395.f, 575.f, 700.f}};
	b.liftFore = {{16.f, 34.f, 42.f, 54.f, 60.f}}; b.liftHind = {{12.f, 24.f, 30.f, 38.f, 42.f}}; b.foldFore = {{52.f, 74.f, 82.f, 94.f, 98.f}}; b.foldHind = {{36.f, 50.f, 56.f, 62.f, 64.f}};
	b.bob = {{0.f, 0.f, 7.f, 9.5f, 9.f}}; b.bobAt = {{0.92f, 0.92f, 0.86f, 0.78f, 0.76f}}; b.bounce = {{1.2f, 5.2f, 0.f, 0.f, 0.f}};
	b.pitch = {{0.f, 0.f, 6.f, 5.6f, 5.f}}; b.flex = {{0.f, 0.f, 4.f, 6.f, 7.f}}; b.flexAt = {{0.88f, 0.88f, 0.86f, 0.82f, 0.82f}};
	b.neck = {{-3.f, 3.f, 0.f, -7.f, -12.f}}; b.nose = {{0.f, -2.f, 2.f, 8.f, 12.f}}; b.nodTwice = {{5.2f, 1.2f, 0.f, 0.f, 0.f}}; b.nod = {{0.f, 0.f, 3.f, 3.5f, 4.f}};
	b.step[0] = 110.f; b.step[1] = 114.f; b.narrow = 0.30f; b.look = 190.f; b.ears = 26.f; b.hair = 0.35f; b.leapUp = 21.f; b.leapDown = -14.f;
	b.tuckFore = {2.f, 0.f, 58.f}; b.reachDown = {36.f, 0.f, 5.f}; b.gather = {14.f, 0.f, 42.f}; b.trail = {-46.f, 0.f, 22.f}; b.foldUp = 98.f;
	b.tailRest = {-0.55f, 0.f, -0.84f}; b.tailFly = {-0.55f, 0.f, 0.84f}; b.tailHold = 0.85f; b.tailStiff = 0.8f; b.tailUp = {0.f, 0.f, 1.f}; b.tailWild = 0.05f;          // up goes the flag
	return b;
}
/** Short quick steps under a heavy front, and a gallop that rocks from both hind feet to both fore feet. */
Build Butting()
{
	Build b = Horse();
	b.land[0] = {{0.25f, 0.50f, 0.42f, 0.46f, 0.47f}}; b.land[1] = {{0.75f, 1.00f, 0.60f, 0.55f, 0.55f}}; b.land[3] = {{0.50f, 0.50f, 0.18f, 0.09f, 0.08f}};
	b.duty = {{0.64f, 0.46f, 0.325f, 0.215f, 0.180f}}; b.reach = {{132.f, 196.f, 270.f, 415.f, 545.f}};
	b.liftFore = {{12.f, 21.f, 27.f, 36.f, 40.f}}; b.liftHind = {{10.f, 16.f, 21.f, 28.f, 32.f}}; b.foldFore = {{50.f, 64.f, 72.f, 82.f, 86.f}}; b.foldHind = {{34.f, 44.f, 48.f, 54.f, 58.f}};
	b.bob = {{0.f, 0.f, 6.f, 7.f, 6.5f}}; b.bobAt = {{0.92f, 0.92f, 0.84f, 0.78f, 0.76f}}; b.bounce = {{1.3f, 3.6f, 0.f, 0.f, 0.f}};
	b.pitch = {{0.f, 0.f, 7.f, 7.f, 6.f}}; b.flex = {{0.f, 0.f, 3.f, 5.f, 6.f}}; b.flexAt = {{0.88f, 0.88f, 0.86f, 0.82f, 0.82f}};
	b.neck = {{-5.f, 0.f, -2.f, -10.f, -14.f}}; b.nose = {{2.f, 0.f, 0.f, 4.f, 8.f}}; b.nod = {{0.f, 0.f, 4.f, 5.f, 5.f}}; b.nodTwice = {{3.6f, 1.f, 0.f, 0.f, 0.f}};
	b.step[0] = 98.f; b.step[1] = 101.f; b.size = 0.84f; b.narrow = 0.22f; b.look = 150.f; b.ears = 14.f; b.hair = 0.3f; b.rear = 36.f; b.leapUp = 23.f; b.leapDown = -17.f;
	b.tuckFore = {2.f, 0.f, 44.f}; b.reachDown = {26.f, 0.f, 5.f}; b.gather = {16.f, 0.f, 30.f}; b.trail = {-40.f, 0.f, 12.f}; b.foldUp = 92.f;
	b.tailRest = {-0.55f, 0.f, -0.84f}; b.tailFly = {-0.80f, 0.f, 0.60f}; b.tailHold = 0.85f; b.tailStiff = 0.8f; b.tailUp = {0.f, 0.f, 1.f}; b.tailWild = 0.05f;
	return b;
}
/** Paws and a back like a bow. At speed both hind feet pass the fore feet, and twice a stride nothing touches the ground. */
Build Bounding()
{
	Build b = Horse();
	b.land[0] = {{0.25f, 0.50f, 0.42f, 0.46f, 0.46f}}; b.land[1] = {{0.75f, 1.00f, 0.60f, 0.555f, 0.55f}}; b.land[3] = {{0.50f, 0.50f, 0.17f, 0.095f, 0.085f}};
	b.duty = {{0.60f, 0.42f, 0.285f, 0.178f, 0.150f}}; b.reach = {{150.f, 224.f, 335.f, 540.f, 660.f}};
	b.liftFore = {{12.f, 19.f, 25.f, 33.f, 38.f}}; b.liftHind = {{9.f, 14.f, 20.f, 27.f, 31.f}}; b.foldFore = {{44.f, 54.f, 62.f, 74.f, 78.f}}; b.foldHind = {{28.f, 36.f, 42.f, 50.f, 54.f}};
	b.bob = {{0.f, 0.f, 5.5f, 6.5f, 6.f}}; b.bobAt = {{0.92f, 0.92f, 0.82f, 0.76f, 0.74f}}; b.bounce = {{0.8f, 2.6f, 1.2f, 2.0f, 2.4f}};
	b.pitch = {{0.f, 0.f, 6.f, 6.5f, 6.f}}; b.pitchAt = {{0.08f, 0.08f, 0.10f, 0.12f, 0.12f}}; b.flex = {{0.8f, 1.5f, 7.5f, 11.f, 12.5f}}; b.flexAt = {{0.90f, 0.90f, 0.82f, 0.80f, 0.80f}};
	b.neck = {{-8.f, -2.f, -4.f, -13.f, -17.f}}; b.nose = {{4.f, 2.f, 4.f, 11.f, 15.f}}; b.nod = {{0.f, 0.f, -3.f, -5.f, -6.f}}; b.nodTwice = {{2.2f, 0.6f, 0.f, 0.f, 0.f}};
	b.step[0] = 100.f; b.step[1] = 104.f; b.size = 0.85f; b.shut = 30.f; b.narrow = 0.42f; b.look = 145.f; b.ears = 40.f; b.hair = 0.45f; b.bend = 1.35f;
	b.roll[0] = 22.f; b.roll[1] = 50.f; b.sink[0] = 3.f; b.sink[1] = 12.f; b.sink[2] = 10.f; b.rear = 20.f; b.leapUp = 19.f; b.leapDown = -17.f;
	b.tuckFore = {24.f, 0.f, 34.f}; b.reachDown = {38.f, 0.f, 3.f}; b.gather = {26.f, 0.f, 24.f}; b.trail = {-52.f, 0.f, 12.f}; b.foldUp = 62.f; b.foldDown = 22.f; b.foldTrail = 60.f;
	return b;
}
Build WolfBuild()
{
	Build b = Bounding();
	b.tailRest = {-0.52f, 0.f, -0.86f}; b.tailFly = {-0.99f, 0.f, -0.12f}; b.tailHold = 0.42f; b.tailStiff = 0.05f; b.tailWild = 0.45f;
	return b;
}
/** The lynx carries itself lower at a walk and leaps farther: longer hind legs, softer feet. */
Build CatBuild()
{
	Build b = Bounding();
	b.reach = {{146.f, 216.f, 345.f, 570.f, 690.f}}; b.duty = {{0.64f, 0.44f, 0.280f, 0.170f, 0.146f}};
	b.land[0] = {{0.25f, 0.50f, 0.44f, 0.48f, 0.48f}}; b.land[1] = {{0.75f, 1.00f, 0.58f, 0.545f, 0.54f}}; b.land[3] = {{0.50f, 0.50f, 0.13f, 0.055f, 0.045f}};
	b.flex = {{1.5f, 2.f, 9.f, 13.f, 14.5f}}; b.bounce = {{0.5f, 1.6f, 1.f, 1.8f, 2.2f}}; b.bob = {{0.f, 0.f, 6.f, 7.5f, 7.f}}; b.neck = {{-15.f, -8.f, -6.f, -12.f, -16.f}}; b.nose = {{13.f, 8.f, 6.f, 11.f, 14.f}};
	b.nodTwice = {{1.2f, 0.4f, 0.f, 0.f, 0.f}}; b.sink[0] = 3.f; b.sink[1] = 13.f; b.sink[2] = 11.f; b.look = 150.f; b.ears = 34.f; b.hair = 0.25f; b.leapUp = 22.f; b.leapDown = -20.f;
	b.tailRest = {-0.60f, 0.f, -0.80f}; b.tailFly = {-0.86f, 0.f, 0.50f}; b.tailHold = 0.85f; b.tailStiff = 0.8f; b.tailUp = {0.f, 0.f, 1.f}; b.tailWild = 0.08f;
	return b;
}
} // namespace

const HorseShape& GetShape(Mount m)
{
	static const HorseShape all[kMounts] = {HorseShape(), Stag(), Wolf(), Cob(), Ram(), Cat()};
	return all[static_cast<int>(m)];
}
const Build& GetBuild(Mount m)
{
	static const Build all[kMounts] = {Horse(), Springing(), WolfBuild(), Heavy(), Butting(), CatBuild()};
	return all[static_cast<int>(m)];
}
} // namespace ab
