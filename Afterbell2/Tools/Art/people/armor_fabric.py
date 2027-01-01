"""The surfaces of the armor, one line for each. Run it to write rows/Armor.json."""
import json, sys
F = {
 # Crownreach: ink, wet slate, pale plumes
 "heron_ink": ("Cloth", (.052, .060, .082), .95, 0, .8), "heron_slate": ("Cloth", (.17, .215, .27), 1, 0, .9), "heron_plume": ("Hair", (.34, .41, .48), 1.1, 0, .5), "heron_pale": ("Hair", (.86, .86, .80), 1.1, 0, .5),
 # Cedar Vale: moss, leaves, bark and cord
 "moss_cloth": ("Blanket", (1.05, 1.75, .85), 1.05, 0, 1), "moss_leaf": ("Cloth", (.13, .20, .065), .95, 0, .7), "moss_pale": ("Cloth", (.30, .34, .13), 1, 0, .7), "moss_bark": ("Bark", (1.5, 1.1, .72), 1, 0, .6),
 # Drowned Harbor: verdigris, shell, rope and coral
 "reef_scale": ("Bronze", (.42, .95, 1.0), .95, .85, 0), "reef_shell": ("Plain", (.98, .82, .66), .62, 0, .2), "reef_coral": ("Plain", (.62, .17, .105), .95, 0, .3), "reef_cloth": ("Cloth", (.055, .125, .15), 1, 0, 1),
 # The Ash Steps: fired clay, soot, iron and embers
 "kiln_plate": ("Plain", (.30, .105, .055), .80, .15, .1), "kiln_soot": ("Plain", (.075, .068, .066), .95, .35, .2), "kiln_cloth": ("Cloth", (.095, .070, .062), 1.05, 0, .8), "kiln_ember": ("Glow", (1.0, .36, .07), 3.2, 0, 0),
 # White Crown: fur, felt, pale leather
 "snow_fur": ("Hair", (.98, .96, .92), 1.3, 0, .5), "snow_felt": ("Cloth", (.27, .33, .42), 1.1, 0, .9), "snow_hide": ("Plain", (.42, .33, .24), 1.0, 0, .5),
 # The Hanging Court: silk in cream and dusk, thread of gold
 "silk_cream": ("Cloth", (1.30, 1.16, .96), .62, 0, .6), "silk_dusk": ("Cloth", (.30, .135, .20), .58, 0, .6), "silk_gold": ("Plain", (1.5, .98, .40), .55, 1, 0),
 # Reed Delta: river glass, reed and dark mail
 "river_mail": ("Blocks", (.42, .55, .58), .75, .8, .1), "river_glass": ("Plain", (.22, .72, .70), .16, .25, 0), "river_reed": ("Rope", (1.25, 1.2, .72), 1, 0, .8), "river_cloth": ("Cloth", (.07, .165, .165), 1, 0, 1),
 # Ochre Expanse: hide, sun-bleached cloth, horn
 "dune_hide": ("Hide", (.47, .265, .125), 1.05, 0, .4), "dune_cloth": ("Cloth", (.78, .56, .31), 1.1, 0, .8), "dune_dark": ("Plain", (.20, .095, .045), .9, 0, .4), "dune_horn": ("Bark", (4.2, 3.4, 2.4), .7, 0, .2),
 # Basalt March: columns, black iron, a seam of heat
 "fault_basalt": ("Rock", (.52, .54, .60), 1, .1, .2), "fault_iron": ("Plain", (.20, .205, .225), .72, .9, .1), "fault_cloth": ("Cloth", (.085, .080, .088), 1.05, 0, .8), "fault_seam": ("Glow", (1.0, .44, .12), 2.2, 0, 0),
 # Orchard of Names: bark, thorns, red leaves and paper names
 "thorn_bark": ("Bark", (1.9, 1.25, 1.0), 1, 0, .5), "thorn_cloth": ("Cloth", (.17, .052, .048), 1, 0, .9), "thorn_leaf": ("Cloth", (.42, .075, .040), .95, 0, .6), "thorn_paper": ("Paper", (.95, .86, .68), 1, 0, .8),
 # Mirror Coast: mirror steel, salt white, a hint of sky
 "prism_steel": ("Plain", (.92, .98, 1.10), .36, 1, 0), "prism_mail": ("Blocks", (1.15, 1.25, 1.45), .6, .9, .1), "prism_cloth": ("Cloth", (.235, .30, .41), .9, 0, .9), "prism_edge": ("Plain", (.62, .92, 1.35), .2, .5, 0),
 # Stillwater Reach: undyed cloth, ink borders, wooden beads, water blue
 "cross_robe": ("Cloth", (.60, .62, .60), 1.05, 0, 1), "cross_blue": ("Cloth", (.085, .17, .235), 1, 0, 1), "cross_bead": ("Bark", (1.9, 1.2, .78), .7, 0, .3), "cross_straw": ("Rope", (1.55, 1.25, .78), 1.05, 0, .8),
 # Fittings of every set
 "fit_bronze": ("Bronze", (1.25, 1.05, .78), .85, 1, 0), "fit_hide": ("Plain", (.13, .078, .050), .85, 0, .4), "fit_light": ("Glow", (1.0, .60, .20), 3.0, 0, 0),
}
if __name__ == "__main__":
    json.dump({"skin": False, "eye": False, "fabric": {k: [v[0], list(v[1]), v[2], v[3], v[4]] for k, v in F.items()}}, open(sys.argv[1], "w"), indent=1)
