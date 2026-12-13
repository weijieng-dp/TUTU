/**___________________________________________________________________________/
@file           MapSpawner.cpp
@author         Tan Jun Jie (t.junjie) (100%)
@date           03/02/2026 (DD/MM/YYYY)
@brief          Script that calls SpawnMapTiles() function to spawn in all map
				tiles on entry to Game.scene.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.
/*____________________________________________________________________________*/
#include "MapSpawner.h"
#include "../CoreLib/MapManager.h"
#include "../CoreLib/HierarchyManager.h"
#include "../CoreLib/Pathfind.h"

void MapSpawner::OnStart(Registry & )
{
	// calls SpawnMapTiles on the start of the script to spawn all the map tiles into Game.scene
	CEO::Get<MapManager>()->SpawnMapTiles();
};


void MapSpawner::OnUpdate(Registry & , float , bool )
{
	// Only the rooms around the player stay active, so a fuller map doesn't cost more per frame.
	// The minimap only frames the player's room, which is always one of the active rooms.
	CEO::Get<MapManager>()->UpdateActiveTiles(CEO::Get<Pathfind>()->GetPlayerPos());
};

void MapSpawner::OnFixedUpdate(Registry&, float, bool)
{
};
