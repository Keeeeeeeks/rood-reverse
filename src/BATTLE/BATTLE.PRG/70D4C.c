#include "common.h"
#include "146C.h"
#include "30DB0.h"
#include "6E4CCPrivate.h"
#include "74088Private.h"
#include <abs.h>

#ifdef NON_MATCHING

int checkMoveDestination(func_800E78F4_t* state, vs_TilePosition dest)
{
    int x;
    int z;
    int y;
    int px;
    int pz;
    Actor* actor;

    if (state->unk38.x == dest.x && state->unk38.surface == 0
        && state->unk38.z == dest.z) {
        return 0;
    }

    x = dest.x;
    z = dest.z;
    y = getMovementHeight(x, z);
    px = x * 128 + 64;
    pz = z * 128 + 64;

    if (x >= ((u_char*)0x1F8003DC)[0] || z >= ((u_char*)0x1F8003DC)[1]) {
        return 0;
    }

    if ((*(u_short(**)[32])0x1F8003C0)[z][x] & ((state->unk32 << 8) | 0x80B0)) {
        return 0;
    }

    for (actor = vs_battle_actors[0]; actor != NULL; actor = actor->next) {
        func_800E78F4_t* other;
        D_800F4538_t* model;
        SVECTOR* position;
        int dx;
        int dy;
        int dz;
        int radius;

        if (actor->id == state->unk88) {
            continue;
        }

        model = D_800F4538[actor->id];
        other = ((func_800E78F4_t**)0x1F80037C)[actor->id];

        if (actor->id == 0 || (model->unk0.unkA_0 == 0 && model->unk0.unkA_3 == 0)) {
            position = &model->unk0.position;
        } else {
            position = &other->commandPosition;
        }

        // The original zero-extends vx and vz here (vy is signed), probably a bug so they
        // are signed here.
        dx = position->vx - px;
        dy = position->vy - y;
        dz = position->vz - pz;
        radius = other->collisionRadius + state->collisionRadius;

        if (ABS(dx) <= radius && ABS(dy) <= 128 && ABS(dz) <= radius) {
            return -1;
        }
    }

    return 1;
}

int checkMoveTransition(
    func_800E78F4_t* state, vs_TilePosition source, vs_TilePosition dest, int direction)
{
    int x;
    int z;
    int tile;
    int dx;
    int dz;
    int sourceHeight;
    int climb;
    int limit;
    short leftover;
    int adjacent;

    if (state->unk7 != 0) {
        return 0;
    }

    x = dest.x;
    z = dest.z;

    if (x >= ((u_char*)0x1F8003DC)[0] || z >= ((u_char*)0x1F8003DC)[1]) {
        return 0;
    }

    tile = (*(u_short(**)[32])0x1F8003C0)[z][x];

    if (tile & 0x30) {
        return 0;
    }

    // Potential bug in original, needs investigating.
    // The test against unk154[0] branches to the next instruction, so only unk132[0]
    // counts.
    if (state->unk2 == 0 && (tile & 0xF) != state->unk132[0]) {
        return 0;
    }

    dx = x - source.x;
    dz = z - source.z;
    sourceHeight = getMovementHeight(source.x, source.z);
    climb = getMovementHeight(x, z) - sourceHeight;
    leftover = (*(u_short(**)[32])0x1F8003BC)[z][x] << 6;

    // Potential bug in original, needs investigating.
    // When dx is negative the original negates dz instead, so dx keeps its sign.
    dz = ABS(dz);

    adjacent = dx < 2 && dz < 2;

    // In the original, state->unk3 is stored to $t3 before the potential call to
    // findBlockingActor, where it is clobbered. This looks like a bug and so the
    // accesses of state->unk3 are in theory more correct. Needs investigation.
    if (adjacent) {
        if (!((VS_SCRATCH_AT(D_1F8003D0_t*, 0x3D0)->actorCheckMask >> direction) & 1)) {
            leftover = 1 << direction;
        }
        if (findBlockingActor(state, direction) != 0) {
            return 0;
        }
    }

    if (!adjacent || state->unk3 != 0 || climb < 1) {
        if (state->moveRange < dx + dz) {
            return 0;
        }

        limit = (state->unk15E & 0xF8) ? 0x2000 : state->unkB0;

        if ((limit < climb) & state->unk3) {
            return 0;
        }
        if (climb < -limit) {
            return 0;
        }
    }

    if (state->unk5 == 0) {
        return 1;
    }

    if (state->unk89 == 1) {
        int reach = state->unkDC - 96;
        u_short(*halves)[2] = (void*)D_800F4538;
        int distance;

        // Potential bug in original, needs investigating.
        // The point is read from the D_800F4538 pointer array, not from the model an
        // entry points to, and the third argument is whatever the last call left in its
        // register.
        distance = func_800E4660(x * 128 + 64 - halves[state->unkE5 + 7][0],
            z * 128 + 64 - halves[state->unkE5 + 8][0], leftover);

        if (distance < reach * reach) {
            return -1;
        }
    }

    return func_800E45F4(dest, state->goalTile)
         < func_800E45F4(state->currentTile, state->goalTile);
}

