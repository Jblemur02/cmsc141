"""The guardians whose bodies are not human. Importing this adds them to the list of looks."""
from cast import LOOKS
import antler, keel, kiln, regent, sculptor

GIANT, RICH = (1.0, .25, .085), (.93, .215, .075)  # shares of the triangles near, further off and far away
LOOKS.update({"AntlerKing": (antler.antlerking, GIANT, 1024), "GateSculptor": (sculptor.gatesculptor, GIANT, 1024), "KeelEater": (keel.keeleater, RICH, 1024), "KilnSaint": (kiln.kilnsaint, (.84, .20, .072), 1024), "PorcelainRegent": (regent.regent, RICH, 1024)})
