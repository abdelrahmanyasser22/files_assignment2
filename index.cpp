#include "TreeOperations.h"
#include <iostream>
#include <stdexcept>

using namespace std;

const int NODE_BYTES = NODE_SIZE * sizeof(int);

static int nodeCount(istream& file) {
    file.seekg(0, ios::end);
    int bytes = file.tellg();

    if (bytes <= 0 || bytes % NODE_BYTES != 0) {
        throw runtime_error("Invalid index file size");
    }

    return bytes / NODE_BYTES;
}

static void checkIndex(istream& file, int nodeIndex) {
    if (nodeIndex < 0 || nodeIndex >= nodeCount(file)) {
        throw out_of_range("Node outside index file");
    }
}

static void writeRow(ostream& file, const Node& node) {
    file.write(reinterpret_cast<const char*>(node.data()), NODE_BYTES);

    if (!file) {
        throw runtime_error("Cannot write index row");
    }
}

Node emptyNode(int type) {
    Node node;
    node.fill(-1);
    node[0] = type;
    return node;
}

Node readNode(istream& file, int nodeIndex) {
    checkIndex(file, nodeIndex);
    Node node;
    file.seekg(nodeIndex * NODE_BYTES, ios::beg);
    file.read(reinterpret_cast<char*>(node.data()), NODE_BYTES);
    if (!file) {
        throw runtime_error("Cannot read index row");
    }
    return node;
}

void writeNode(fstream& file, int nodeIndex, const Node& node) {
    checkIndex(file, nodeIndex);
    file.seekp(nodeIndex * NODE_BYTES, ios::beg);
    writeRow(file, node);
    file.flush();
    if (!file) {
        throw runtime_error("Cannot flush index");
    }
}

void CreateIndexFileFile(string filename, int numberOfRecords) {
    if (numberOfRecords < 1) {
        throw invalid_argument("Node 0 is required");
    }
    ofstream file(filename, ios::binary | ios::trunc);
    if (!file) {
        throw runtime_error("Cannot create index");
    }
    Node row = emptyNode(FREE);
    for (int i = 0; i < numberOfRecords; ++i) {
        row[1] = (i + 1 < numberOfRecords) ? i + 1 : -1;
        writeRow(file, row);
    }
    file.close();
    if (!file) {
        throw runtime_error("Cannot finish index");
    }
}

int allocateNode(fstream& file, int type) {
    if (type != LEAF && type != INTERNAL) {
        throw invalid_argument("Invalid node type");
    }
    Node header = readNode(file, 0);
    int nodeIndex = header[1];
    if (nodeIndex == -1) {
        return -1;
    }
    Node freeNode = readNode(file, nodeIndex);
    if (nodeIndex == 0 || freeNode[0] != FREE) {
        throw runtime_error("Invalid free list");
    }
    header[1] = freeNode[1];
    writeNode(file, nodeIndex, emptyNode(type));
    writeNode(file, 0, header);
    return nodeIndex;
}

// A leaf points to records in the data file.
struct Record {
    int key;
    int byteOffset;
};

static vector<Record> leafRecords(const Node& leaf) {
    if (leaf[0] != LEAF) {
        throw runtime_error("Expected a leaf");
    }

    vector<Record> records;
    for (int i = 1; i < NODE_SIZE && leaf[i] != -1; i += 2) {
        records.push_back({leaf[i], leaf[i + 1]});
    }
    return records;
}

static Node makeLeaf(const vector<Record>& records, int start, int end) {
    if (end - start > CAPACITY) {
        throw runtime_error("Leaf overflow");
    }

    Node leaf = emptyNode(LEAF);
    int slot = 1;
    for (int i = start; i < end; ++i) {
        leaf[slot] = records[i].key;
        leaf[slot + 1] = records[i].byteOffset;
        slot += 2;
    }
    return leaf;
}

