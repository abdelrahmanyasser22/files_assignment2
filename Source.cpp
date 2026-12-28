#include "TreeOperations.h"
#include <algorithm>
#include <stdexcept>

using namespace std;

// Each internal entry points to a child in the index file.
struct Child {
    int maxKey;
    int nodeIndex;
};

int findLeaf(istream& file, int key, vector<int>& path) {
    path.clear();
    int nodeIndex = ROOT;

    while (true) {
        if (find(path.begin(), path.end(), nodeIndex) != path.end()) {
            throw runtime_error("Cycle in index");
        }

        Node node = readNode(file, nodeIndex);
        if (node[0] == FREE) {
            return -1;
        }
        path.push_back(nodeIndex);
        if (node[0] == LEAF) {
            return nodeIndex;
        }
        if (node[0] != INTERNAL) {
            throw runtime_error("Invalid node type");
        }

        // Choose the first child whose maximum covers the key, or the last child.
        int childIndex = -1;
        for (int i = 1; i < NODE_SIZE && node[i] != -1; i += 2) {
            childIndex = node[i + 1];
            if (key <= node[i]) {
                break;
            }
        }
        if (childIndex < ROOT) {
            throw runtime_error("Missing child");
        }
        nodeIndex = childIndex;
    }
}

static int getMaxKey(const Node& node) {
    for (int i = NODE_SIZE - 2; i >= 1; i -= 2) {
        if (node[i] != -1) {
            return node[i];
        }
    }
    throw runtime_error("Empty child has no maximum");
}

static Node makeInternal(const vector<Child>& children, int start, int end) {
    if (end - start > CAPACITY) {
        throw runtime_error("Internal overflow");
    }

    Node node = emptyNode(INTERNAL);
    int slot = 1;
    for (int i = start; i < end; ++i) {
        node[slot] = children[i].maxKey;
        node[slot + 1] = children[i].nodeIndex;
        slot += 2;
    }
    return node;
}

static bool hasSplitSpace(istream& file, const vector<int>& path) {
    // Count the nodes needed before changing the file.
    int nodesNeeded = 0;
    int leafLevel = path.size() - 1;
    for (int level = leafLevel; level >= 0; --level) {
        if (level == 0) {
            nodesNeeded += 2;  // The root stays at index 1 and needs two children.
            break;
        }

        ++nodesNeeded;  // One new sibling for this split.
        Node parent = readNode(file, path[level - 1]);
        if (parent[NODE_SIZE - 2] == -1) {
            break;  // The parent has room for the new sibling.
        }
    }

    Node header = readNode(file, 0);
    int freeIndex = header[1];
    vector<int> visited;
    for (int i = 0; i < nodesNeeded; ++i) {
        if (freeIndex == -1) {
            return false;
        }
        if (freeIndex < ROOT || find(visited.begin(), visited.end(), freeIndex) != visited.end()) {
            throw runtime_error("Invalid free list");
        }
        visited.push_back(freeIndex);
        Node freeNode = readNode(file, freeIndex);
        if (freeNode[0] != FREE) {
            throw runtime_error("Expected free node");
        }
        freeIndex = freeNode[1];
    }
    return true;
}

static void growRoot(fstream& file, const Node& left, const Node& right) {
    int leftIndex = allocateNode(file, left[0]);
    int rightIndex = allocateNode(file, right[0]);
    writeNode(file, leftIndex, left);
    writeNode(file, rightIndex, right);

    vector<Child> children;
    children.push_back({getMaxKey(left), leftIndex});
    children.push_back({getMaxKey(right), rightIndex});
    Node newRoot = makeInternal(children, 0, 2);
    writeNode(file, ROOT, newRoot);
}

void updateParents(fstream& file, const vector<int>& path, int rightSiblingIndex) {
    if (path.empty() || path.front() != ROOT) {
        throw invalid_argument("Missing path");
    }

    // Start at the leaf's parent and work up to the root.
    int leafLevel = path.size() - 1;
    for (int level = leafLevel - 1; level >= 0; --level) {
        int parentIndex = path[level];
        int changedChildIndex = path[level + 1];
        Node parent = readNode(file, parentIndex);
        vector<Child> children;

        // Redistribution can change the maximum of a neighboring child too.
        for (int i = 1; i < NODE_SIZE && parent[i] != -1; i += 2) {
            int childIndex = parent[i + 1];
            Node child = readNode(file, childIndex);
            children.push_back({getMaxKey(child), childIndex});

            if (childIndex == changedChildIndex && rightSiblingIndex != -1) {
                Node sibling = readNode(file, rightSiblingIndex);
                children.push_back({getMaxKey(sibling), rightSiblingIndex});
            }
        }

        int count = children.size();
        if (count <= CAPACITY) {
            Node updatedParent = makeInternal(children, 0, count);
            if (updatedParent != parent) {
                writeNode(file, parentIndex, updatedParent);
            }

            // The next level only stores this parent's maximum.
            if (getMaxKey(updatedParent) == getMaxKey(parent)) {
                return;
            }
            rightSiblingIndex = -1;
        } else {
            int middle = count / 2;
            Node left = makeInternal(children, 0, middle);
            Node right = makeInternal(children, middle, count);

            if (parentIndex == ROOT) {
                growRoot(file, left, right);
                return;
            }

            rightSiblingIndex = allocateNode(file, INTERNAL);
            writeNode(file, parentIndex, left);
            writeNode(file, rightSiblingIndex, right);
        }
    }
}

bool splitLeafAndUpdate(fstream& file, const vector<int>& path,
                        const Node& left, const Node& right) {
    if (path.empty() || path.front() != ROOT) {
        throw invalid_argument("Check path and sorted leaf halves");
    }
    if (left[0] != LEAF || right[0] != LEAF || right[1] == -1 || getMaxKey(left) >= right[1]) {
        throw invalid_argument("Check path and sorted leaf halves");
    }
    if (!hasSplitSpace(file, path)) {
        return false;
    }

    int leafIndex = path.back();
    if (leafIndex == ROOT) {
        growRoot(file, left, right);
    } else {
        int rightSiblingIndex = allocateNode(file, LEAF);
        writeNode(file, leafIndex, left);
        writeNode(file, rightSiblingIndex, right);
        updateParents(file, path, rightSiblingIndex);
    }
    return true;
}
