#include "TreeOperations.h"
#include <iostream>
#include <stdexcept>
#include <utility>

using namespace std;

constexpr int ROW_BYTES = 11 * sizeof(int);

static int nodeCount(istream& file) {
    file.seekg(0, ios::end);

    int bytes = file.tellg();

    if (bytes <= 0 || bytes % ROW_BYTES != 0) {
        throw runtime_error("Invalid index file size");
    }

    return bytes / ROW_BYTES;
}

static void checkIndex(istream& file, int index) {
    if (index < 0 || index >= nodeCount(file)) {
        throw out_of_range("Node outside index file");
    }
}

static void writeRow(ostream& file, const Node& node) {
    file.write(reinterpret_cast<const char*>(node.data()), ROW_BYTES);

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

Node readNode(istream& file, int index) {
    checkIndex(file, index);
    Node node;
    file.seekg(index * ROW_BYTES, ios::beg);
    file.read(reinterpret_cast<char*>(node.data()), ROW_BYTES);
    if (!file) {
        throw runtime_error("Cannot read index row");
    }
    return node;
}

void writeNode(fstream& file, int index, const Node& node) {
    checkIndex(file, index);
    file.seekp(index * ROW_BYTES, ios::beg);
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
    int index = header[1];
    if (index == -1) {
        return -1;
    }
    Node current = readNode(file, index);
    if (index == 0 || current[0] != FREE) {
        throw runtime_error("Invalid free list");
    }
    header[1] = current[1];
    writeNode(file, index, emptyNode(type));
    writeNode(file, 0, header);
    return index;
}

using Record = pair<int, int>;
using Records = vector<Record>;

static Records leafRecords(const Node& leaf) {
    if (leaf[0] != LEAF) {
        throw runtime_error("Expected a leaf");
    }
    Records records;
    for (int i = 1; i <= 2 * CAPACITY && leaf[i] != -1; i += 2) {
        records.emplace_back(leaf[i], leaf[i + 1]);
    }
    return records;
}

static Node makeLeaf(const Records& records, int first, int end) {
    if (end - first > CAPACITY) {
        throw runtime_error("Leaf overflow");
    }
    Node leaf = emptyNode(LEAF);
    int slot = 1;
    for (int i = first; i < end; ++i) {
        leaf[slot++] = records[i].first;
        leaf[slot++] = records[i].second;
    }
    return leaf;
}

static bool redistribute(fstream& file, const vector<int>& path, Records& records) {
    // A root leaf has no siblings.
    if (path.size() < 2) {
        return false;
    }
    Node parent = readNode(file, path[path.size() - 2]);
    int slot = 2;
    while (slot <= 2 * CAPACITY && parent[slot] != path.back()) {
        slot += 2;
    }
    if (slot > 2 * CAPACITY) {
        throw runtime_error("Leaf missing from parent");
    }

    // Check the left sibling first, then the right sibling in the same parent.
    for (int side : {-2, 2}) {
        int adjacent = slot + side;
        if (adjacent < 2 || adjacent > 2 * CAPACITY || parent[adjacent] == -1) {
            continue;
        }
        int siblingIndex = parent[adjacent];
        Records sibling = leafRecords(readNode(file, siblingIndex));
        if (sibling.size() == CAPACITY) {
            continue;
        }

        if (side < 0) {
            sibling.push_back(records.front());
            records.erase(records.begin());
        } else {
            sibling.insert(sibling.begin(), records.back());
            records.pop_back();
        }
        writeNode(file, siblingIndex, makeLeaf(sibling, 0, int(sibling.size())));
        writeNode(file, path.back(), makeLeaf(records, 0, CAPACITY));
        updateParents(file, path);
        return true;
    }
    return false;
}

int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset) {
    if (Key == -1 || ByteOffset == -1) {
        return -1;
    }
    fstream file(filename, ios::binary | ios::in | ios::out);
    if (!file) {
        throw runtime_error("Cannot open index");
    }
    if (nodeCount(file) <= ROOT) {
        return -1;
    }
    if (readNode(file, ROOT)[0] == FREE && allocateNode(file) != ROOT) {
        return -1;
    }

    vector<int> path;
    int index = findLeaf(file, Key, path);
    if (index < ROOT) {
        throw runtime_error("Missing leaf");
    }
    Records records = leafRecords(readNode(file, index));
    auto pos = records.begin();
    while (pos != records.end() && pos->first < Key) {
        ++pos;
    }
    if (pos != records.end() && pos->first == Key) {
        return -1;
    }
    records.emplace(pos, Key, ByteOffset);

    int count = int(records.size());
    if (count <= CAPACITY) {
        writeNode(file, index, makeLeaf(records, 0, count));
        updateParents(file, path);
        return index;
    }

    if (!redistribute(file, path, records)) {
        // Keep both halves in memory until the full split chain fits.
        Node left = makeLeaf(records, 0, count / 2);
        Node right = makeLeaf(records, count / 2, count);
        if (!splitLeafAndUpdate(file, path, left, right)) {
            return -1;
        }
    }
    // The inserted key may have moved to a sibling or a new child.
    return findLeaf(file, Key, path);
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
        for (int j = 1; j <= 2 * CAPACITY; ++j) {
            cout << ' ' << row[j];
        }
        cout << '\n';
    }
}

int SearchARecord(string filename, int RecordID) {
    if (RecordID == -1) {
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
    int index = findLeaf(file, RecordID, path);
    if (index < ROOT) {
        return -1;
    }
    Node leaf = readNode(file, index);
    if (leaf[0] != LEAF) {
        throw runtime_error("Expected a leaf");
    }
    for (int j = 1; j <= 2 * CAPACITY; j += 2) {
        if (leaf[j] == -1 || leaf[j] > RecordID) {
            break;
        }
        if (leaf[j] == RecordID) {
            return leaf[j + 1];
        }
    }
    return -1;
}
