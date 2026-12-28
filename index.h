#pragma once

#include <array>
#include <fstream>
#include <string>
#include <vector>

const int FREE = -1;
const int LEAF = 0;
const int INTERNAL = 1;
const int ROOT = 1;
const int CAPACITY = 5;

// A node stores its type followed by five (key, reference) pairs.
const int NODE_SIZE = 1 + 2 * CAPACITY;
using Node = std::array<int, NODE_SIZE>;
static_assert(sizeof(int) == 4, "This index requires 4-byte integers");

void CreateIndexFileFile(std::string filename, int numberOfRecords);
void DisplayIndexFileContent(std::string filename);
int SearchARecord(std::string filename, int recordId);
int InsertNewRecordAtIndex(std::string filename, int key, int byteOffset);

Node emptyNode(int type);
Node readNode(std::istream& file, int nodeIndex);
void writeNode(std::fstream& file, int nodeIndex, const Node& node);
int allocateNode(std::fstream& file, int type = LEAF);

// The path includes the root and the destination leaf.
int findLeaf(std::istream& file, int key, std::vector<int>& path);
