/*!
@file       BroadPhaseGrid.h
@author     Zhang Mingyang (mingyang.zhang) (100%)
@date       25/09/2025

This file declares the [BroadPhaseGrid] class, which implements a spatial
partitioning grid used to accelerate collision detection by dividing the
world into fixed-size cells. It maintains row and column bitsets to
efficiently track entity positions and generate candidate collision pairs.

Copyright (C) 2026 DigiPen Institute of Technology.
All rights reserved.
/*____________________________________________________________________________*/
#pragma once
#include "Registry.h"
#include "Components.h"
#include <bitset>
#include <vector>
#include <array>
#include <unordered_map>

// ---------------------------------------------------------------------------
// TEMPORARY - before/after collision benchmark.
// 0 = fixed broad phase (640 cells, dedupe, AABB reject, max 4 fixed steps/frame)
// 1 = old broad phase (room-sized cells, no dedupe, up to 60 fixed steps/frame)
// Delete this switch and the TUTU_LEGACY_COLLISION blocks once you're done comparing.
#ifndef TUTU_LEGACY_COLLISION
#define TUTU_LEGACY_COLLISION 0
#endif
// ---------------------------------------------------------------------------

#if TUTU_LEGACY_COLLISION
constexpr int GRID_CELL_SIZE = 2080 + 320 + 160;
#else
// Cell size in world units. Keep it around 2x the size of a typical moving collider
// (enemy / projectile / tile). It used to be 2080 + 320 + 160 (= one whole room), which put
// every wall, enemy and projectile in a room into the same cell and made the broad phase
// test almost every pair. Tune this if needed: smaller = fewer pairs, more cells.
constexpr int GRID_CELL_SIZE = 640;
#endif
constexpr int MAX_ENTITIES = 2048;

class BroadPhaseGrid {
public:
    // Core API
    void Clear();
    void InsertEntities(Registry& registry); // optional full rebuild for first frame
    void UpdateEntity(Registry& registry, int entity);
    void RemoveEntity(int entity);
    void GetCandidatePairs(std::vector<std::pair<EntityRegistry::Entity, EntityRegistry::Entity>>& outPairs);
    std::unordered_map<int, std::bitset<MAX_ENTITIES>>& getRowBits() { return rowBits; }
    std::unordered_map<int, std::bitset<MAX_ENTITIES>>& getColBits() { return colBits; }

private:
    // Bitsets representing rows and columns
    std::unordered_map<int, std::bitset<MAX_ENTITIES>> rowBits;
    std::unordered_map<int, std::bitset<MAX_ENTITIES>> colBits;

    // Stores which rows/cols each entity currently occupies
    struct EntityGridBounds {
        int minRow, maxRow;
        int minCol, maxCol;
    };
    std::unordered_map<int, EntityGridBounds> entityBounds;

    // Entities inserted since the last Clear(), so pair generation only scans these
    // instead of all MAX_ENTITIES bits of every cell.
    std::vector<int> gridEntities;

    // Internal helpers
    std::pair<int, int> WorldToCell(const Vec2& pos);

    bool broadGridDebugEnabled{ false };
};
