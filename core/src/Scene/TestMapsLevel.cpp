// TestMaps::MakeDoomlikeLevel: a procedural Doom-style level built on a grid of 64-unit cells.
//
// 1. Rooms: non-overlapping rectangles, joined into a spanning tree plus a few extra loops.
//    Floor heights follow the tree, so neighbouring rooms differ by a step or two.
// 2. Room features: pillars (void cells, holes in the room), raised platforms (sometimes two
//    nested), pits, recessed ceilings, L shapes, big halls.
// 3. Corridors: L-shaped paths 2-3 cells wide between room centres. Every free stretch of a path
//    gets a doorway at each end (a sector with a low ceiling) and stairs between, one sector per
//    floor height.
// 4. Cleanup, so every sector is one 4-connected area with no corner-only contacts: a region
//    whose cells touch only diagonally would make a vertex with two loops through it.
// 5. Linedefs: every cell edge between two different owners, merged into the longest straight
//    runs with the same owners on both sides. A run can't hide a T-junction: a wall meeting it
//    from the side would need different owners on that side.
#include "doomlike/Scene/TestMaps.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <queue>
#include <random>
#include <utility>
#include <vector>

using namespace DoomlikeCore;

namespace {
    namespace Tex = TestMaps::Textures;

    constexpr float CellSize = 64.0F;
    constexpr int Void = -1;

    struct SectorStyle {
        float floorZ = 0.0F;
        float ceilZ = 128.0F;
        TextureID floorTexture = Tex::Floor;
        TextureID ceilTexture = Tex::Ceiling;
        TextureID wallTexture = Tex::Brick;
        bool door = false;
    };

    struct Room {
        int x0 = 0; // cells [x0, x1) x [y0, y1)
        int y0 = 0;
        int x1 = 0;
        int y1 = 0;
        SectorStyle style;
        [[nodiscard]] int CenterX() const { return (x0 + x1) / 2; }
        [[nodiscard]] int CenterY() const { return (y0 + y1) / 2; }
        [[nodiscard]] int Width() const { return x1 - x0; }
        [[nodiscard]] int Height() const { return y1 - y0; }
    };

    struct Cell {
        int x = 0;
        int y = 0;
    };

    // Deterministic on every platform (std distributions are implementation-defined).
    class Rng {
      public:
        explicit Rng(uint32_t seed) : mEngine(seed) {}
        int Int(int lo, int hi) {
            return lo + static_cast<int>(mEngine() % static_cast<uint32_t>(hi - lo + 1));
        }
        bool Chance(int percent) { return Int(0, 99) < percent; }
        template <typename T> const T& Pick(const std::vector<T>& items) {
            return items[static_cast<size_t>(Int(0, static_cast<int>(items.size()) - 1))];
        }

      private:
        std::mt19937 mEngine;
    };

    float RoundTo8(float z) { return 8.0F * std::round(z / 8.0F); }

    class LevelGenerator {
      public:
        LevelGenerator(uint32_t seed, int cellsPerSide)
            : mRng(seed), mSize(std::max(cellsPerSide, 24)),
              mCells(static_cast<size_t>(mSize * mSize), Void),
              mReserved(static_cast<size_t>(mSize * mSize), false) {}

        Map Generate() {
            PlaceRooms();
            LinkRooms();
            AssignRoomHeights();
            for (Room& room : mRooms) {
                FillRoom(room);
            }
            for (const auto& [a, b] : mLinks) {
                CarveCorridor(mRooms[a], mRooms[b]);
            }
            Cleanup();
            return Build();
        }

      private:
        // ---- Grid ----------------------------------------------------------------------------

        [[nodiscard]] bool Inside(int x, int y) const {
            return x >= 0 && y >= 0 && x < mSize && y < mSize;
        }
        [[nodiscard]] size_t Index(int x, int y) const { return static_cast<size_t>(y * mSize + x); }
        [[nodiscard]] int Get(int x, int y) const { return Inside(x, y) ? mCells[Index(x, y)] : Void; }
        void Set(int x, int y, int sector) { mCells[Index(x, y)] = sector; }
        [[nodiscard]] bool Free(int x, int y) const {
            return Inside(x, y) && Get(x, y) == Void && !mReserved[Index(x, y)];
        }

