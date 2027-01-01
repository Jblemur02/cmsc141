"""The surfaces of the armor, one line for each. Run it to write rows/Armor.json."""
import json, sys
F = {
 # Crownreach: ink, wet slate, pale plumes
 "heron_ink": ("Cloth", (.052, .060, .082), .95, 0, .8), "heron_slate": ("Cloth", (.17, .215, .27), 1, 0, .9), "heron_plume": ("Hair", (.34, .41, .48), 1.1, 0, .5), "heron_pale": ("Hair", (.86, .86, .80), 1.1, 0, .5),
 # Cedar Vale: moss, leaves, bark and cord
 "moss_cloth": ("Grass", (.55, .62, .34), 1.05, 0, 1), "moss_leaf": ("Cloth", (.13, .20, .065), .95, 0, .7), "moss_pale": ("Cloth", (.30, .34, .13), 1, 0, .7), "moss_bark": ("Bark", (1.5, 1.1, .72), 1, 0, .6),
 # Drowned Harbor: verdigris, shell, rope and coral
 "reef_scale": ("Bronze", (.42, .95, 1.0), .95, .85, 0), "reef_shell": ("Plain", (.98, .82, .66), .62, 0, .2), "reef_coral": ("Plain", (.62, .17, .105), .95, 0, .3), "reef_cloth": ("Cloth", (.055, .125, .15), 1, 0, 1),
 # The Ash Steps: fired clay, soot, iron and embers
 "kiln_plate": ("Plain", (.30, .105, .055), .80, .15, .1), "kiln_soot": ("Plain", (.075, .068, .066), .95, .35, .2), "kiln_cloth": ("Cloth", (.095, .070, .062), 1.05, 0, .8), "kiln_ember": ("Glow", (1.0, .36, .07), 3.2, 0, 0),
 # White Crown: fur, felt, pale leather
 "snow_fur": ("Hair", (.98, .96, .92), 1.3, 0, .5), "snow_felt": ("Cloth", (.27, .33, .42), 1.1, 0, .9), "snow_hide": ("Plain", (.42, .33, .24), 1.0, 0, .5),
 # The Hanging Court: silk in cream and dusk, thread of gold
 "silk_cream": ("Cloth", (1.30, 1.16, .96), .62, 0, .6), "silk_dusk": ("Cloth", (.30, .135, .20), .58, 0, .6), "silk_gold": ("Plain", (1.5, .98, .40), .55, 1, 0),
 # Reed Delta: river glass, reed and dark mail
 "river_mail": ("Cloth", (.115, .15, .165), .62, .8, 1.3), "river_glass": ("Plain", (.085, .30, .285), .14, .45, 0), "river_reed": ("Rope", (1.25, 1.2, .72), 1, 0, .8), "river_cloth": ("Cloth", (.07, .165, .165), 1, 0, 1),
 # Ochre Expanse: hide, sun-bleached cloth, horn
 "dune_hide": ("Hide", (.47, .265, .125), 1.05, 0, .4), "dune_cloth": ("Cloth", (.78, .56, .31), 1.1, 0, .8), "dune_dark": ("Plain", (.20, .095, .045), .9, 0, .4), "dune_horn": ("Bark", (4.2, 3.4, 2.4), .7, 0, .2),
 # Basalt March: columns, black iron, a seam of heat
 "fault_basalt": ("Rock", (.52, .54, .60), 1, .1, .2), "fault_iron": ("Plain", (.20, .205, .225), .72, .9, .1), "fault_cloth": ("Cloth", (.085, .080, .088), 1.05, 0, .8), "fault_seam": ("Glow", (1.0, .44, .12), 2.2, 0, 0),
 # Orchard of Names: bark, thorns, red leaves and paper names
 "thorn_bark": ("Bark", (1.9, 1.25, 1.0), 1, 0, .5), "thorn_cloth": ("Cloth", (.17, .052, .048), 1, 0, .9), "thorn_leaf": ("Cloth", (.42, .075, .040), .95, 0, .6), "thorn_paper": ("Paper", (.95, .86, .68), 1, 0, .8),
 # Mirror Coast: mirror steel, salt white, a hint of sky
 "prism_steel": ("Plain", (.50, .55, .63), .30, 1, 0), "prism_mail": ("Cloth", (.27, .30, .36), .55, .85, 1.3), "prism_cloth": ("Cloth", (.235, .30, .41), .9, 0, .9), "prism_edge": ("Plain", (.52, .70, .92), .16, .6, 0),
 # Stillwater Reach: undyed cloth, ink borders, wooden beads, water blue
 "cross_robe": ("Cloth", (.60, .62, .60), 1.05, 0, 1), "cross_blue": ("Cloth", (.085, .17, .235), 1, 0, 1), "cross_bead": ("Bark", (1.9, 1.2, .78), .7, 0, .3), "cross_straw": ("Rope", (1.55, 1.25, .78), 1.05, 0, .8),
 # The eight old schools. What several of them are made of: lacquer, blued iron, steel, fine mail, gold, bone and straw
 "east_lacquer": ("Plain", (.030, .027, .029), .36, .1, 0), "east_iron": ("Plain", (.105, .108, .118), .58, .9, .1), "east_steel": ("Plain", (.46, .47, .50), .36, 1, 0), "east_mail": ("Cloth", (.13, .135, .15), .62, .8, 1.2), "east_gold": ("Plain", (1.45, .90, .32), .42, 1, 0), "east_bone": ("Bark", (4.6, 3.9, 2.9), .62, 0, .2), "east_straw": ("Rope", (1.75, 1.40, .80), 1.0, 0, .8), "east_hair": ("Hair", (.74, .72, .68), 1.0, 0, .5),
 # Benikura: laces of deep red over black lacquer
 "beni_lace": ("Cloth", (.52, .040, .034), .80, 0, .8), "beni_red": ("Plain", (.40, .036, .026), .34, .05, 0), "beni_cloth": ("Cloth", (.085, .030, .034), .95, 0, .9),
 # Tsukihara: black and gold, and the white mane of a general
 "tsuki_lace": ("Cloth", (.80, .48, .14), .72, 0, .7), "tsuki_gilt": ("Plain", (.98, .58, .20), .50, .9, 0), "tsuki_coat": ("Cloth", (.040, .038, .050), .70, 0, .8), "tsuki_lining": ("Cloth", (.62, .40, .13), .6, 0, .7), "tsuki_mane": ("Hair", (1.02, 1.0, .95), 1.1, 0, .5),
 # Nagare: cloth that has seen every weather
 "naga_haori": ("Cloth", (.155, .215, .285), 1.1, 0, 1), "naga_under": ("Cloth", (.46, .36, .25), 1.1, 0, 1), "naga_hakama": ("Cloth", (.125, .110, .100), 1.1, 0, 1), "naga_wrap": ("Cloth", (.78, .70, .56), 1.1, 0, .9), "naga_lace": ("Cloth", (.34, .115, .060), 1, 0, .8),
 # Sumikage: the blue of a night without a moon
 "sumi_cloth": ("Cloth", (.036, .041, .066), 1.0, 0, .9), "sumi_indigo": ("Cloth", (.060, .088, .205), .95, 0, .9), "sumi_wrap": ("Cloth", (.100, .108, .138), 1.05, 0, .9),
 # Zakuro: dark grey, and a red like the inside of the fruit
 "zaku_cloth": ("Cloth", (.088, .088, .096), 1.0, 0, .9), "zaku_dark": ("Cloth", (.036, .034, .038), 1.0, 0, .9), "zaku_red": ("Cloth", (.40, .018, .024), .85, 0, .9),
 # Onigara: a demon's face, dark plates, cords like ropes of blood, and fur
 "oni_face": ("Plain", (.50, .038, .022), .38, .05, 0), "oni_plate": ("Plain", (.075, .066, .072), .55, .75, .1), "oni_cord": ("Rope", (1.35, .13, .085), .95, 0, .7), "oni_fur": ("Hair", (.145, .105, .080), 1.3, 0, .5), "oni_mane": ("Hair", (.50, .050, .030), 1.1, 0, .5), "oni_cloth": ("Cloth", (.070, .052, .052), 1.05, 0, .9),
 # Shirabi: a white fox at a red gate
 "shira_white": ("Cloth", (1.12, 1.09, 1.03), .9, 0, .8), "shira_red": ("Cloth", (.88, .115, .035), .85, 0, .8), "shira_mask": ("Plain", (1.18, 1.14, 1.06), .32, 0, 0), "shira_paint": ("Plain", (.78, .050, .030), .4, 0, 0), "shira_rope": ("Rope", (2.5, 2.25, 1.85), 1.0, 0, .8), "shira_paper": ("Paper", (1.15, 1.12, 1.05), 1, 0, .8), "shira_fur": ("Hair", (1.18, 1.13, 1.06), 1.2, 0, .5),
 # Hachisu: white cowl, dark robe, orange laces, and beads like chestnuts
 "hachi_cowl": ("Cloth", (1.00, .95, .84), 1.0, 0, .9), "hachi_robe": ("Cloth", (.070, .056, .072), 1.0, 0, .9), "hachi_lace": ("Cloth", (.72, .26, .035), .85, 0, .8), "hachi_bead": ("Bark", (3.4, 1.55, .80), .42, 0, .2), "hachi_wood": ("Bark", (3.0, 1.9, 1.15), .9, 0, .5),
 # Fittings of every set
 "fit_bronze": ("Bronze", (1.25, 1.05, .78), .85, 1, 0), "fit_hide": ("Plain", (.13, .078, .050), .85, 0, .4), "fit_light": ("Glow", (1.0, .60, .20), 3.0, 0, 0),
}
if __name__ == "__main__":
    json.dump({"skin": False, "eye": False, "fabric": {k: [v[0], list(v[1]), v[2], v[3], v[4]] for k, v in F.items()}}, open(sys.argv[1], "w"), indent=1)
