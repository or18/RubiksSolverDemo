#ifdef __EMSCRIPTEN__
#include <emscripten/bind.h>
#include <emscripten/heap.h>
#include <emscripten.h>
#endif
#include <iostream>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <string>
#include <sstream>
#include <cstdlib>
#include <random>
#include <cmath>
#include <cstdint>
#include <tsl/robin_set.h>

struct State
{
    std::vector<int> cp;
    std::vector<int> co;
    std::vector<int> ep;
    std::vector<int> eo;

    State(std::vector<int> arg_cp = {0, 1, 2, 3, 4, 5, 6, 7},
          std::vector<int> arg_co = {0, 0, 0, 0, 0, 0, 0, 0},
          std::vector<int> arg_ep = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
          std::vector<int> arg_eo = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})
        : cp(arg_cp), co(arg_co), ep(arg_ep), eo(arg_eo) {}

    State apply_move(const State &move) const
    {
        std::vector<int> new_cp;
        std::vector<int> new_co;
        std::vector<int> new_ep;
        std::vector<int> new_eo;
        new_cp.reserve(8);
        new_co.reserve(8);
        new_ep.reserve(12);
        new_eo.reserve(12);
        for (int i = 0; i < 8; ++i)
        {
            int p = move.cp[i];
            new_cp.emplace_back(cp[p]);
            new_co.emplace_back((co[p] + move.co[i]) % 3);
        }
        for (int i = 0; i < 12; ++i)
        {
            int p = move.ep[i];
            new_ep.emplace_back(ep[p]);
            new_eo.emplace_back((eo[p] + move.eo[i]) % 2);
        }
        return State(new_cp, new_co, new_ep, new_eo);
    }

    State apply_move_edge(const State &move, int e) const
    {
        std::vector<int> new_ep(12, -1);
        std::vector<int> new_eo(12, -1);
        auto it = std::find(ep.begin(), ep.end(), e);
        int index = std::distance(ep.begin(), it);
        it = std::find(move.ep.begin(), move.ep.end(), e);
        int index_next = std::distance(move.ep.begin(), it);
        new_ep[index_next] = e;
        new_eo[index_next] = (eo[index] + move.eo[index_next]) % 2;
        return State(cp, co, new_ep, new_eo);
    }

    State apply_move_corner(const State &move, int c) const
    {
        std::vector<int> new_cp(8, -1);
        std::vector<int> new_co(8, -1);
        auto it = std::find(cp.begin(), cp.end(), c);
        int index = std::distance(cp.begin(), it);
        it = std::find(move.cp.begin(), move.cp.end(), c);
        int index_next = std::distance(move.cp.begin(), it);
        new_cp[index_next] = c;
        new_co[index_next] = (co[index] + move.co[index_next]) % 3;
        return State(new_cp, new_co, ep, eo);
    }
};