static bool redistribute(fstream& file, const vector<int>& path, vector<Record>& records) {
    if (path.size() < 2) {
        return false;  // The root has no siblings.
    }

    int leafIndex = path.back();
    int parentIndex = path[path.size() - 2];
    Node parent = readNode(file, parentIndex);

    // Child indices are in slots 2, 4, 6, 8 and 10.
    int childSlot = 2;
    while (childSlot < NODE_SIZE && parent[childSlot] != leafIndex) {
        childSlot += 2;
    }
    if (childSlot >= NODE_SIZE) {
        throw runtime_error("Leaf missing from parent");
    }

    // Try the left sibling first, then the right one.
    for (int siblingSlot : {childSlot - 2, childSlot + 2}) {
        if (siblingSlot < 2 || siblingSlot >= NODE_SIZE) {
            continue;
        }
        int siblingIndex = parent[siblingSlot];
        if (siblingIndex == -1) {
            continue;
        }

        Node sibling = readNode(file, siblingIndex);
        vector<Record> siblingRecords = leafRecords(sibling);
        if (siblingRecords.size() == CAPACITY) {
            continue;
        }

        if (siblingSlot < childSlot) {
            siblingRecords.push_back(records.front());
            records.erase(records.begin());
        } else {
            siblingRecords.insert(siblingRecords.begin(), records.back());
            records.pop_back();
        }

        Node updatedSibling = makeLeaf(siblingRecords, 0, siblingRecords.size());
        Node updatedLeaf = makeLeaf(records, 0, records.size());
        writeNode(file, siblingIndex, updatedSibling);
        writeNode(file, leafIndex, updatedLeaf);
        updateParents(file, path);
        return true;
    }
    return false;
}

int InsertNewRecordAtIndex(string filename, int key, int byteOffset) {
    if (key == -1 || byteOffset == -1) {
        return -1;
    }

    fstream file(filename, ios::binary | ios::in | ios::out);
    if (!file) {
        throw runtime_error("Cannot open index");
    }
    if (nodeCount(file) <= ROOT) {
        return -1;
    }

    // The first insertion turns node 1 into a leaf.
    Node root = readNode(file, ROOT);
    if (root[0] == FREE) {
        int rootIndex = allocateNode(file);
        if (rootIndex != ROOT) {
            return -1;
        }
    }

    vector<int> path;
    int leafIndex = findLeaf(file, key, path);
    if (leafIndex < ROOT) {
        throw runtime_error("Missing leaf");
    }
    Node leaf = readNode(file, leafIndex);
    vector<Record> records = leafRecords(leaf);

    // Keep the keys sorted and reject duplicates.
    int position = 0;
    int count = records.size();
    while (position < count && records[position].key < key) {
        ++position;
    }
    if (position < count && records[position].key == key) {
        return -1;
    }

    Record newRecord = {key, byteOffset};
    records.insert(records.begin() + position, newRecord);
    ++count;

    if (count <= CAPACITY) {
        Node updatedLeaf = makeLeaf(records, 0, count);
        writeNode(file, leafIndex, updatedLeaf);
        updateParents(file, path);
        return leafIndex;
    }

    // Split only if neither sibling has room.
    if (!redistribute(file, path, records)) {
        int middle = count / 2;
        Node left = makeLeaf(records, 0, middle);
        Node right = makeLeaf(records, middle, count);
        if (!splitLeafAndUpdate(file, path, left, right)) {
            return -1;
        }
    }

    // The new record may have moved to another leaf.
    return findLeaf(file, key, path);
}

void DisplayIndexFileContent(string filename) {
    ifstream file(filename, ios::binary);
    if (!file) {
        throw runtime_error("Cannot open index");
    }
    const int count = nodeCount(file);
    for (int i = 0; i < count; ++i) {
        Node row = readNode(file, i);
        cout << row[0];
        for (int j = 1; j < NODE_SIZE; ++j) {
            cout << ' ' << row[j];
        }
        cout << '\n';
    }
}

int SearchARecord(string filename, int recordId) {
    if (recordId == -1) {
        return -1;
    }
    ifstream file(filename, ios::binary);
    if (!file) {
        throw runtime_error("Cannot open index");
    }
    if (nodeCount(file) <= ROOT || readNode(file, ROOT)[0] == FREE) {
        return -1;
    }

    vector<int> path;
    int leafIndex = findLeaf(file, recordId, path);
    if (leafIndex < ROOT) {
        return -1;
    }
    Node leaf = readNode(file, leafIndex);
    if (leaf[0] != LEAF) {
        throw runtime_error("Expected a leaf");
    }
    for (int j = 1; j < NODE_SIZE; j += 2) {
        if (leaf[j] == -1 || leaf[j] > recordId) {
            break;
        }
        if (leaf[j] == recordId) {
            return leaf[j + 1];
        }
    }
    return -1;
}
