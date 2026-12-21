#include "Index.h"
#include <iostream>
#include <stdexcept>
using namespace std;
const int ROW_BYTES = 11 * sizeof(int);
static int nodeCount(istream& file)
{
    file.seekg(0, ios::end);

    int bytes = file.tellg();

    if (bytes <= 0 || bytes % ROW_BYTES != 0)
    {
        throw runtime_error("Invalid index file size");
    }

    return bytes / ROW_BYTES;
}

static void checkIndex(istream& file, int index)
{
    if (index < 0 || index >= nodeCount(file))
    {
        throw out_of_range("Node outside index file");
    }
}

static void writeRow(ostream& file, const Node& node)
{
    file.write((const char*)node.data(), ROW_BYTES);

    if (!file)
    {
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
    file.seekg(index * ROW_BYTES,ios::beg);
    file.read(reinterpret_cast<char*>(node.data()), ROW_BYTES);
    if (!file) throw runtime_error("Cannot read index row");
    return node;
}

void writeNode(fstream& file, int index, const Node& node) {
    checkIndex(file, index);
    file.seekp(index * ROW_BYTES,ios::beg);
    writeRow(file, node);
    file.flush();
    if (!file) throw runtime_error("Cannot flush index");
}

void CreateIndexFileFile(string filename, int numberOfRecords) {
    if (numberOfRecords < 1) throw invalid_argument("Node 0 is required");
    std::ofstream file(filename,ios::binary | ios::trunc);
    if (!file) throw runtime_error("Cannot create index");
    Node row = emptyNode(FREE);
    for (int i = 0; i < numberOfRecords; ++i) {
        row[1] = (i + 1 < numberOfRecords) ? i + 1 : -1;
        writeRow(file, row);
    }
    file.close();
    if (!file) throw runtime_error("Cannot finish index");
}

int allocateNode(fstream& file, int type) {
    if (type != LEAF && type != INTERNAL)
        throw invalid_argument("Invalid node type");
    Node header = readNode(file, 0);
    int index = header[1];
    if (index == -1) return -1;
    Node current = readNode(file, index);
    if (index == 0 || current[0] != FREE)
        throw std::runtime_error("Invalid free list");
    header[1] = current[1];
    writeNode(file, index, emptyNode(type));
    writeNode(file, 0, header);
    return index;
}

void DisplayIndexFileContent(string filename) {
    ifstream file(filename, ios::binary);
    if (!file) throw runtime_error("Cannot open index");
    const auto count = nodeCount(file);
    for (int i = 0; i < count; ++i) {
        Node row = readNode(file, i);
        cout << row[0];
        for (int j = 1; j <= 2 * CAPACITY; ++j)
            cout << ' ' << row[j];
        cout << '\n';
    }
}

int SearchARecord(string filename, int RecordID) {
    if (RecordID == -1) return -1;
    ifstream file(filename, ios::binary);
    if (!file) throw std::runtime_error("Cannot open index");
    if (nodeCount(file) <= ROOT || readNode(file, ROOT)[0] == FREE) return -1;

    vector<int> path;
    int index = findLeaf(file, RecordID, path);
    if (index < ROOT) return -1;
    Node leaf = readNode(file, index);
    if (leaf[0] != LEAF) throw runtime_error("Expected a leaf");
    for (int j = 1; j <= 2 * CAPACITY; j += 2) {
        if (leaf[j] == -1 || leaf[j] > RecordID) break;
        if (leaf[j] == RecordID) return leaf[j + 1];
    }
    return -1;
}