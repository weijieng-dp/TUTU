/*!
@file       BroadPhaseGrid.cpp
@author     Zhang Mingyang (mingyang.zhang) (100%)
@date       25/09/2025

This file implements the [BroadPhaseGrid] system used for broad-phase
collision detection. It updates grid cell occupancy for entities, clears
bitsets each frame, and generates candidate pairs based on overlapping
row and column bitsets for efficient narrow-phase testing.

Copyright (C) 2026 DigiPen Institute of Technology.
All rights reserved.
/*____________________________________________________________________________*/
#include "pch.h"
#include "BroadPhaseGrid.h"
#include <algorithm>
#include <cmath>

// Hash helper for storing unique pairs
struct PairHash {

    std::size_t operator()(const std::pair<int, int>& p) const noexcept {
        return std::hash<int>()(p.first) ^ (std::hash<int>()(p.second) << 1);
    }
};

// Clear all state
void BroadPhaseGrid::Clear(){

    for (auto& row : rowBits) row.second.reset();
    for (auto& col : colBits) col.second.reset();
    entityBounds.clear();
    gridEntities.clear();
}

// Convert world-space position to grid cell index
std::pair<int, int> BroadPhaseGrid::WorldToCell(const Vec2& pos){

    // bottom-left of the grid tile starts from 0, 0
    // the offset helps shift the center of 0, 0 grid to 0, 0
#if TUTU_LEGACY_COLLISION
    int col = static_cast<int>((pos.x - GRID_CELL_SIZE / 2) / GRID_CELL_SIZE);
    int row = static_cast<int>((pos.y - GRID_CELL_SIZE / 2) / GRID_CELL_SIZE);
#else
    // floor, not a plain int cast: the cast rounds toward zero, so -0.9 and +0.9 both became
    // cell 0 and the cell around the origin was twice as wide/tall as the others.
    int col = static_cast<int>(std::floor((pos.x - GRID_CELL_SIZE / 2) / GRID_CELL_SIZE));
    int row = static_cast<int>(std::floor((pos.y - GRID_CELL_SIZE / 2) / GRID_CELL_SIZE));
#endif


    //int col = static_cast<int>((pos.x + (GRID_COLS / 2) * GRID_CELL_SIZE) / GRID_CELL_SIZE);
    //int row = static_cast<int>((pos.y) / GRID_CELL_SIZE);
    //col = std::clamp(col, 0, GRID_COLS - 1);
    //row = std::clamp(row, 0, GRID_ROWS - 1);
    return { col, row };
}

// Full rebuild (used only on first frame or mass reset)
void BroadPhaseGrid::InsertEntities(Registry& registry){

    Clear();

    auto entities = registry.GetEntitiesWithComponents<TransformComponent, CollisionComponent>();
    for (auto e : entities) {
        UpdateEntity(registry, e);
    }
}

// Incremental update of one entity's row/column occupancy
void BroadPhaseGrid::UpdateEntity(Registry& registry, int e){

    auto* collisionComp = registry.GetComponent<CollisionComponent>(e);
    if (!collisionComp) return;

    Vec2 min = collisionComp->worldMin;
    Vec2 max = collisionComp->worldMax;

    auto [minCol, minRow] = WorldToCell(min);
    auto [maxCol, maxRow] = WorldToCell(max);

    // Remove previous bits if they exist

    auto it = entityBounds.find(e);
    if (it != entityBounds.end()) {
        for (int y = it->second.minRow; y <= it->second.maxRow; ++y) {
            rowBits[y].reset(e);
        }
        for (int x = it->second.minCol; x <= it->second.maxCol; ++x) {
            colBits[x].reset(e);
        }
        it->second = { minRow, maxRow, minCol, maxCol };
    }
    else {
#if TUTU_LEGACY_COLLISION
        rowBits.insert({ e , std::bitset<MAX_ENTITIES>{} });
        colBits.insert({ e , std::bitset<MAX_ENTITIES>{} });
        
        entityBounds.insert({ e , { minRow, maxRow, minCol, maxCol } });
#else
        // Note: rowBits/colBits are keyed by row/column index and are created on demand by
        // rowBits[y] / colBits[x] below. This used to insert an entry keyed by the ENTITY id,
        // which added an empty row and column per collider ever seen and made
        // GetCandidatePairs (rows x cols) slower the longer a scene ran.
        entityBounds.insert({ e , { minRow, maxRow, minCol, maxCol } });
        gridEntities.push_back(e);
#endif
    }

    // Set new bits
    for (int y = minRow; y <= maxRow; ++y){
        rowBits[y].set(e);
    }
    for (int x = minCol; x <= maxCol; ++x){
        colBits[x].set(e);
    }
}