        int AddSector(const SectorStyle& style) {
            mStyles.push_back(style);
            return static_cast<int>(mStyles.size()) - 1;
        }

        void FillRect(int x0, int y0, int x1, int y1, int sector) {
            for (int y = y0; y < y1; y++) {
                for (int x = x0; x < x1; x++) {
                    Set(x, y, sector);
                }
            }
        }

        // ---- Rooms ---------------------------------------------------------------------------

        void PlaceRooms() {
            const int target = std::max(4, mSize * mSize / 220);
            for (int attempt = 0; attempt < target * 40 && static_cast<int>(mRooms.size()) < target;
                 attempt++) {
                int w = mRng.Int(5, 13);
                int h = mRng.Int(5, 13);
                if (mRng.Chance(7)) { // big hall
                    w = mRng.Int(16, 24);
                    h = mRng.Int(14, 22);
                }
                if (w + 4 >= mSize || h + 4 >= mSize) {
                    continue;
                }
                Room room;
                room.x0 = mRng.Int(2, mSize - w - 2);
                room.y0 = mRng.Int(2, mSize - h - 2);
                room.x1 = room.x0 + w;
                room.y1 = room.y0 + h;

                // At least 3 cells between rooms: room for walls and corridors
                const bool overlaps = std::ranges::any_of(mRooms, [&](const Room& other) {
                    return room.x0 < other.x1 + 3 && other.x0 < room.x1 + 3 &&
                           room.y0 < other.y1 + 3 && other.y0 < room.y1 + 3;
                });
                if (!overlaps) {
                    mRooms.push_back(room);
                }
            }
        }

        static int Distance(const Room& a, const Room& b) {
            return std::abs(a.CenterX() - b.CenterX()) + std::abs(a.CenterY() - b.CenterY());
        }

        // Prim's spanning tree from the room nearest the middle, plus a few short extra links so
        // the level has loops.
        void LinkRooms() {
            const size_t n = mRooms.size();
            if (n == 0) {
                return;
            }
            size_t start = 0;
            Room middle;
            middle.x0 = middle.x1 = mSize / 2;
            middle.y0 = middle.y1 = mSize / 2;
            for (size_t i = 1; i < n; i++) {
                if (Distance(mRooms[i], middle) < Distance(mRooms[start], middle)) {
                    start = i;
                }
            }
            // The start room goes first: it anchors the heights and the map's origin.
            std::swap(mRooms[0], mRooms[start]);

            std::vector<bool> inTree(n, false);
            std::vector<int> best(n, INT32_MAX);
            std::vector<size_t> parent(n, 0);
            mParent.assign(n, 0);
            best[0] = 0;
            for (size_t step = 0; step < n; step++) {
                size_t next = n;
                for (size_t i = 0; i < n; i++) {
                    if (!inTree[i] && (next == n || best[i] < best[next])) {
                        next = i;
                    }
                }
                inTree[next] = true;
                if (next != 0) {
                    mLinks.emplace_back(parent[next], next);
                }
                mParent[next] = parent[next];
                mTreeOrder.push_back(next);
                for (size_t i = 0; i < n; i++) {
                    const int d = Distance(mRooms[next], mRooms[i]);
                    if (!inTree[i] && d < best[i]) {
                        best[i] = d;
                        parent[i] = next;
                    }
                }
            }

            for (size_t i = 0; i < n; i++) {
                if (!mRng.Chance(25)) {
                    continue;
                }
                size_t nearest = n;
                for (size_t j = 0; j < n; j++) {
                    const bool linked = std::ranges::any_of(mLinks, [&](const auto& link) {
                        return (link.first == i && link.second == j) ||
                               (link.first == j && link.second == i);
                    });
                    if (j != i && !linked &&
                        (nearest == n || Distance(mRooms[i], mRooms[j]) < Distance(mRooms[i], mRooms[nearest]))) {
                        nearest = j;
                    }
                }
                if (nearest != n && Distance(mRooms[i], mRooms[nearest]) < 40) {
                    mLinks.emplace_back(i, nearest);
                }
            }
        }

