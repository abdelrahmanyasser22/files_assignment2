#include "TreeOperations.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

using namespace std;

int findLeaf(istream& file, int key, vector<int>& path) {
    path.clear();
    int index = ROOT;

    while (index >= ROOT) {
        if (find(path.begin(), path.end(), index) != path.end()) {
            throw runtime_error("Cycle in index");
        }

        Node node = readNode(file, index);
        if (node[0] == FREE) {
            return -1;
        }
        path.push_back(index);
        if (node[0] == LEAF) {
            return index;
        }
        if (node[0] != INTERNAL) {
            throw runtime_error("Invalid node type");
        }

        // A key above all maxima goes to the last child.
        index = -1;
        for (int j = 1; j <= 2 * CAPACITY && node[j] != -1; j += 2) {
            index = node[j + 1];
            if (key <= node[j]) {
                break;
            }
        }
        if (index < ROOT) {
            throw runtime_error("Missing child");
        }
    }
    return -1;
}

static int getMaxKey(const Node& node) {
    for (int j = 2 * CAPACITY - 1; j >= 1; j -= 2) {
        if (node[j] != -1) {
            return node[j];
        }
    }
    throw runtime_error("Empty child has no maximum");
}

using Entries = vector<pair<int, int>>;

static Node makeInternal(const Entries& entries, int first, int end) {
    if (end - first > CAPACITY) {
        throw runtime_error("Internal overflow");
    }

    Node node = emptyNode(INTERNAL);
    int slot = 1;

    for (int i = first; i < end; ++i) {
        node[slot++] = entries[i].first;
        node[slot++] = entries[i].second;
    }
    return node;
}

static bool hasSplitSpace(istream& file, const vector<int>& path) {
    // Each split needs one sibling. A root split needs two children.
    int needed = 0;
    for (int i = int(path.size()) - 1; i >= 0; --i) {
        if (i == 0) {
            needed += 2;
            break;
        }
        ++needed;

        Node parent = readNode(file, path[i - 1]);
        if (parent[2 * CAPACITY - 1] == -1) {
            break;
        }
    }

    int next = readNode(file, 0)[1];
    vector<int> seen;
    while (needed-- > 0) {
        if (next == -1) {
            return false;
        }

        if (next < ROOT || find(seen.begin(), seen.end(), next) != seen.end()) {
            throw runtime_error("Invalid free list");
        }
        seen.push_back(next);
        Node freeNode = readNode(file, next);
        if (freeNode[0] != FREE) {
            throw runtime_error("Expected free node");
        }
        next = freeNode[1];
    }
    return true;
}

static void growRoot(fstream& file, const Node& left, const Node& right) {
    int leftIndex = allocateNode(file, left[0]);
    int rightIndex = allocateNode(file, right[0]);
    writeNode(file, leftIndex, left);
    writeNode(file, rightIndex, right);

    Entries children = {{getMaxKey(left), leftIndex}, {getMaxKey(right), rightIndex}};
    Node newRoot = makeInternal(children, 0, 2);
    writeNode(file, ROOT, newRoot);
}

static void propagate(fstream& file, const vector<int>& path, int newRight) {
    for (int level = int(path.size()) - 2; level >= 0; --level) {
        int index = path[level];
        Node parent = readNode(file, index);
        Entries entries;
        for (int j = 1; j <= 2 * CAPACITY && parent[j] != -1; j += 2) {
            int child = parent[j + 1];
            Node childNode = readNode(file, child);
            entries.emplace_back(getMaxKey(childNode), child);

            if (child == path[level + 1] && newRight != -1) {
                Node rightNode = readNode(file, newRight);
                entries.emplace_back(getMaxKey(rightNode), newRight);
            }
        }
        int count = int(entries.size());
        if (count <= CAPACITY) {
            Node updated = makeInternal(entries, 0, count);

            if (updated != parent) {
                writeNode(file, index, updated);
            }

            if (getMaxKey(updated) == getMaxKey(parent)) {
                return;
            }

            newRight = -1;
        } else {
            Node left = makeInternal(entries, 0, count / 2);
            Node right = makeInternal(entries, count / 2, count);

            if (index == ROOT) {
                growRoot(file, left, right);
                return;
            }

            newRight = allocateNode(file, INTERNAL);
            writeNode(file, index, left);
            writeNode(file, newRight, right);
        }
    }
}

void updateParents(fstream& file, const vector<int>& path) {
    if (path.empty() || path.front() != ROOT) {
        throw invalid_argument("Missing path");
    }

    propagate(file, path, -1);
}

bool splitLeafAndUpdate(fstream& file, const vector<int>& path,
                        const Node& left, const Node& right) {
    if (path.empty() || path.front() != ROOT || left[0] != LEAF || right[0] != LEAF ||
        right[1] == -1 || getMaxKey(left) >= right[1]) {
        throw invalid_argument("Check path and sorted leaf halves");
    }

    if (!hasSplitSpace(file, path)) {
        return false;
    }

    if (path.back() == ROOT) {
        growRoot(file, left, right);
    } else {
        int sibling = allocateNode(file, LEAF);
        writeNode(file, path.back(), left);
        writeNode(file, sibling, right);
        propagate(file, path, sibling);
    }
    return true;
}
