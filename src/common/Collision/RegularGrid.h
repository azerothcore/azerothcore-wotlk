#ifndef _REGULAR_GRID_H
#define _REGULAR_GRID_H

#include "Define.h"
#include "Errors.h"
#include <G3D/PositionTrait.h>
#include <G3D/Ray.h>
#include <G3D/Table.h>
#include <G3D/Vector3.h>
#include <G3D/g3dmath.h>
#include <cmath>
#include <cstring>
#include <vector>

template <class Node>
class NodeArray
{
public:
    explicit NodeArray() { memset(&_nodes, 0, sizeof(_nodes)); }
    void AddNode(Node* n)
    {
        for (uint8 i = 0; i < 9; ++i)
            if (_nodes[i] == 0)
            {
                _nodes[i] = n;
                return;
            }
            else if (_nodes[i] == n)
            {
                return;
            }
    }
    Node* _nodes[9];
};

template<class Node>
struct NodeCreator
{
    static Node* makeNode(int /*x*/, int /*y*/) { return new Node();}
};

template<class T,
         class Node,
         class NodeCreatorFunc = NodeCreator<Node>,
         /*class BoundsFunc = BoundsTrait<T>,*/
         class PositionFunc = PositionTrait<T>
         >
class RegularGrid2D
{
public:
    enum
    {
        CELL_NUMBER = 64,
    };

#define HGRID_MAP_SIZE  (533.33333f * 64.f)     // shouldn't be changed
#define CELL_SIZE       float(HGRID_MAP_SIZE/(float)CELL_NUMBER)

    typedef G3D::Table<T const*, NodeArray<Node>> MemberTable;

    MemberTable memberTable;
    Node* nodes[CELL_NUMBER][CELL_NUMBER];

    RegularGrid2D()
    {
        memset(nodes, 0, sizeof(nodes));
    }

    ~RegularGrid2D()
    {
        for (int x = 0; x < CELL_NUMBER; ++x)
            for (int y = 0; y < CELL_NUMBER; ++y)
            {
                delete nodes[x][y];
            }
    }

    void insert(T const& value)
    {
        G3D::Vector3 pos[9];
        pos[0] = value.GetBounds().corner(0);
        pos[1] = value.GetBounds().corner(1);
        pos[2] = value.GetBounds().corner(2);
        pos[3] = value.GetBounds().corner(3);
        pos[4] = (pos[0] + pos[1]) / 2.0f;
        pos[5] = (pos[1] + pos[2]) / 2.0f;
        pos[6] = (pos[2] + pos[3]) / 2.0f;
        pos[7] = (pos[3] + pos[0]) / 2.0f;
        pos[8] = (pos[0] + pos[2]) / 2.0f;

        NodeArray<Node> na;
        for (uint8 i = 0; i < 9; ++i)
        {
            Cell c = Cell::ComputeCell(pos[i].x, pos[i].y);
            if (!c.isValid())
            {
                continue;
            }
            Node& node = getGridFor(pos[i].x, pos[i].y);
            na.AddNode(&node);
        }

        for (uint8 i = 0; i < 9; ++i)
        {
            if (na._nodes[i])
            {
                na._nodes[i]->insert(value);
            }
            else
            {
                break;
            }
        }

        memberTable.set(&value, na);
    }

    void remove(T const& value)
    {
        NodeArray<Node>& na = memberTable[&value];
        for (uint8 i = 0; i < 9; ++i)
        {
            if (na._nodes[i])
            {
                na._nodes[i]->remove(value);
            }
            else
            {
                break;
            }
        }

        // Remove the member
        memberTable.remove(&value);
    }

    void balance()
    {
        for (int x = 0; x < CELL_NUMBER; ++x)
            for (int y = 0; y < CELL_NUMBER; ++y)
                if (Node* n = nodes[x][y])
                {
                    n->balance();
                }
    }

    bool contains(T const& value) const { return memberTable.containsKey(&value); }
    int size() const { return memberTable.size(); }

    struct Cell
    {
        int x, y;
        bool operator == (Cell const& c2) const { return x == c2.x && y == c2.y;}

        static Cell ComputeCell(float fx, float fy)
        {
            Cell c = { static_cast<int>(std::floor(fx * (1.f / CELL_SIZE))) + (CELL_NUMBER / 2),
                       static_cast<int>(std::floor(fy * (1.f / CELL_SIZE))) + (CELL_NUMBER / 2) };
            return c;
        }

        bool isValid() const { return x >= 0 && x < CELL_NUMBER && y >= 0 && y < CELL_NUMBER;}
    };