        // Walks the tree from the start room: each room is a few steps above or below its parent.
        void AssignRoomHeights() {
            const std::vector<TextureID> walls = {Tex::Brick, Tex::Brick, Tex::Stone, Tex::Panel};
            const std::vector<TextureID> floors = {Tex::Floor, Tex::Floor, Tex::Stone};
            for (size_t i : mTreeOrder) {
                Room& room = mRooms[i];
                float floorZ = 0.0F;
                if (i != 0) {
                    floorZ = mRooms[mParent[i]].style.floorZ + 8.0F * static_cast<float>(mRng.Int(-4, 4));
                    floorZ = std::clamp(floorZ, -64.0F, 256.0F);
                }
                const bool hall = room.Width() >= 16;
                room.style.floorZ = floorZ;
                room.style.ceilZ = floorZ + 8.0F * static_cast<float>(mRng.Int(16, 26)) + (hall ? 96.0F : 0.0F);
                room.style.wallTexture = mRng.Pick(walls);
                room.style.floorTexture = mRng.Pick(floors);
            }
        }

        void Reserve(int x0, int y0, int x1, int y1) {
            for (int y = y0; y < y1; y++) {
                for (int x = x0; x < x1; x++) {
                    mReserved[Index(x, y)] = true;
                }
            }
        }

        // An inner sector `margin` cells in from the room's sides (never touching them, so no
        // corner contacts).
        void Inset(const Room& room, int margin, const SectorStyle& style) {
            FillRect(room.x0 + margin, room.y0 + margin, room.x1 - margin, room.y1 - margin, AddSector(style));
        }

        void FillRoom(Room& room) {
            const int sector = AddSector(room.style);
            FillRect(room.x0, room.y0, room.x1, room.y1, sector);
            Reserve(room.x0, room.y0, room.x1, room.y1);

            const int w = room.Width();
            const int h = room.Height();
            const int roll = mRng.Int(0, 99);
            const SectorStyle& base = room.style;

            if (w >= 16 && h >= 14) {
                // Hall: 2x2 columns every 5 cells
                for (int y = room.y0 + 3; y + 2 <= room.y1 - 3; y += 5) {
                    for (int x = room.x0 + 3; x + 2 <= room.x1 - 3; x += 5) {
                        FillRect(x, y, x + 2, y + 2, Void);
                    }
                }
            } else if (roll < 18) {
                // Plain
            } else if (roll < 36 && w >= 8 && h >= 8) {
                // Single-cell pillars every 3 cells, at least 2 cells from the walls
                for (int y = room.y0 + 2; y <= room.y1 - 3; y += 3) {
                    for (int x = room.x0 + 2; x <= room.x1 - 3; x += 3) {
                        Set(x, y, Void);
                    }
                }
            } else if (roll < 54 && w >= 7 && h >= 7) {
                // Raised platform, sometimes with a second one on top
                SectorStyle platform = base;
                platform.floorZ = base.floorZ + 8.0F * static_cast<float>(mRng.Int(2, 6));
                platform.floorTexture = Tex::Stone;
                platform.ceilZ = std::max(base.ceilZ, platform.floorZ + 96.0F);
                Inset(room, 2, platform);
                if (w >= 11 && h >= 11 && mRng.Chance(50)) {
                    SectorStyle top = platform;
                    top.floorZ = platform.floorZ + 8.0F * static_cast<float>(mRng.Int(2, 4));
                    top.floorTexture = Tex::Metal;
                    top.ceilZ = std::max(platform.ceilZ, top.floorZ + 96.0F);
                    Inset(room, 4, top);
                }
            } else if (roll < 68 && w >= 7 && h >= 7) {
                // Pit
                SectorStyle pit = base;
                pit.floorZ = base.floorZ - 8.0F * static_cast<float>(mRng.Int(4, 10));
                pit.floorTexture = Tex::Metal;
                pit.wallTexture = Tex::Metal;
                Inset(room, 2, pit);
            } else if (roll < 82 && w >= 7 && h >= 7) {
                // Recessed ceiling
                SectorStyle coffer = base;
                coffer.ceilZ = base.ceilZ + 8.0F * static_cast<float>(mRng.Int(3, 8));
                coffer.ceilTexture = Tex::Panel;
                Inset(room, 2, coffer);
            } else if (w >= 8 && h >= 8) {
                // L shape: cut a corner away and give it back to the corridors. The cut stays
                // under half the room, so the centre (where corridors aim) is kept.
                const int cw = mRng.Int(2, w / 2 - 1);
                const int ch = mRng.Int(2, h / 2 - 1);
                const int cx = mRng.Chance(50) ? room.x0 : room.x1 - cw;
                const int cy = mRng.Chance(50) ? room.y0 : room.y1 - ch;
                FillRect(cx, cy, cx + cw, cy + ch, Void);
                for (int y = cy; y < cy + ch; y++) {
                    for (int x = cx; x < cx + cw; x++) {
                        mReserved[Index(x, y)] = false;
                    }
                }
            }
        }