int findBlockingActor(func_800E78F4_t* state, int direction)
{
    D_1F8003D0_t* cache = VS_SCRATCH_AT(D_1F8003D0_t*, 0x3D0);
    D_800F16EC_t step;
    int x;
    int y;
    int z;
    int dir;
    int blocked;
    int result;
    Actor* actor;

    if ((cache->actorCheckMask >> direction) & 1) {
        return cache->actorHit[direction];
    }

    step = VS_SCRATCH_AT(D_800F16EC_t*, 0x3EC)[direction];

    // The original zero-extends vx and vz here and shifts them unsigned, probably a bug
    // so they are signed here.
    x = state->worldPosition.vx + state->maxStepDistance * step.dx;
    z = state->worldPosition.vz + state->maxStepDistance * step.dz;
    dir = ((signed char (*)[4])0x1F8003E0)[(z >> 7) - state->currentTile.z + 1]
                                          [(x >> 7) - state->currentTile.x + 1];

    if (dir < 0) {
        blocked = 1;
    } else if (*(u_int**)0x1F8003F4 != NULL) {
        blocked = ((*(u_char**)0x1F8003C4)[state->currentTile.z * ((u_char*)0x1F8003DC)[0]
                                           + state->currentTile.x]
                      >> dir)
                & 1;
    } else {
        blocked = func_800E4690(state->currentTile, dir);
    }

    y = blocked ? state->worldPosition.vy : func_800E42D4(x, z);
    result = 0;

    for (actor = vs_battle_actors[0]; actor != NULL; actor = actor->next) {
        func_800E78F4_t* other;
        D_800F4538_t* model;
        SVECTOR* position;
        int dx;
        int dy;
        int dz;
        int radius;

        if (actor->id == state->unk88) {
            continue;
        }

        model = D_800F4538[actor->id];
        other = ((func_800E78F4_t**)0x1F80037C)[actor->id];

        if (actor->id == 0 || (model->unk0.unkA_0 == 0 && model->unk0.unkA_3 == 0)) {
            position = &model->unk0.position;
        } else {
            position = &other->commandPosition;
        }

        dx = position->vx - x;
        dy = position->vy - y;
        dz = position->vz - z;

        if ((step.dx > 0 && dx < 0) || (step.dx < 0 && dx > 0) || (step.dz > 0 && dz < 0)
            || (step.dz < 0 && dz > 0)) {
            continue;
        }

        radius = other->collisionRadius + other->maxStepDistance + state->collisionRadius;

        if (ABS(dx) <= radius && ABS(dz) <= radius
            && ABS(dy) <= (state->collisionHeight + other->collisionHeight) >> 1) {
            result = actor->id + 1;
            break;
        }
    }

    cache->actorHit[direction] = result;
    cache->actorCheckMask |= 1 << direction;
    return result;
}

int canTakeTerrainStep(func_800E78F4_t* state, int direction)
{
    D_1F8003D0_t* cache = VS_SCRATCH_AT(D_1F8003D0_t*, 0x3D0);
    D_800F16EC_t step;
    int x;
    int z;
    int nx;
    int nz;
    int dir;
    int tile;
    int cell;
    int blocked;

    if ((cache->directionCheckMask >> direction) & 1) {
        return (cache->passableMask >> direction) & 1;
    }

    blocked = findBlockingActor(state, direction);

    if (!blocked) {
        step = VS_SCRATCH_AT(D_800F16EC_t*, 0x3EC)[direction];
        x = state->currentTile.x;
        z = state->currentTile.z;
        nx = state->unk120 & 0xFF;
        nz = (state->unk120 >> 16) & 0xFF;
        nx = (nx + step.dx) >> 1;
        nz = (nz + step.dz) >> 1;

        if (nx != x || nz != z) {
            dir = direction;

            if (direction & 1) {
                dir = ((signed char (*)[4])0x1F8003E0)[nz - z + 1][nx - x + 1];
            }

            if (*(u_int**)0x1F8003F4 == NULL) {
                blocked = func_800E4690(state->currentTile, dir);
            } else if (state->unk38.x == nx && state->unk38.z == nz) {
                blocked = 1;
            } else {
                blocked =
                    ((*(u_char**)0x1F8003C4)[z * ((u_char*)0x1F8003DC)[0] + x] >> dir)
                    & 1;
            }

            if (!blocked) {
                tile = (*(u_short(**)[32])0x1F8003C0)[nz][nx];
                cell = tile & 0xF;

                if (((tile >> 4) & (state->unk6 ^ 1)) || (tile & 0xA0)
                    || (state->unk32 & (tile >> 8))) {
                    blocked = 1;
                } else if ((state->unk29 & (state->unk2 ^ 1))
                           && ((*(u_short(**)[32])0x1F8003C0)[z][x] & 0xF) != cell
                           && (state->unk154[0] & 0xF) != cell) {
                    blocked = 1;
                } else {
                    blocked = ((*(u_short(**)[32])0x1F8003BC)[z][x] & 0x1C00)
                            < ((*(u_short(**)[32])0x1F8003BC)[nz][nx] & 0x1C00);
                }
            }
        }
    }

    cache->directionCheckMask |= 1 << direction;

    if (blocked) {
        cache->passableMask &= ~(1 << direction);
    } else {
        cache->passableMask |= 1 << direction;
    }

    return (cache->passableMask >> direction) & 1;
}

void func_800D9DD8(func_800E78F4_t* arg0)
{
    if (arg0->unk68 != func_800DAA6C
        && (*(u_int*)&arg0->unk430[0]->unk10 & arg0->unk2D)) {
        arg0->unk12E = 2;
        func_800DD7CC(arg0, &arg0->unk134);
        return;
    }

    arg0->unk12E = 1;
}

#endif

VS_HIDDEN(checkMoveDestination);
VS_HIDDEN(checkMoveTransition);
VS_HIDDEN(findBlockingActor);
VS_HIDDEN(canTakeTerrainStep);
VS_HIDDEN(func_800D9DD8);