std::unordered_map<std::string, State> moves = {
    {"U", State({3, 0, 1, 2, 4, 5, 6, 7}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 7, 4, 5, 6, 8, 9, 10, 11}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"U2", State({2, 3, 0, 1, 4, 5, 6, 7}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 6, 7, 4, 5, 8, 9, 10, 11}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"U'", State({1, 2, 3, 0, 4, 5, 6, 7}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 5, 6, 7, 4, 8, 9, 10, 11}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"D", State({0, 1, 2, 3, 5, 6, 7, 4}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 8}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"D2", State({0, 1, 2, 3, 6, 7, 4, 5}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 8, 9}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"D'", State({0, 1, 2, 3, 7, 4, 5, 6}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 4, 5, 6, 7, 11, 8, 9, 10}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"L", State({4, 1, 2, 0, 7, 5, 6, 3}, {2, 0, 0, 1, 1, 0, 0, 2}, {11, 1, 2, 7, 4, 5, 6, 0, 8, 9, 10, 3}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"L2", State({7, 1, 2, 4, 3, 5, 6, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {3, 1, 2, 0, 4, 5, 6, 11, 8, 9, 10, 7}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"L'", State({3, 1, 2, 7, 0, 5, 6, 4}, {2, 0, 0, 1, 1, 0, 0, 2}, {7, 1, 2, 11, 4, 5, 6, 3, 8, 9, 10, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"R", State({0, 2, 6, 3, 4, 1, 5, 7}, {0, 1, 2, 0, 0, 2, 1, 0}, {0, 5, 9, 3, 4, 2, 6, 7, 8, 1, 10, 11}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"R2", State({0, 6, 5, 3, 4, 2, 1, 7}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 2, 1, 3, 4, 9, 6, 7, 8, 5, 10, 11}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"R'", State({0, 5, 1, 3, 4, 6, 2, 7}, {0, 1, 2, 0, 0, 2, 1, 0}, {0, 9, 5, 3, 4, 1, 6, 7, 8, 2, 10, 11}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"F", State({0, 1, 3, 7, 4, 5, 2, 6}, {0, 0, 1, 2, 0, 0, 2, 1}, {0, 1, 6, 10, 4, 5, 3, 7, 8, 9, 2, 11}, {0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0})},
    {"F2", State({0, 1, 7, 6, 4, 5, 3, 2}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 3, 2, 4, 5, 10, 7, 8, 9, 6, 11}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"F'", State({0, 1, 6, 2, 4, 5, 7, 3}, {0, 0, 1, 2, 0, 0, 2, 1}, {0, 1, 10, 6, 4, 5, 2, 7, 8, 9, 3, 11}, {0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0})},
    {"B", State({1, 5, 2, 3, 0, 4, 6, 7}, {1, 2, 0, 0, 2, 1, 0, 0}, {4, 8, 2, 3, 1, 5, 6, 7, 0, 9, 10, 11}, {1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0})},
    {"B2", State({5, 4, 2, 3, 1, 0, 6, 7}, {0, 0, 0, 0, 0, 0, 0, 0}, {1, 0, 2, 3, 8, 5, 6, 7, 4, 9, 10, 11}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})},
    {"B'", State({4, 0, 2, 3, 5, 1, 6, 7}, {1, 2, 0, 0, 2, 1, 0, 0}, {8, 4, 2, 3, 0, 5, 6, 7, 1, 9, 10, 11}, {1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0})}};

std::vector<std::string> move_names = {"U", "U2", "U'", "D", "D2", "D'", "L", "L2", "L'", "R", "R2", "R'", "F", "F2", "F'", "B", "B2", "B'"};

std::string AlgToString(const std::vector<int> &alg)
{
    std::string result = "";
    for (int i : alg)
    {
        result += move_names[i] + " ";
    }
    return result;
}

std::vector<int> StringToAlg(const std::string &str)
{
    std::vector<int> alg;
    std::istringstream iss(str);
    std::string name;
    while (iss >> name)
    {
        if (!name.empty())
        {
            auto it = std::find(move_names.begin(), move_names.end(), name);
            if (it != move_names.end())
            {
                alg.emplace_back(std::distance(move_names.begin(), it));
            }
        }
    }
    return alg;
}

std::vector<std::vector<int>> c_array = {{0}, {1, 1, 1, 1, 1, 1}, {1, 2, 4, 8, 16, 32}, {1, 3, 9, 27, 81, 243}};
std::vector<std::vector<int>> base_array = {{0}, {0}, {1, 12, 12 * 11, 12 * 11 * 10, 12 * 11 * 10 * 9, 12 * 11 * 10 * 9 * 8}, {1, 8, 8 * 7, 8 * 7 * 6, 8 * 7 * 6 * 5}};

inline int array_to_index(std::vector<int> &a, int n, int c, int pn)
{
    int index_p = 0;
    int index_o = 0;
    int tmp2 = 24 / pn;
    for (int i = 0; i < n; ++i)
    {
        index_o += (a[i] % c) * c_array[c][n - i - 1];
        a[i] /= c;
    }
    for (int i = 0; i < n; ++i)
    {
        int tmp = 0;
        for (int j = 0; j < i; ++j)
        {
            if (a[j] < a[i])
            {
                tmp++;
            }
        }
        index_p += (a[i] - tmp) * base_array[tmp2][i];
    }
    return index_p * c_array[c][n] + index_o;
}

std::vector<int> sorted(6);
std::vector<std::vector<int>> base_array2 = {{0}, {0}, {12, 11, 10, 9, 8, 7}, {8, 7, 6, 5, 4}};

inline void index_to_array(std::vector<int> &p, int index, int n, int c, int pn)
{
    int tmp2 = 24 / pn;
    int p_index = index / c_array[c][n];
    int o_index = index % c_array[c][n];
    for (int i = 0; i < n; ++i)
    {
        p[i] = p_index % base_array2[tmp2][i];
        p_index /= base_array2[tmp2][i];
        std::sort(sorted.begin(), sorted.begin() + i);
        for (int j = 0; j < i; ++j)
        {
            if (sorted[j] <= p[i])
            {
                p[i] += 1;
            }
        }
        sorted[i] = p[i];
    }
    for (int i = 0; i < n; ++i)
    {
        p[n - i - 1] = 18 * (c * p[n - i - 1] + o_index % c);
        o_index /= c;
    }
}

std::vector<int> create_edge_move_table()
{
    std::vector<int> move_table(24 * 18, -1);
    for (int i = 0; i < 24; ++i)
    {
        std::vector<int> ep(12, -1);
        std::vector<int> eo(12, -1);
        std::vector<int> cp(8, 0);
        std::vector<int> co(8, 0);
        ep[i / 2] = i / 2;
        eo[i / 2] = i % 2;
        State state(cp, co, ep, eo);
        for (int j = 0; j < 18; ++j)
        {
            State new_state = state.apply_move_edge(moves[move_names[j]], i / 2);
            auto it = std::find(new_state.ep.begin(), new_state.ep.end(), i / 2);
            int index = std::distance(new_state.ep.begin(), it);
            move_table[18 * i + j] = 2 * index + new_state.eo[index];
        }
    }
    return move_table;
}

std::vector<int> create_corner_move_table()
{
    std::vector<int> move_table(24 * 18, -1);
    for (int i = 0; i < 24; ++i)
    {
        std::vector<int> ep(12, 0);
        std::vector<int> eo(12, 0);
        std::vector<int> cp(8, -1);
        std::vector<int> co(8, -1);
        cp[i / 3] = i / 3;
        co[i / 3] = i % 3;
        State state(cp, co, ep, eo);
        for (int j = 0; j < 18; ++j)
        {
            State new_state = state.apply_move_corner(moves[move_names[j]], i / 3);
            auto it = std::find(new_state.cp.begin(), new_state.cp.end(), i / 3);
            int index = std::distance(new_state.cp.begin(), it);
            move_table[18 * i + j] = 3 * index + new_state.co[index];
        }
    }
    return move_table;
}

void create_multi_move_table(int n, int c, int pn, int size, const std::vector<int> &table, std::vector<int> &move_table)
{
    move_table = std::vector<int>(size * 18, -1);
    int tmp;
    int tmp_i;
    std::vector<int> a(n);
    std::vector<int> b(n);
    std::vector<int> inv_move = {2, 1, 0, 5, 4, 3, 8, 7, 6, 11, 10, 9, 14, 13, 12, 17, 16, 15};
    for (int i = 0; i < size; ++i)
    {
        index_to_array(a, i, n, c, pn);
        tmp_i = i * 18;
        for (int j = 0; j < 18; ++j)
        {
            if (move_table[tmp_i + j] == -1)
            {
                for (int k = 0; k < n; ++k)
                {
                    b[k] = table[a[k] + j];
                }
                tmp = array_to_index(b, n, c, pn);
                move_table[tmp_i + j] = tmp;
                move_table[tmp * 18 + inv_move[j]] = i;
            }
        }
    }
}

void create_prune_table2(int index1, int index2, int size1, int size2, int depth,
                         const std::vector<int> &table1, const std::vector<int> &table2,
                         std::vector<unsigned char> &prune_table)
{
    int size = size1 * size2;
    prune_table = std::vector<unsigned char>(size, 255);
    prune_table[index1 * size2 + index2] = 0;
    int next_i;
    int index1_tmp;
    int index2_tmp;
    int next_d;
    int num_filled = 1;
    int num_old = 1;

    for (int d = 0; d < depth; ++d)
    {
        next_d = d + 1;
        for (int i = 0; i < size; ++i)
        {
            if (prune_table[i] == d)
            {
                index1_tmp = (i / size2) * 18;
                index2_tmp = (i % size2) * 18;
                for (int j = 0; j < 18; ++j)
                {
                    next_i = table1[index1_tmp + j] * size2 + table2[index2_tmp + j];
                    if (prune_table[next_i] == 255)
                    {
                        prune_table[next_i] = next_d;
                        num_filled++;
                    }
                }
            }
        }
        if (num_filled == num_old)
        {
            break;
        }
        num_old = num_filled;
    }
}

std::vector<bool> create_ma_table()
{
    std::vector<bool> ma;
    ma.reserve(19 * 18);
    bool condition;
    for (int prev = 0; prev < 19; ++prev)
    {
        for (int i = 0; i < 18; ++i)
        {
            condition = (prev < 18) &&
                        (i / 3 == prev / 3 ||
                         ((i / 3) / 2 == (prev / 3) / 2 && (prev / 3) % 2 > (i / 3) % 2));
            ma.emplace_back(condition);
        }
    }
    return ma;
}

static constexpr float LOAD_FACTOR = 0.90f;

// Bucket sizing configuration: 2M / 2M / 1M / 1M
static constexpr size_t BUCKET_2M = (1ULL << 21); // 2,097,152
static constexpr size_t BUCKET_1M = (1ULL << 20); // 1,048,576

static constexpr size_t TARGET_NODES_2M = static_cast<size_t>(BUCKET_2M * LOAD_FACTOR); // ~1,887,436 nodes
static constexpr size_t TARGET_NODES_1M = static_cast<size_t>(BUCKET_1M * LOAD_FACTOR); // ~943,718 nodes


struct xxxxcross_search
{
    std::vector<int> sol;
    std::string scramble;
    std::string tmp;
    std::mt19937_64 generator;

    // Common Move tables
    std::vector<int> edge_move_table;
    std::vector<int> corner_move_table;
    std::vector<int> multi_move_table_4e; // Cross 4E, Slot 4E  (190080 * 18)
    std::vector<int> multi_move_table_4c; // Slot 4 Corners (136080 * 18)

    // 8連 Pruning tables: Cross 4E * Single Part (Depth 10)
    // Corners: DLB(4), DBR(5), DFR(6), DFL(7)
    std::vector<unsigned char> prune_table_4e_c1;
    std::vector<unsigned char> prune_table_4e_c2;
    std::vector<unsigned char> prune_table_4e_c3;
    std::vector<unsigned char> prune_table_4e_c4;

    // Edges: BL(0), BR(1), FR(2), FL(3)
    std::vector<unsigned char> prune_table_4e_e1;
    std::vector<unsigned char> prune_table_4e_e2;
    std::vector<unsigned char> prune_table_4e_e3;
    std::vector<unsigned char> prune_table_4e_e4;

    // Search database (BFS + Local Expansion)
    std::vector<std::vector<uint64_t>> index_pairs;
    std::vector<int> num_list;

    std::vector<bool> ma;

    // State sizes
    static constexpr uint64_t SIZE_4E = 190080ULL; // 24 * 22 * 20 * 18
    static constexpr uint64_t SIZE_4C = 136080ULL; // 8 * 7 * 6 * 5 * 81
    static constexpr uint64_t SIZE_C  = 24ULL;     // 8 * 3
    static constexpr uint64_t SIZE_E  = 24ULL;     // 12 * 2
    static constexpr uint64_t SIZE_4E_4C = SIZE_4E * SIZE_4C; // ~2.586 * 10^10

    // Goals
    int goal_cross_4e;
    int goal_slot_4e;
    int goal_slot_4c;
    uint64_t goal_node;

    static constexpr int GOAL_C1 = 4 * 3 + 0; // DLB (BL slot)
    static constexpr int GOAL_C2 = 5 * 3 + 0; // DBR (BR slot)
    static constexpr int GOAL_C3 = 6 * 3 + 0; // DFR (FR slot)
    static constexpr int GOAL_C4 = 7 * 3 + 0; // DFL (FL slot)

    static constexpr int GOAL_E1 = 0 * 2 + 0; // BL edge
    static constexpr int GOAL_E2 = 1 * 2 + 0; // BR edge
    static constexpr int GOAL_E3 = 2 * 2 + 0; // FR edge
    static constexpr int GOAL_E4 = 3 * 2 + 0; // FL edge

    xxxxcross_search()
    {
        std::random_device rd;
        generator.seed(rd());

        // Basic move tables
        edge_move_table = create_edge_move_table();
        corner_move_table = create_corner_move_table();

        // 4 Edges move table (Cross 4E, Slot)
        create_multi_move_table(4, 2, 12, SIZE_4E, edge_move_table, multi_move_table_4e);

        // 4 Corners move table (Slot 4C: DLB, DBR, DFR, DFL)
        create_multi_move_table(4, 3, 8, SIZE_4C, corner_move_table, multi_move_table_4c);

        // Set Cross 4 Edges goal: DF(8), DL(9), DB(10), DR(11)
        std::vector<int> cross_edges = {8 * 2 + 0, 9 * 2 + 0, 10 * 2 + 0, 11 * 2 + 0};
        goal_cross_4e = array_to_index(cross_edges, 4, 2, 12);

        // Set Slot 4 Edges goal: BL(0), BR(1), FR(2), FL(3)
        std::vector<int> slot_edges = {0 * 2 + 0, 1 * 2 + 0, 2 * 2 + 0, 3 * 2 + 0};
        goal_slot_4e = array_to_index(slot_edges, 4, 2, 12);

        // Set Slot 4 Corners goal: DLB(4), DBR(5), DFR(6), DFL(7)
        std::vector<int> slot_corners = {GOAL_C1, GOAL_C2, GOAL_C3, GOAL_C4};
        goal_slot_4c = array_to_index(slot_corners, 4, 3, 8);

        // Composite goal node (uint64 packing)
        goal_node = static_cast<uint64_t>(goal_cross_4e) * SIZE_4E_4C +
                    static_cast<uint64_t>(goal_slot_4e) * SIZE_4C +
                    goal_slot_4c;

        // Pruning tables: Cross 4E * Single Corner (depth 10)
        create_prune_table2(goal_cross_4e, GOAL_C1, SIZE_4E, SIZE_C, 10,
                            multi_move_table_4e, corner_move_table, prune_table_4e_c1);
        create_prune_table2(goal_cross_4e, GOAL_C2, SIZE_4E, SIZE_C, 10,
                            multi_move_table_4e, corner_move_table, prune_table_4e_c2);
        create_prune_table2(goal_cross_4e, GOAL_C3, SIZE_4E, SIZE_C, 10,
                            multi_move_table_4e, corner_move_table, prune_table_4e_c3);
        create_prune_table2(goal_cross_4e, GOAL_C4, SIZE_4E, SIZE_C, 10,
                            multi_move_table_4e, corner_move_table, prune_table_4e_c4);

        // Pruning tables: Cross 4E * Single Edge (depth 10)
        create_prune_table2(goal_cross_4e, GOAL_E1, SIZE_4E, SIZE_E, 10,
                            multi_move_table_4e, edge_move_table, prune_table_4e_e1);
        create_prune_table2(goal_cross_4e, GOAL_E2, SIZE_4E, SIZE_E, 10,
                            multi_move_table_4e, edge_move_table, prune_table_4e_e2);
        create_prune_table2(goal_cross_4e, GOAL_E3, SIZE_4E, SIZE_E, 10,
                            multi_move_table_4e, edge_move_table, prune_table_4e_e3);
        create_prune_table2(goal_cross_4e, GOAL_E4, SIZE_4E, SIZE_E, 10,
                            multi_move_table_4e, edge_move_table, prune_table_4e_e4);

        ma = create_ma_table();

        build_database();
    }

    void expand_depth_partial(int parent_d, int next_d,
                              const tsl::robin_set<uint64_t> &parent_set,
                              const std::vector<uint64_t> &parent_vec,
                              const tsl::robin_set<uint64_t> *grandparent_set,
                              size_t bucket_size,
                              size_t target_nodes)
    {
        tsl::robin_set<uint64_t> next_set;
        next_set.max_load_factor(LOAD_FACTOR);
        next_set.rehash(bucket_size);

        index_pairs[next_d].clear();
        index_pairs[next_d].reserve(target_nodes);

        std::uniform_int_distribution<size_t> parent_dist(0, parent_vec.size() - 1);
        std::uniform_int_distribution<int> move_dist(0, 17);

        size_t max_attempts = target_nodes * 12;
        size_t attempts = 0;

        while (next_set.size() < target_nodes && attempts < max_attempts)
        {
            attempts++;
            uint64_t p_node = parent_vec[parent_dist(generator)];

            // Unpack 64-bit composite state
            int idx_cross_4e = static_cast<int>(p_node / SIZE_4E_4C);
            uint64_t rem = p_node % SIZE_4E_4C;
            int idx_slot_4e = static_cast<int>(rem / SIZE_4C);
            int idx_slot_4c = static_cast<int>(rem % SIZE_4C);

            int move = move_dist(generator);

            int next_cross_4e = multi_move_table_4e[idx_cross_4e * 18 + move];
            int next_slot_4e  = multi_move_table_4e[idx_slot_4e * 18 + move];
            int next_slot_4c  = multi_move_table_4c[idx_slot_4c * 18 + move];

            uint64_t next_node = static_cast<uint64_t>(next_cross_4e) * SIZE_4E_4C +
                                 static_cast<uint64_t>(next_slot_4e) * SIZE_4C +
                                 next_slot_4c;

            if (parent_set.find(next_node) != parent_set.end() ||
                next_set.find(next_node) != next_set.end())
            {
                continue;
            }

            // Backtrace pruning to avoid cycles returning to grandparent depth
            if (grandparent_set != nullptr)
            {
                bool back_to_grandparent = false;
                int b_cross_stride  = next_cross_4e * 18;
                int b_slot_e_stride = next_slot_4e * 18;
                int b_slot_c_stride = next_slot_4c * 18;

                for (int b_move = 0; b_move < 18; ++b_move)
                {
                    int prev_cross_4e = multi_move_table_4e[b_cross_stride + b_move];
                    int prev_slot_4e  = multi_move_table_4e[b_slot_e_stride + b_move];
                    int prev_slot_4c  = multi_move_table_4c[b_slot_c_stride + b_move];

                    uint64_t prev_node = static_cast<uint64_t>(prev_cross_4e) * SIZE_4E_4C +
                                         static_cast<uint64_t>(prev_slot_4e) * SIZE_4C +
                                         prev_slot_4c;

                    if (grandparent_set->find(prev_node) != grandparent_set->end())
                    {
                        back_to_grandparent = true;
                        break;
                    }
                }

                if (back_to_grandparent)
                {
                    continue;
                }
            }

            if (next_set.will_rehash_on_next_insert())
            {
                break;
            }

            next_set.insert(next_node);
            index_pairs[next_d].push_back(next_node);
        }

        index_pairs[next_d].shrink_to_fit();
        num_list[next_d] = static_cast<int>(index_pairs[next_d].size());
        std::cout << "Depth " << next_d << ": " << num_list[next_d]
                  << " nodes (Bucket: " << (bucket_size >> 20) << "M)" << std::endl;

        {
            tsl::robin_set<uint64_t> temp;
            next_set.swap(temp);
        }
    }

    void build_database()
    {
        // Allocate depths 0 to 14
        index_pairs.resize(15);
        num_list.resize(15, 0);

        index_pairs[0].push_back(goal_node);
        num_list[0] = 1;

        std::cout << "\n=== Phase 1: Full BFS (Depths 1-6) [XXXXCross / Full F2L] ===" << std::endl;
        std::cout << "Depth 0: " << num_list[0] << " nodes" << std::endl;

        tsl::robin_set<uint64_t> prev_set, cur_set, next_set;
        prev_set.max_load_factor(LOAD_FACTOR);
        cur_set.max_load_factor(LOAD_FACTOR);
        next_set.max_load_factor(LOAD_FACTOR);

        cur_set.insert(goal_node);

        for (int d = 1; d <= 6; ++d)
        {
            next_set.clear();
            for (uint64_t node : cur_set)
            {
                int idx_cross_4e = static_cast<int>(node / SIZE_4E_4C);
                uint64_t rem = node % SIZE_4E_4C;
                int idx_slot_4e = static_cast<int>(rem / SIZE_4C);
                int idx_slot_4c = static_cast<int>(rem % SIZE_4C);

                int stride_cross_4e = idx_cross_4e * 18;
                int stride_slot_4e  = idx_slot_4e * 18;
                int stride_slot_4c  = idx_slot_4c * 18;

                for (int move = 0; move < 18; ++move)
                {
                    int next_cross_4e = multi_move_table_4e[stride_cross_4e + move];
                    int next_slot_4e  = multi_move_table_4e[stride_slot_4e + move];
                    int next_slot_4c  = multi_move_table_4c[stride_slot_4c + move];

                    uint64_t next_node = static_cast<uint64_t>(next_cross_4e) * SIZE_4E_4C +
                                         static_cast<uint64_t>(next_slot_4e) * SIZE_4C +
                                         next_slot_4c;

                    if (cur_set.find(next_node) == cur_set.end() &&
                        prev_set.find(next_node) == prev_set.end())
                    {
                        next_set.insert(next_node);
                    }
                }
            }

            index_pairs[d].assign(next_set.begin(), next_set.end());
            index_pairs[d].shrink_to_fit();
            num_list[d] = static_cast<int>(index_pairs[d].size());

            std::cout << "Depth " << d << ": " << num_list[d] << " nodes" << std::endl;

            prev_set = std::move(cur_set);
            cur_set = std::move(next_set);
        }

        {
            tsl::robin_set<uint64_t> temp;
            prev_set.swap(temp);
        }

        std::cout << "\n=== Phase 2: Local Expansion [XXXXCross / Full F2L] ===" << std::endl;

        tsl::robin_set<uint64_t> depth6_set = std::move(cur_set);

        // Depth 7: 2M bucket from Depth 6
        expand_depth_partial(6, 7, depth6_set, index_pairs[6], nullptr,
                             BUCKET_2M, TARGET_NODES_2M);

        // Depth 8: 2M bucket with Depth 6 backtrace check
        tsl::robin_set<uint64_t> depth7_set;
        depth7_set.max_load_factor(LOAD_FACTOR);
        depth7_set.insert(index_pairs[7].begin(), index_pairs[7].end());
        expand_depth_partial(7, 8, depth7_set, index_pairs[7], &depth6_set,
                             BUCKET_2M, TARGET_NODES_2M);

        {
            tsl::robin_set<uint64_t> temp;
            depth6_set.swap(temp);
        }

        // Depth 9: 2M bucket with Depth 7 backtrace check
        tsl::robin_set<uint64_t> depth8_set;
        depth8_set.max_load_factor(LOAD_FACTOR);
        depth8_set.insert(index_pairs[8].begin(), index_pairs[8].end());
        expand_depth_partial(8, 9, depth8_set, index_pairs[8], &depth7_set,
                             BUCKET_2M, TARGET_NODES_2M);

        {
            tsl::robin_set<uint64_t> temp;
            depth7_set.swap(temp);
        }

        // Depth 10: 2M bucket with Depth 8 backtrace check
        tsl::robin_set<uint64_t> depth9_set;
        depth9_set.max_load_factor(LOAD_FACTOR);
        depth9_set.insert(index_pairs[9].begin(), index_pairs[9].end());
        expand_depth_partial(9, 10, depth9_set, index_pairs[9], &depth8_set,
                             BUCKET_2M, TARGET_NODES_2M);

        {
            tsl::robin_set<uint64_t> temp;
            depth8_set.swap(temp);
        }

        // Depth 11: 2M bucket with Depth 9 backtrace check
        tsl::robin_set<uint64_t> depth10_set;
        depth10_set.max_load_factor(LOAD_FACTOR);
        depth10_set.insert(index_pairs[10].begin(), index_pairs[10].end());
        expand_depth_partial(10, 11, depth10_set, index_pairs[10], &depth9_set,
                             BUCKET_2M, TARGET_NODES_2M);

        {
            tsl::robin_set<uint64_t> temp;
            depth9_set.swap(temp);
        }

        // Depth 12: 2M bucket with Depth 10 backtrace check
        tsl::robin_set<uint64_t> depth11_set;
        depth11_set.max_load_factor(LOAD_FACTOR);
        depth11_set.insert(index_pairs[11].begin(), index_pairs[11].end());
        expand_depth_partial(11, 12, depth11_set, index_pairs[11], &depth10_set,
                             BUCKET_2M, TARGET_NODES_2M);

        {
            tsl::robin_set<uint64_t> temp;
            depth10_set.swap(temp);
        }

        // Depth 13: 1M bucket with Depth 11 backtrace check
        tsl::robin_set<uint64_t> depth12_set;
        depth12_set.max_load_factor(LOAD_FACTOR);
        depth12_set.insert(index_pairs[12].begin(), index_pairs[12].end());
        expand_depth_partial(12, 13, depth12_set, index_pairs[12], &depth11_set,
                             BUCKET_1M, TARGET_NODES_1M);

        {
            tsl::robin_set<uint64_t> temp;
            depth11_set.swap(temp);
        }

        // Depth 14: 1M bucket with Depth 12 backtrace check
        tsl::robin_set<uint64_t> depth13_set;
        depth13_set.max_load_factor(LOAD_FACTOR);
        depth13_set.insert(index_pairs[13].begin(), index_pairs[13].end());
        expand_depth_partial(13, 14, depth13_set, index_pairs[13], &depth12_set,
                             BUCKET_1M, TARGET_NODES_1M);

        {
            tsl::robin_set<uint64_t> temp;
            depth12_set.swap(temp);
        }
        {
            tsl::robin_set<uint64_t> temp;
            depth13_set.swap(temp);
        }

        std::cout << "XXXXCross Database Construction Complete (Depths 0-14)." << std::endl;
    }

    bool depth_limited_search(int arg_cross_4e,
                              int arg_c1, int arg_c2, int arg_c3, int arg_c4,
                              int arg_e1, int arg_e2, int arg_e3, int arg_e4,
                              int depth, int prev)
    {
        for (int i = 0; i < 18; ++i)
        {
            if (ma[prev + i])
            {
                continue;
            }

            int next_cross_4e = multi_move_table_4e[arg_cross_4e + i];

            // 1. Dual prune check: Cross 4E + Corner 1 (DLB)
            int next_c1 = corner_move_table[arg_c1 + i];
            int p_c1 = prune_table_4e_c1[next_cross_4e * SIZE_C + next_c1];
            int h_c1 = (p_c1 == 255) ? 11 : p_c1;
            if (h_c1 >= depth) continue;

            // 2. Dual prune check: Cross 4E + Corner 2 (DBR)
            int next_c2 = corner_move_table[arg_c2 + i];
            int p_c2 = prune_table_4e_c2[next_cross_4e * SIZE_C + next_c2];
            int h_c2 = (p_c2 == 255) ? 11 : p_c2;
            if (h_c2 >= depth) continue;

            // 3. Dual prune check: Cross 4E + Corner 3 (DFR)
            int next_c3 = corner_move_table[arg_c3 + i];
            int p_c3 = prune_table_4e_c3[next_cross_4e * SIZE_C + next_c3];
            int h_c3 = (p_c3 == 255) ? 11 : p_c3;
            if (h_c3 >= depth) continue;

            // 4. Dual prune check: Cross 4E + Corner 4 (DFL)
            int next_c4 = corner_move_table[arg_c4 + i];
            int p_c4 = prune_table_4e_c4[next_cross_4e * SIZE_C + next_c4];
            int h_c4 = (p_c4 == 255) ? 11 : p_c4;
            if (h_c4 >= depth) continue;

            // 5. Dual prune check: Cross 4E + Edge 1 (BL)
            int next_e1 = edge_move_table[arg_e1 + i];
            int p_e1 = prune_table_4e_e1[next_cross_4e * SIZE_E + next_e1];
            int h_e1 = (p_e1 == 255) ? 11 : p_e1;
            if (h_e1 >= depth) continue;

            // 6. Dual prune check: Cross 4E + Edge 2 (BR)
            int next_e2 = edge_move_table[arg_e2 + i];
            int p_e2 = prune_table_4e_e2[next_cross_4e * SIZE_E + next_e2];
            int h_e2 = (p_e2 == 255) ? 11 : p_e2;
            if (h_e2 >= depth) continue;

            // 7. Dual prune check: Cross 4E + Edge 3 (FR)
            int next_e3 = edge_move_table[arg_e3 + i];
            int p_e3 = prune_table_4e_e3[next_cross_4e * SIZE_E + next_e3];
            int h_e3 = (p_e3 == 255) ? 11 : p_e3;
            if (h_e3 >= depth) continue;

            // 8. Dual prune check: Cross 4E + Edge 4 (FL)
            int next_e4 = edge_move_table[arg_e4 + i];
            int p_e4 = prune_table_4e_e4[next_cross_4e * SIZE_E + next_e4];
            int h_e4 = (p_e4 == 255) ? 11 : p_e4;
            if (h_e4 >= depth) continue;

            sol.emplace_back(i);

            if (depth == 1)
            {
                if (next_cross_4e == goal_cross_4e &&
                    next_c1 == GOAL_C1 && next_c2 == GOAL_C2 && next_c3 == GOAL_C3 && next_c4 == GOAL_C4 &&
                    next_e1 == GOAL_E1 && next_e2 == GOAL_E2 && next_e3 == GOAL_E3 && next_e4 == GOAL_E4)
                {
                    tmp = AlgToString(sol);
                    return true;
                }
            }
            else if (depth_limited_search(next_cross_4e * 18,
                                          next_c1 * 18, next_c2 * 18, next_c3 * 18, next_c4 * 18,
                                          next_e1 * 18, next_e2 * 18, next_e3 * 18, next_e4 * 18,
                                          depth - 1, i * 18))
            {
                return true;
            }

            sol.pop_back();
        }
        return false;
    }

    std::vector<int> generate_raw_walk(int len)
    {
        std::vector<int> walk;
        walk.reserve(len);

        int cur_cross_4e = goal_cross_4e;
        int cur_slot_4e  = goal_slot_4e;
        int cur_slot_4c  = goal_slot_4c;

        int c1 = GOAL_C1;
        int c2 = GOAL_C2;
        int c3 = GOAL_C3;
        int c4 = GOAL_C4;

        int e1 = GOAL_E1;
        int e2 = GOAL_E2;
        int e3 = GOAL_E3;
        int e4 = GOAL_E4;

        int prev = 18;

        for (int step = 0; step < len; ++step)
        {
            std::vector<int> candidate_moves;
            candidate_moves.reserve(18);

            // Compute current heuristic distance across all 8 dual prune tables
            int p_c1 = prune_table_4e_c1[cur_cross_4e * SIZE_C + c1];
            int p_c2 = prune_table_4e_c2[cur_cross_4e * SIZE_C + c2];
            int p_c3 = prune_table_4e_c3[cur_cross_4e * SIZE_C + c3];
            int p_c4 = prune_table_4e_c4[cur_cross_4e * SIZE_C + c4];

            int p_e1 = prune_table_4e_e1[cur_cross_4e * SIZE_E + e1];
            int p_e2 = prune_table_4e_e2[cur_cross_4e * SIZE_E + e2];
            int p_e3 = prune_table_4e_e3[cur_cross_4e * SIZE_E + e3];
            int p_e4 = prune_table_4e_e4[cur_cross_4e * SIZE_E + e4];

            int cur_dist = std::max({(p_c1 == 255 ? 11 : p_c1),
                                     (p_c2 == 255 ? 11 : p_c2),
                                     (p_c3 == 255 ? 11 : p_c3),
                                     (p_c4 == 255 ? 11 : p_c4),
                                     (p_e1 == 255 ? 11 : p_e1),
                                     (p_e2 == 255 ? 11 : p_e2),
                                     (p_e3 == 255 ? 11 : p_e3),
                                     (p_e4 == 255 ? 11 : p_e4)});

            for (int m = 0; m < 18; ++m)
            {
                if (ma[prev * 18 + m])
                {
                    continue;
                }

                int next_cross_4e = multi_move_table_4e[cur_cross_4e * 18 + m];

                int next_c1 = corner_move_table[c1 * 18 + m];
                int next_c2 = corner_move_table[c2 * 18 + m];
                int next_c3 = corner_move_table[c3 * 18 + m];
                int next_c4 = corner_move_table[c4 * 18 + m];

                int next_e1 = edge_move_table[e1 * 18 + m];
                int next_e2 = edge_move_table[e2 * 18 + m];
                int next_e3 = edge_move_table[e3 * 18 + m];
                int next_e4 = edge_move_table[e4 * 18 + m];

                int np_c1 = prune_table_4e_c1[next_cross_4e * SIZE_C + next_c1];
                int np_c2 = prune_table_4e_c2[next_cross_4e * SIZE_C + next_c2];
                int np_c3 = prune_table_4e_c3[next_cross_4e * SIZE_C + next_c3];
                int np_c4 = prune_table_4e_c4[next_cross_4e * SIZE_C + next_c4];

                int np_e1 = prune_table_4e_e1[next_cross_4e * SIZE_E + next_e1];
                int np_e2 = prune_table_4e_e2[next_cross_4e * SIZE_E + next_e2];
                int np_e3 = prune_table_4e_e3[next_cross_4e * SIZE_E + next_e3];
                int np_e4 = prune_table_4e_e4[next_cross_4e * SIZE_E + next_e4];

                int next_dist = std::max({(np_c1 == 255 ? 11 : np_c1),
                                          (np_c2 == 255 ? 11 : np_c2),
                                          (np_c3 == 255 ? 11 : np_c3),
                                          (np_c4 == 255 ? 11 : np_c4),
                                          (np_e1 == 255 ? 11 : np_e1),
                                          (np_e2 == 255 ? 11 : np_e2),
                                          (np_e3 == 255 ? 11 : np_e3),
                                          (np_e4 == 255 ? 11 : np_e4)});

                // Suppress backtracking towards origin in early exploration steps
                if (step < 7 && next_dist < cur_dist)
                {
                    continue;
                }
                candidate_moves.push_back(m);
            }

            if (candidate_moves.empty())
            {
                return {};
            }

            std::uniform_int_distribution<size_t> dist(0, candidate_moves.size() - 1);
            int chosen_move = candidate_moves[dist(generator)];

            walk.push_back(chosen_move);

            cur_cross_4e = multi_move_table_4e[cur_cross_4e * 18 + chosen_move];
            cur_slot_4e  = multi_move_table_4e[cur_slot_4e * 18 + chosen_move];
            cur_slot_4c  = multi_move_table_4c[cur_slot_4c * 18 + chosen_move];

            c1 = corner_move_table[c1 * 18 + chosen_move];
            c2 = corner_move_table[c2 * 18 + chosen_move];
            c3 = corner_move_table[c3 * 18 + chosen_move];
            c4 = corner_move_table[c4 * 18 + chosen_move];

            e1 = edge_move_table[e1 * 18 + chosen_move];
            e2 = edge_move_table[e2 * 18 + chosen_move];
            e3 = edge_move_table[e3 * 18 + chosen_move];
            e4 = edge_move_table[e4 * 18 + chosen_move];

            prev = chosen_move;
        }

        return walk;
    }

    std::string get_xxxx_cross_scramble(int len)
    {
        if (len <= 0 || len >= static_cast<int>(index_pairs.size()) || index_pairs[len].empty())
        {
            return "";
        }

        // Adaptive attempt count based on target depth
        const int max_attempts = (len >= 13) ? 30 : (len >= 11 ? 60 : 150);
        std::uniform_int_distribution<size_t> dist(0, index_pairs[len].size() - 1);

        std::vector<int> corners_arr(4);
        std::vector<int> edges_arr(4);

        for (int attempt = 0; attempt < max_attempts; ++attempt)
        {
            sol.clear();
            uint64_t node = index_pairs[len][dist(generator)];

            // Unpack composite 64-bit node
            int idx_cross_4e = static_cast<int>(node / SIZE_4E_4C);
            uint64_t rem = node % SIZE_4E_4C;
            int idx_slot_4e = static_cast<int>(rem / SIZE_4C);
            int idx_slot_4c = static_cast<int>(rem % SIZE_4C);

            // Unpack 4 slot corners (pn=8, c=3, n=4)
            index_to_array(corners_arr, idx_slot_4c, 4, 3, 8);
            int c1_stride = corners_arr[0];
            int c2_stride = corners_arr[1];
            int c3_stride = corners_arr[2];
            int c4_stride = corners_arr[3];

            int c1 = c1_stride / 18;
            int c2 = c2_stride / 18;
            int c3 = c3_stride / 18;
            int c4 = c4_stride / 18;

            // Unpack 4 slot edges (pn=12, c=2, n=4)
            index_to_array(edges_arr, idx_slot_4e, 4, 2, 12);
            int e1_stride = edges_arr[0];
            int e2_stride = edges_arr[1];
            int e3_stride = edges_arr[2];
            int e4_stride = edges_arr[3];

            int e1 = e1_stride / 18;
            int e2 = e2_stride / 18;
            int e3 = e3_stride / 18;
            int e4 = e4_stride / 18;

            // Heuristic estimate from 8 pruning tables
            int p_c1 = prune_table_4e_c1[idx_cross_4e * SIZE_C + c1];
            int p_c2 = prune_table_4e_c2[idx_cross_4e * SIZE_C + c2];
            int p_c3 = prune_table_4e_c3[idx_cross_4e * SIZE_C + c3];
            int p_c4 = prune_table_4e_c4[idx_cross_4e * SIZE_C + c4];

            int p_e1 = prune_table_4e_e1[idx_cross_4e * SIZE_E + e1];
            int p_e2 = prune_table_4e_e2[idx_cross_4e * SIZE_E + e2];
            int p_e3 = prune_table_4e_e3[idx_cross_4e * SIZE_E + e3];
            int p_e4 = prune_table_4e_e4[idx_cross_4e * SIZE_E + e4];

            int d_min = std::max({(p_c1 == 255 ? 1 : p_c1),
                                  (p_c2 == 255 ? 1 : p_c2),
                                  (p_c3 == 255 ? 1 : p_c3),
                                  (p_c4 == 255 ? 1 : p_c4),
                                  (p_e1 == 255 ? 1 : p_e1),
                                  (p_e2 == 255 ? 1 : p_e2),
                                  (p_e3 == 255 ? 1 : p_e3),
                                  (p_e4 == 255 ? 1 : p_e4)});
            if (d_min == 0)
            {
                d_min = 1;
            }

            // Verify whether the sampled state strictly requires `len` moves
            int actual_depth = -1;
            for (int d = d_min; d <= len; ++d)
            {
                if (depth_limited_search(idx_cross_4e * 18,
                                         c1_stride, c2_stride, c3_stride, c4_stride,
                                         e1_stride, e2_stride, e3_stride, e4_stride,
                                         d, 18 * 18))
                {
                    actual_depth = d;
                    break;
                }
            }

            if (actual_depth == len)
            {
                return tmp;
            }
        }

        return "";
    }

    // Stage 1: Solve XCross (Cross 4E + BL Slot)
    bool depth_limited_search_xcross(int arg_cross_4e, int arg_e1, int arg_c1,
                                     int depth, int prev)
    {
        for (int i = 0; i < 18; ++i)
        {
            if (ma[prev + i])
            {
                continue;
            }

            int next_cross_4e = multi_move_table_4e[arg_cross_4e + i];

            // Prune check 1: Cross 4E + BL Corner (c1)
            int next_c1 = corner_move_table[arg_c1 + i];
            int p1 = prune_table_4e_c1[next_cross_4e * SIZE_C + next_c1];
            int h1 = (p1 == 255) ? 11 : p1;
            if (h1 >= depth)
            {
                continue;
            }

            // Prune check 2: Cross 4E + BL Edge (e1)
            int next_e1 = edge_move_table[arg_e1 + i];
            int pe1 = prune_table_4e_e1[next_cross_4e * SIZE_E + next_e1];
            int he1 = (pe1 == 255) ? 11 : pe1;
            if (he1 >= depth)
            {
                continue;
            }

            sol.emplace_back(i);

            if (depth == 1)
            {
                if (next_cross_4e == goal_cross_4e && next_e1 == GOAL_E1 && next_c1 == GOAL_C1)
                {
                    tmp = AlgToString(sol);
                    return true;
                }
            }
            else if (depth_limited_search_xcross(next_cross_4e * 18, next_e1 * 18, next_c1 * 18,
                                                depth - 1, i * 18))
            {
                return true;
            }

            sol.pop_back();
        }
        return false;
    }

    std::string start_search_xcross(const std::string &arg_scramble, int max_depth = 10)
    {
        sol.clear();
        std::vector<int> alg = StringToAlg(arg_scramble);

        int idx_cross_4e = goal_cross_4e;
        int e1 = GOAL_E1;
        int c1 = GOAL_C1;

        for (int move : alg)
        {
            idx_cross_4e = multi_move_table_4e[idx_cross_4e * 18 + move];
            e1 = edge_move_table[e1 * 18 + move];
            c1 = corner_move_table[c1 * 18 + move];
        }

        if (idx_cross_4e == goal_cross_4e && e1 == GOAL_E1 && c1 == GOAL_C1)
        {
            return "";
        }

        int p1 = prune_table_4e_c1[idx_cross_4e * SIZE_C + c1];
        int pe1 = prune_table_4e_e1[idx_cross_4e * SIZE_E + e1];
        int d_min = std::max((p1 == 255 ? 1 : p1), (pe1 == 255 ? 1 : pe1));
        if (d_min == 0)
        {
            d_min = 1;
        }

        for (int d = d_min; d <= max_depth; ++d)
        {
            if (depth_limited_search_xcross(idx_cross_4e * 18, e1 * 18, c1 * 18,
                                           d, 18 * 18))
            {
                return tmp;
            }
        }
        return "";
    }

    // Two-stage solver: XCross -> Full XXXXCross
    std::string start_search(const std::string &arg_scramble, int max_depth = 14)
    {
        // Stage 1: Solve XCross (Cross 4E + BL Slot)
        std::string xcross_sol = start_search_xcross(arg_scramble);

        // Concatenate incoming scramble with XCross solution
        std::string stage2_scramble = arg_scramble;
        if (!xcross_sol.empty())
        {
            if (!stage2_scramble.empty() && stage2_scramble.back() != ' ')
            {
                stage2_scramble += " ";
            }
            stage2_scramble += xcross_sol;
        }

        // Stage 2: Solve remaining 3 slots towards complete XXXXCross (Full F2L)
        sol.clear();
        std::vector<int> alg = StringToAlg(stage2_scramble);

        int idx_cross_4e = goal_cross_4e;
        int c1 = GOAL_C1;
        int c2 = GOAL_C2;
        int c3 = GOAL_C3;
        int c4 = GOAL_C4;

        int e1 = GOAL_E1;
        int e2 = GOAL_E2;
        int e3 = GOAL_E3;
        int e4 = GOAL_E4;

        for (int move : alg)
        {
            idx_cross_4e = multi_move_table_4e[idx_cross_4e * 18 + move];
            c1 = corner_move_table[c1 * 18 + move];
            c2 = corner_move_table[c2 * 18 + move];
            c3 = corner_move_table[c3 * 18 + move];
            c4 = corner_move_table[c4 * 18 + move];

            e1 = edge_move_table[e1 * 18 + move];
            e2 = edge_move_table[e2 * 18 + move];
            e3 = edge_move_table[e3 * 18 + move];
            e4 = edge_move_table[e4 * 18 + move];
        }

        if (idx_cross_4e == goal_cross_4e &&
            c1 == GOAL_C1 && c2 == GOAL_C2 && c3 == GOAL_C3 && c4 == GOAL_C4 &&
            e1 == GOAL_E1 && e2 == GOAL_E2 && e3 == GOAL_E3 && e4 == GOAL_E4)
        {
            return xcross_sol;
        }

        // Determine optimal start depth (d_min) using the maximum across all 8 pruning tables
        int p_c1 = prune_table_4e_c1[idx_cross_4e * SIZE_C + c1];
        int p_c2 = prune_table_4e_c2[idx_cross_4e * SIZE_C + c2];
        int p_c3 = prune_table_4e_c3[idx_cross_4e * SIZE_C + c3];
        int p_c4 = prune_table_4e_c4[idx_cross_4e * SIZE_C + c4];

        int p_e1 = prune_table_4e_e1[idx_cross_4e * SIZE_E + e1];
        int p_e2 = prune_table_4e_e2[idx_cross_4e * SIZE_E + e2];
        int p_e3 = prune_table_4e_e3[idx_cross_4e * SIZE_E + e3];
        int p_e4 = prune_table_4e_e4[idx_cross_4e * SIZE_E + e4];

        int d_min = std::max({(p_c1 == 255 ? 1 : p_c1),
                              (p_c2 == 255 ? 1 : p_c2),
                              (p_c3 == 255 ? 1 : p_c3),
                              (p_c4 == 255 ? 1 : p_c4),
                              (p_e1 == 255 ? 1 : p_e1),
                              (p_e2 == 255 ? 1 : p_e2),
                              (p_e3 == 255 ? 1 : p_e3),
                              (p_e4 == 255 ? 1 : p_e4)});
        if (d_min == 0)
        {
            d_min = 1;
        }

        for (int d = d_min; d <= max_depth; ++d)
        {
            if (depth_limited_search(idx_cross_4e * 18,
                                     c1 * 18, c2 * 18, c3 * 18, c4 * 18,
                                     e1 * 18, e2 * 18, e3 * 18, e4 * 18,
                                     d, 18 * 18))
            {
                if (xcross_sol.empty())
                {
                    return tmp;
                }
                return xcross_sol + " " + tmp;
            }
        }

        return xcross_sol;
    }

    // Main interface for generating training scramble pairs
    std::string func(const std::string &arg_scramble = "",
                     const std::string &arg_length = "7")
    {
        int len = std::stoi(arg_length);

        // 1. Solve incoming random scramble R to fully solved F2L (XXXXCross)
        std::string sol_str = start_search(arg_scramble);

        // 2. Sample candidate state from precomputed database
        std::string w_str = get_xxxx_cross_scramble(len);

        // 3. Fallback: trial random walk if database sampling yields nothing
        if (w_str.empty())
        {
            const int max_trials = 50;

            for (int trial = 0; trial < max_trials; ++trial)
            {
                std::vector<int> candidate_walk = generate_raw_walk(len);
                if (candidate_walk.empty())
                {
                    continue;
                }

                // Simulate walk from origin to locate terminal state
                int cur_cross_4e = goal_cross_4e;
                int c1 = GOAL_C1;
                int c2 = GOAL_C2;
                int c3 = GOAL_C3;
                int c4 = GOAL_C4;

                int e1 = GOAL_E1;
                int e2 = GOAL_E2;
                int e3 = GOAL_E3;
                int e4 = GOAL_E4;

                for (int m : candidate_walk)
                {
                    cur_cross_4e = multi_move_table_4e[cur_cross_4e * 18 + m];
                    c1 = corner_move_table[c1 * 18 + m];
                    c2 = corner_move_table[c2 * 18 + m];
                    c3 = corner_move_table[c3 * 18 + m];
                    c4 = corner_move_table[c4 * 18 + m];

                    e1 = edge_move_table[e1 * 18 + m];
                    e2 = edge_move_table[e2 * 18 + m];
                    e3 = edge_move_table[e3 * 18 + m];
                    e4 = edge_move_table[e4 * 18 + m];
                }

                int p_c1 = prune_table_4e_c1[cur_cross_4e * SIZE_C + c1];
                int p_c2 = prune_table_4e_c2[cur_cross_4e * SIZE_C + c2];
                int p_c3 = prune_table_4e_c3[cur_cross_4e * SIZE_C + c3];
                int p_c4 = prune_table_4e_c4[cur_cross_4e * SIZE_C + c4];

                int p_e1 = prune_table_4e_e1[cur_cross_4e * SIZE_E + e1];
                int p_e2 = prune_table_4e_e2[cur_cross_4e * SIZE_E + e2];
                int p_e3 = prune_table_4e_e3[cur_cross_4e * SIZE_E + e3];
                int p_e4 = prune_table_4e_e4[cur_cross_4e * SIZE_E + e4];

                int d_min = std::max({(p_c1 == 255 ? 1 : p_c1),
                                      (p_c2 == 255 ? 1 : p_c2),
                                      (p_c3 == 255 ? 1 : p_c3),
                                      (p_c4 == 255 ? 1 : p_c4),
                                      (p_e1 == 255 ? 1 : p_e1),
                                      (p_e2 == 255 ? 1 : p_e2),
                                      (p_e3 == 255 ? 1 : p_e3),
                                      (p_e4 == 255 ? 1 : p_e4)});
                if (d_min == 0)
                {
                    d_min = 1;
                }

                int actual_depth = -1;
                sol.clear();

                for (int d = d_min; d <= len; ++d)
                {
                    if (depth_limited_search(cur_cross_4e * 18,
                                             c1 * 18, c2 * 18, c3 * 18, c4 * 18,
                                             e1 * 18, e2 * 18, e3 * 18, e4 * 18,
                                             d, 18 * 18))
                    {
                        actual_depth = d;
                        break;
                    }
                }

                if (actual_depth == len)
                {
                    w_str = tmp;
                    break;
                }
            }
        }

        std::string gen_str;
        if (w_str.empty())
        {
            gen_str = "RETRY_NEEDED";
        }
        else
        {
            gen_str = w_str;
        }

        return arg_scramble + " " + sol_str + "," + gen_str;
    }
};

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_BINDINGS(xxxx_cross_trainer_module)
{
    emscripten::class_<xxxxcross_search>("xxxxcross_search")
        .constructor<>()
        .function("func", &xxxxcross_search::func);
}
#endif

#ifndef __EMSCRIPTEN__
#include <chrono>
#include <iomanip>
#include <numeric>
// Generate a random WCA-style scramble
std::string generate_random_wca_scramble(std::mt19937_64 &rng, int length = 25)
{
    static const std::string faces[6][3] = {
        {"U", "U2", "U'"},
        {"D", "D2", "D'"},
        {"L", "L2", "L'"},
        {"R", "R2", "R'"},
        {"F", "F2", "F'"},
        {"B", "B2", "B'"}};

    std::uniform_int_distribution<int> face_dist(0, 5);
    std::uniform_int_distribution<int> move_dist(0, 2);

    std::string scramble = "";
    int last_axis = -1;
    int second_last_axis = -1;

    for (int i = 0; i < length; ++i)
    {
        int axis;
        while (true)
        {
            axis = face_dist(rng);
            if (axis == last_axis)
            {
                continue;
            }
            if ((axis / 2 == last_axis / 2) && (axis / 2 == second_last_axis / 2))
            {
                continue;
            }
            break;
        }

        second_last_axis = last_axis;
        last_axis = axis;

        int suffix = move_dist(rng);
        scramble += faces[axis][suffix] + " ";
    }

    if (!scramble.empty() && scramble.back() == ' ')
    {
        scramble.pop_back();
    }
    return scramble;
}

int main()
{
    std::cout << "=========================================================" << std::endl;
    std::cout << "     XXXXCross (Full F2L) Solver & Generator Test" << std::endl;
    std::cout << "=========================================================" << std::endl;

    // 1. Benchmark Table Construction & Database Build
    auto init_start = std::chrono::high_resolution_clock::now();

    std::cout << "\n[1/3] Initializing Tables and Precomputing Database..." << std::endl;
    xxxxcross_search solver;

    auto init_end = std::chrono::high_resolution_clock::now();
    double init_sec = std::chrono::duration<double>(init_end - init_start).count();
    std::cout << ">>> Initialization Complete in " << std::fixed << std::setprecision(2)
              << init_sec << " s\n" << std::endl;

    std::mt19937_64 rng(1337); // Fixed seed for reproducible benchmarks

    // 2. Benchmark Two-Stage Solver on Random Scrambles
    const int NUM_SOLVE_TESTS = 30;
    std::cout << "=========================================================" << std::endl;
    std::cout << "[2/3] Benchmarking Two-Stage Solver (" << NUM_SOLVE_TESTS << " Scrambles)" << std::endl;
    std::cout << "=========================================================" << std::endl;

    std::vector<double> solve_times_ms;
    std::vector<int> total_lengths;
    std::vector<int> stage1_lengths;
    std::vector<int> stage2_lengths;

    solve_times_ms.reserve(NUM_SOLVE_TESTS);
    total_lengths.reserve(NUM_SOLVE_TESTS);

    for (int i = 0; i < NUM_SOLVE_TESTS; ++i)
    {
        std::string scramble = generate_random_wca_scramble(rng, 25);

        auto t0 = std::chrono::high_resolution_clock::now();
        std::string solution = solver.start_search(scramble);
        auto t1 = std::chrono::high_resolution_clock::now();

        double elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        solve_times_ms.push_back(elapsed_ms);

        std::vector<int> sol_moves = StringToAlg(solution);
        int total_len = static_cast<int>(sol_moves.size());
        total_lengths.push_back(total_len);

        std::cout << "Test #" << std::setw(2) << (i + 1)
                  << " | Time: " << std::setw(6) << std::fixed << std::setprecision(1) << elapsed_ms << " ms"
                  << " | Solution Length: " << std::setw(2) << total_len << " moves"
                  << " | Sol: " << (solution.length() > 35 ? solution.substr(0, 32) + "..." : solution)
                  << std::endl;
    }

    double avg_solve_ms = std::accumulate(solve_times_ms.begin(), solve_times_ms.end(), 0.0) / NUM_SOLVE_TESTS;
    double max_solve_ms = *std::max_element(solve_times_ms.begin(), solve_times_ms.end());
    double min_solve_ms = *std::min_element(solve_times_ms.begin(), solve_times_ms.end());
    double avg_length   = std::accumulate(total_lengths.begin(), total_lengths.end(), 0.0) / NUM_SOLVE_TESTS;

    std::cout << "\n--- Solver Benchmark Summary ---" << std::endl;
    std::cout << "Avg Solve Time: " << std::fixed << std::setprecision(2) << avg_solve_ms << " ms"
              << " (Min: " << min_solve_ms << " ms, Max: " << max_solve_ms << " ms)" << std::endl;
    std::cout << "Avg Moves:      " << std::fixed << std::setprecision(2) << avg_length << " moves" << std::endl;

    // 3. Benchmark Scramble Generation (func) Across Depth Target Range
    std::cout << "\n=========================================================" << std::endl;
    std::cout << "[3/3] Benchmarking Scramble Generator (func)" << std::endl;
    std::cout << "=========================================================" << std::endl;

    std::vector<int> test_depths = {6, 8, 10, 12, 13};

    for (int target_len : test_depths)
    {
        std::string scramble = generate_random_wca_scramble(rng, 25);

        auto g0 = std::chrono::high_resolution_clock::now();
        std::string result = solver.func(scramble, std::to_string(target_len));
        auto g1 = std::chrono::high_resolution_clock::now();

        double gen_ms = std::chrono::duration<double, std::milli>(g1 - g0).count();

        // Parse result ("R + Sol, Scramble")
        size_t comma_pos = result.find(',');
        std::string gen_part = (comma_pos != std::string::npos) ? result.substr(comma_pos + 1) : result;
        int verified_len = static_cast<int>(StringToAlg(gen_part).size());

        std::cout << "Target Depth " << std::setw(2) << target_len
                  << " | Gen Time: " << std::setw(7) << std::fixed << std::setprecision(1) << gen_ms << " ms"
                  << " | Verified Depth: " << std::setw(2) << verified_len
                  << " | Scramble: " << (gen_part.length() > 30 ? gen_part.substr(0, 27) + "..." : gen_part)
                  << std::endl;
    }

    std::cout << "\n=========================================================" << std::endl;
    std::cout << "All Benchmarks Finished Successfully." << std::endl;
    std::cout << "=========================================================" << std::endl;

    return 0;
}
#endif
