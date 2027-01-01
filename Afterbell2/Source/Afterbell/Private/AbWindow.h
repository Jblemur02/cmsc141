#pragma once
#include "CoreMinimal.h"

/** Keeps the keys of the game from the menu of its window. Does nothing in the editor and on other systems. */
namespace AbWindow
{
	/** Asked every frame, because the window comes some time after the game. Does something only the first time it finds one. */
	void Keep();
	void Release();
}
