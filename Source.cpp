#include "Index.h"
#include <algorithm>
#include <stdexcept>

int findLeaf(std::istream& file, int key, std::vector<int>& path) {
    path.clear();
    int index = ROOT;
    while (index >= ROOT) {
        if (std::find(path.begin(), path.end(), index) != path.end())
            throw std::runtime_error("Cycle in index");
        Node node = readNode(file, index);
        path.push_back(index);
        if (node[0] == LEAF) return index;
        if (node[0] != INTERNAL) return -1;
        // The first maximum >= key covers the requested range.
        index = -1;
        for (int j = 1; j <= 2 * CAPACITY && node[j] != -1; j += 2) {
            index = node[j + 1];
            if (key <= node[j]) break;
        }
    }
    return -1;
}