        // ---- Corridors -----------------------------------------------------------------------

        // Cells from a's centre to b's centre: along one axis, then the other.
        std::vector<Cell> LPath(const Room& a, const Room& b) {
            std::vector<Cell> path;
            int x = a.CenterX();
            int y = a.CenterY();
            const bool horizontalFirst = mRng.Chance(50);
            auto walkX = [&] {
                while (x != b.CenterX()) {
                    path.push_back({x, y});
                    x += x < b.CenterX() ? 1 : -1;
                }
            };
            auto walkY = [&] {
                while (y != b.CenterY()) {
                    path.push_back({x, y});
                    y += y < b.CenterY() ? 1 : -1;
                }
            };
            if (horizontalFirst) {
                walkX();
                walkY();
            } else {
                walkY();
                walkX();
            }
            path.push_back({x, y});
            return path;
        }

        // The first non-void cell's sector found walking from `from` in steps of `dir`.
        [[nodiscard]] int SectorAlong(const std::vector<Cell>& path, int from, int dir) const {
            for (int i = from; i >= 0 && i < static_cast<int>(path.size()); i += dir) {
                const int s = Get(path[static_cast<size_t>(i)].x, path[static_cast<size_t>(i)].y);
                if (s != Void) {
                    return s;
                }
            }
            return Void;
        }

        void CarveCorridor(const Room& a, const Room& b) {
            const std::vector<Cell> path = LPath(a, b);
            const int width = mRng.Int(2, 3);
            const int lo = width == 3 ? -1 : 0;
            const int count = static_cast<int>(path.size());

            std::vector<bool> free(path.size());
            for (size_t i = 0; i < path.size(); i++) {
                free[i] = Free(path[i].x, path[i].y);
            }

            int s = 0;
            while (s < count) {
                if (!free[static_cast<size_t>(s)]) {
                    s++;
                    continue;
                }
                int e = s;
                while (e + 1 < count && free[static_cast<size_t>(e + 1)]) {
                    e++;
                }
                CarveRun(path, s, e, width, lo);
                s = e + 1;
            }
        }

        // One free stretch [s, e] of a path: doorways at both ends, stairs between.
        void CarveRun(const std::vector<Cell>& path, int s, int e, int width, int lo) {
            const int before = SectorAlong(path, s - 1, -1);
            const int after = SectorAlong(path, e + 1, 1);
            if (before == Void || after == Void) {
                return; // can't happen: paths start and end inside rooms
            }
            const float fromZ = mStyles[static_cast<size_t>(before)].floorZ;
            const float toZ = mStyles[static_cast<size_t>(after)].floorZ;
            const int len = e - s + 1;
            const bool doors = len >= 4 && mRng.Chance(70);
            const TextureID wall = mRng.Chance(50) ? Tex::Panel : Tex::Brick;

            auto doorStyle = [&](float z) {
                SectorStyle door;
                door.floorZ = z;
                door.ceilZ = z + 72.0F;
                door.floorTexture = Tex::Metal;
                door.ceilTexture = Tex::Metal;
                door.wallTexture = Tex::Metal;
                door.door = true;
                return door;
            };

            // A sector per path index; consecutive stair indices at the same height share one.
            std::vector<int> sectorAt(static_cast<size_t>(len), Void);
            const int first = doors ? 1 : 0;
            const int last = doors ? len - 2 : len - 1;
            const int stairs = last - first + 1;
            float previousZ = 0.0F;
            for (int k = first; k <= last; k++) {
                const float t = static_cast<float>(k - first + 1) / static_cast<float>(stairs + 1);
                const float z = RoundTo8(fromZ + (toZ - fromZ) * t);
                if (k > first && z == previousZ) {
                    sectorAt[static_cast<size_t>(k)] = sectorAt[static_cast<size_t>(k - 1)];
                    continue;
                }
                SectorStyle step;
                step.floorZ = z;
                step.ceilZ = z + 128.0F;
                step.floorTexture = z == fromZ && z == toZ ? Tex::Floor : Tex::Stone;
                step.wallTexture = wall;
                sectorAt[static_cast<size_t>(k)] = AddSector(step);
                previousZ = z;
            }
            if (doors) {
                sectorAt.front() = AddSector(doorStyle(fromZ));
                sectorAt.back() = AddSector(doorStyle(toZ));
            }

            // A width x width brush at each path cell; the first index to reach a cell keeps it.
            for (int k = 0; k < len; k++) {
                const Cell c = path[static_cast<size_t>(s + k)];
                for (int dy = lo; dy < lo + width; dy++) {
                    for (int dx = lo; dx < lo + width; dx++) {
                        const int x = c.x + dx;
                        const int y = c.y + dy;
                        if (x >= 1 && y >= 1 && x < mSize - 1 && y < mSize - 1 && Free(x, y)) {
                            Set(x, y, sectorAt[static_cast<size_t>(k)]);
                        }
                    }
                }
            }
        }