// Remove an entity from the grid
void BroadPhaseGrid::RemoveEntity(int e){

    auto it = entityBounds.find(e);
    if (it == entityBounds.end()) return;

    for (int y = it->second.minRow; y <= it->second.maxRow; ++y){
        rowBits[y].reset(e);
    }
    for (int x = it->second.minCol; x <= it->second.maxCol; ++x){
        colBits[x].reset(e);
    }

    entityBounds.erase(it);
}
#define UNUSED_PARAMETER(x) (void)(x)
// Broad-phase candidate pair generation
void BroadPhaseGrid::GetCandidatePairs(std::vector<std::pair<EntityRegistry::Entity, EntityRegistry::Entity>>& outPairs){
    auto const & physStorage = CEO::Get<Registry>()->GetStorage<PhysicsComponent>();
#if TUTU_LEGACY_COLLISION
    auto const& hierStorage = CEO::Get<Registry>()->GetStorage<HierarchyComponnent>();
    outPairs.clear();
#else
    auto const& hierStorage = CEO::Get<Registry>()->GetStorage<HierarchyComponnent>();
    auto const& collStorage = CEO::Get<Registry>()->GetStorage<CollisionComponent>();
    outPairs.clear();
#endif
    //std::unordered_set<std::pair<int, int>, PairHash> uniquePairs;

    auto findPhysicsComp = [&](EntityRegistry::Entity ent)->bool {
        EntityRegistry::Entity currEnt = ent;
        do {
            if(physStorage->Get(currEnt)) return true;
            currEnt = hierStorage->Get(currEnt)->parent;
        } while (hierStorage->Get(currEnt));
        return false;
        };

#if TUTU_LEGACY_COLLISION
    for (auto& row: rowBits) {

        if (!row.second.any()) continue; // skip empty rows

        for (auto& col: colBits) {

            if (!col.second.any()) continue; // skip empty columns

            std::bitset<MAX_ENTITIES> intersection = row.second & col.second;
            if (!intersection.any()) continue; // skip empty intersections

            // Collect entities in this intersection
            std::vector<int> entities;
            entities.reserve(16);
            for (int i = 0; i < MAX_ENTITIES; ++i){
                if (intersection.test(i)){
                    entities.push_back(i);
                }
            }

            // Add unique candidate pairs
            for (size_t i = 0; i < entities.size(); ++i){
                for (size_t j = i + 1; j < entities.size(); ++j){
                    int a = entities[i], b = entities[j];
                    if (a > b) std::swap(a, b);
                    if (findPhysicsComp(a) || findPhysicsComp(b))
                        outPairs.emplace_back(a, b);
                }
            }
        }
    }
#else
    // Cheap AABB reject using the bounds CollisionSystem::Update computed this step, done
    // before the hierarchy walk in findPhysicsComp. A little slack covers objects that get
    // pushed by resolution later in the same step. Touching counts as overlapping.
    constexpr float boundsSlack = 2.f;
    auto boundsOverlap = [&](EntityRegistry::Entity a, EntityRegistry::Entity b)->bool {
        const CollisionComponent* ca = collStorage->Get(a);
        const CollisionComponent* cb = collStorage->Get(b);
        if (!ca || !cb) return true; // let the narrow phase decide
        return !(ca->worldMax.x + boundsSlack < cb->worldMin.x || cb->worldMax.x + boundsSlack < ca->worldMin.x ||
                 ca->worldMax.y + boundsSlack < cb->worldMin.y || cb->worldMax.y + boundsSlack < ca->worldMin.y);
        };

    // Only visit rows/columns that actually hold something
    std::vector<const std::bitset<MAX_ENTITIES>*> rows, cols;
    for (auto& row : rowBits) if (row.second.any()) rows.push_back(&row.second);
    for (auto& col : colBits) if (col.second.any()) cols.push_back(&col.second);

    std::vector<int> entities;
    entities.reserve(32);
    for (auto const* row : rows) {
        for (auto const* col : cols) {

            std::bitset<MAX_ENTITIES> intersection = *row & *col;
            if (!intersection.any()) continue; // skip empty cells

            // Collect entities in this cell (scan only entities that were inserted)
            entities.clear();
            for (int e : gridEntities) {
                if (intersection.test(e)) entities.push_back(e);
            }

            for (size_t i = 0; i < entities.size(); ++i){
                for (size_t j = i + 1; j < entities.size(); ++j){
                    int a = entities[i], b = entities[j];
                    if (a > b) std::swap(a, b);
                    if (!boundsOverlap(a, b)) continue;
                    if (findPhysicsComp(a) || findPhysicsComp(b))
                        outPairs.emplace_back(a, b);
                }
            }
        }
    }

    // Two colliders that share several cells are found once per shared cell. Keep one copy,
    // otherwise they are resolved several times per step and OnCollisionEnter /
    // OnTriggerEnter fire more than once (e.g. double hits).
    std::sort(outPairs.begin(), outPairs.end());
    outPairs.erase(std::unique(outPairs.begin(), outPairs.end()), outPairs.end());
#endif

    // Copy unique pairs to output
    //outPairs.reserve(uniquePairs.size());
    //for (const auto& aUniqPair : uniquePairs){
    //    outPairs.emplace_back(aUniqPair.first, aUniqPair.second);
    //}
}
#undef UNUSED_PARAMETER