    Node& getGridFor(float fx, float fy)
    {
        Cell c = Cell::ComputeCell(fx, fy);
        return getGrid(c.x, c.y);
    }

    Node& getGrid(int x, int y)
    {
        ASSERT(x < CELL_NUMBER && y < CELL_NUMBER);
        if (!nodes[x][y])
        {
            nodes[x][y] = NodeCreatorFunc::makeNode(x, y);
        }
        return *nodes[x][y];
    }

    template<typename RayCallback>
    void intersectRay(G3D::Ray const& ray, RayCallback& intersectCallback, float max_dist, bool stopAtFirstHit)
    {
        intersectRay(ray, intersectCallback, max_dist, ray.origin() + ray.direction() * max_dist, stopAtFirstHit);
    }

    template<typename RayCallback>
    void intersectRay(G3D::Ray const& ray, RayCallback& intersectCallback, float& max_dist, G3D::Vector3 const& end, bool stopAtFirstHit)
    {
        G3D::Vector3 const& origin = ray.origin();
        Cell const cell = Cell::ComputeCell(origin.x, origin.y);
        if (!cell.isValid())
            return;

        Cell const last_cell = Cell::ComputeCell(end.x, end.y);
        if (cell == last_cell)
        {
            if (Node* node = nodes[cell.x][cell.y])
                node->intersectRay(ray, intersectCallback, max_dist, stopAtFirstHit);

            return;
        }

        G3D::Vector3 const& invDir = ray.invDirection();
        float const initialDist = max_dist;
        int c[2] = { cell.x, cell.y };
        int const last[2] = { last_cell.x, last_cell.y };
        int step[2] = { 0, 0 };
        float tMax[2] = { G3D::finf(), G3D::finf() };

        for (int a = 0; a < 2; ++a)
        {
            if (c[a] != last[a])
            {
                step[a] = (c[a] < last[a]) ? 1 : -1;
                tMax[a] = computeAxisTMax(c[a], last[a], step[a], origin[a], end[a], invDir[a], initialDist);
            }
        }

        do
        {
            if (Node* node = nodes[c[0]][c[1]])
                node->intersectRay(ray, intersectCallback, max_dist, stopAtFirstHit);

            if (c[0] == last[0] && c[1] == last[1])
                break;

            bool const shortened = max_dist < initialDist;
            if (stopAtFirstHit && shortened)
                break;

            int const axis = (tMax[0] < tMax[1]) ? 0 : 1;
            if (!std::isfinite(tMax[axis]) || (shortened && tMax[axis] > max_dist))
                break;

            c[axis] += step[axis];
            tMax[axis] = computeAxisTMax(
                c[axis], last[axis], step[axis], origin[axis], end[axis], invDir[axis], initialDist);
        } while (c[0] >= 0 && c[0] < CELL_NUMBER && c[1] >= 0 && c[1] < CELL_NUMBER);
    }

    template<typename IsectCallback>
    void intersectPoint(G3D::Vector3 const& point, IsectCallback& intersectCallback)
    {
        Cell cell = Cell::ComputeCell(point.x, point.y);
        if (!cell.isValid())
        {
            return;
        }
        if (Node* node = nodes[cell.x][cell.y])
        {
            node->intersectPoint(point, intersectCallback);
        }
    }

    // Optimized verson of intersectRay function for rays with vertical directions
    template<typename RayCallback>
    void intersectZAllignedRay(G3D::Ray const& ray, RayCallback& intersectCallback, float& max_dist)
    {
        Cell cell = Cell::ComputeCell(ray.origin().x, ray.origin().y);
        if (!cell.isValid())
        {
            return;
        }
        if (Node* node = nodes[cell.x][cell.y])
        {
            node->intersectRay(ray, intersectCallback, max_dist, false);
        }
    }

    [[nodiscard]] std::vector<T const*> getObjects(int x, int y) const
    {
        std::vector<T const*> result;
        if (x < 0 || x >= CELL_NUMBER || y < 0 || y >= CELL_NUMBER)
            return result;

        if (Node const* n = nodes[x][y])
            n->getObjects(result);

        return result;
    }

private:
    static float computeAxisTMax(int cell, int last, int step, float origin, float end, float invDir, float maxDist)
    {
        if (cell == last)
            return G3D::finf();

        float const border = (cell - CELL_NUMBER / 2 + (step > 0 ? 1 : 0)) * float(CELL_SIZE);
        return std::isfinite(invDir)
            ? (border - origin) * invDir
            : (border - origin) / (end - origin) * maxDist;
    }
};

#undef CELL_SIZE
#undef HGRID_MAP_SIZE

#endif