        // ---- Cleanup -------------------------------------------------------------------------

        // Gives every 4-connected area of a sector its own sector (same style).
        void SplitComponents() {
            std::vector<int> label(mCells.size(), Void);
            std::vector<bool> sectorUsed(mStyles.size(), false);
            std::vector<SectorStyle> styles;
            for (int y = 0; y < mSize; y++) {
                for (int x = 0; x < mSize; x++) {
                    const int sector = Get(x, y);
                    if (sector == Void || label[Index(x, y)] != Void) {
                        continue;
                    }
                    const int id = static_cast<int>(styles.size());
                    styles.push_back(mStyles[static_cast<size_t>(sector)]);
                    std::queue<Cell> queue;
                    queue.push({x, y});
                    label[Index(x, y)] = id;
                    while (!queue.empty()) {
                        const Cell c = queue.front();
                        queue.pop();
                        constexpr std::array<Cell, 4> Steps = {{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
                        for (const Cell d : Steps) {
                            const int nx = c.x + d.x;
                            const int ny = c.y + d.y;
                            if (Get(nx, ny) == sector && label[Index(nx, ny)] == Void) {
                                label[Index(nx, ny)] = id;
                                queue.push({nx, ny});
                            }
                        }
                    }
                }
            }
            mCells = std::move(label);
            mStyles = std::move(styles);
        }

        // A sector owning two diagonal cells at a vertex, but neither of the other two, touches
        // itself there only by a corner. Fixes it by giving it one of the other two cells.
        bool FixPinches() {
            bool changed = false;
            for (int y = 1; y < mSize; y++) {
                for (int x = 1; x < mSize; x++) {
                    const int topLeft = Get(x - 1, y);
                    const int topRight = Get(x, y);
                    const int bottomLeft = Get(x - 1, y - 1);
                    const int bottomRight = Get(x, y - 1);
                    if (topLeft != Void && topLeft == bottomRight && topRight != topLeft &&
                        bottomLeft != topLeft) {
                        Set(x, y, topLeft);
                        changed = true;
                    } else if (topRight != Void && topRight == bottomLeft && topLeft != topRight &&
                               bottomRight != topRight) {
                        Set(x - 1, y, topRight);
                        changed = true;
                    }
                }
            }
            return changed;
        }

        void Cleanup() {
            SplitComponents();
            for (int pass = 0; pass < 16 && FixPinches(); pass++) {
                SplitComponents();
            }
        }

        // ---- Map -----------------------------------------------------------------------------

        Map Build() {
            Map map;
            for (const SectorStyle& style : mStyles) {
                map.AddSector(
                    {.floorZ = style.floorZ,
                     .ceilZ = style.ceilZ,
                     .floorTexture = style.floorTexture,
                     .ceilTexture = style.ceilTexture}
                );
            }

            // The start room's centre is the map's origin, where the editor's camera starts.
            const int originX = mRooms.empty() ? 0 : mRooms[0].CenterX();
            const int originY = mRooms.empty() ? 0 : mRooms[0].CenterY();
            std::vector<VertexID> vertexAt(static_cast<size_t>((mSize + 1) * (mSize + 1)), -1);
            auto vertex = [&](int gx, int gy) {
                VertexID& id = vertexAt[static_cast<size_t>(gy * (mSize + 1) + gx)];
                if (id == -1) {
                    id = map.AddVertex(
                        {CellSize * static_cast<float>(gx - originX), CellSize * static_cast<float>(gy - originY)}
                    );
                }
                return id;
            };

            auto side = [&](int sector, int other) {
                const SectorStyle& own = mStyles[static_cast<size_t>(sector)];
                Sidedef sidedef{.sector = sector};
                if (other == Void) {
                    sidedef.middle = own.wallTexture;
                    return map.AddSidedef(sidedef);
                }
                const SectorStyle& next = mStyles[static_cast<size_t>(other)];
                sidedef.top = own.door || next.door ? Tex::Lintel : own.wallTexture;
                sidedef.bottom = std::abs(own.floorZ - next.floorZ) <= 24.0F ? Tex::Step : own.wallTexture;
                return map.AddSidedef(sidedef);
            };

            auto line = [&](int x0, int y0, int x1, int y1, int front, int back) {
                map.AddLinedef(
                    {.v0 = vertex(x0, y0),
                     .v1 = vertex(x1, y1),
                     .front = side(front, back),
                     .back = back == Void ? NoSidedef : side(back, front)}
                );
            };

            // A run of unit edges with the same front, back and direction, flushed as one line.
            struct Run {
                int front = Void;
                int back = Void;
                bool forward = true;
                int start = 0;
                bool open = false;
            };

            // Vertical lines at x: west cell (x-1, y), east cell (x, y). Going north, the east cell
            // is on the right.
            for (int x = 0; x <= mSize; x++) {
                Run run;
                auto flush = [&](int end) {
                    if (run.open) {
                        if (run.forward) {
                            line(x, run.start, x, end, run.front, run.back);
                        } else {
                            line(x, end, x, run.start, run.front, run.back);
                        }
                    }
                    run.open = false;
                };
                for (int y = 0; y < mSize; y++) {
                    const int west = Get(x - 1, y);
                    const int east = Get(x, y);
                    if (west == east) {
                        flush(y);
                        continue;
                    }
                    const bool forward = east != Void;
                    const int front = forward ? east : west;
                    const int back = forward ? west : Void;
                    if (!run.open || run.front != front || run.back != back || run.forward != forward) {
                        flush(y);
                        run = {.front = front, .back = back, .forward = forward, .start = y, .open = true};
                    }
                }
                flush(mSize);
            }

            // Horizontal lines at y: south cell (x, y-1), north cell (x, y). Going east, the south
            // cell is on the right.
            for (int y = 0; y <= mSize; y++) {
                Run run;
                auto flush = [&](int end) {
                    if (run.open) {
                        if (run.forward) {
                            line(run.start, y, end, y, run.front, run.back);
                        } else {
                            line(end, y, run.start, y, run.front, run.back);
                        }
                    }
                    run.open = false;
                };
                for (int x = 0; x < mSize; x++) {
                    const int south = Get(x, y - 1);
                    const int north = Get(x, y);
                    if (south == north) {
                        flush(x);
                        continue;
                    }
                    const bool forward = south != Void;
                    const int front = forward ? south : north;
                    const int back = forward ? north : Void;
                    if (!run.open || run.front != front || run.back != back || run.forward != forward) {
                        flush(x);
                        run = {.front = front, .back = back, .forward = forward, .start = x, .open = true};
                    }
                }
                flush(mSize);
            }
            return map;
        }

        Rng mRng;
        int mSize;
        std::vector<int> mCells;     // sector per cell, or Void
        std::vector<bool> mReserved; // room cells (and pillars): corridors don't carve here
        std::vector<SectorStyle> mStyles;
        std::vector<Room> mRooms;
        std::vector<std::pair<size_t, size_t>> mLinks; // corridors to carve, as room indices
        std::vector<size_t> mParent;                   // spanning tree parent of each room
        std::vector<size_t> mTreeOrder;                // rooms in the order Prim's added them
    };
} // namespace

Map TestMaps::MakeDoomlikeLevel(uint32_t seed, int cellsPerSide) {
    return LevelGenerator(seed, cellsPerSide).Generate();
}
