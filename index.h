#pragma once

#include <array>
#include <fstream>
#include <string>
#include <vector>

constexpr int FREE = -1, LEAF = 0, INTERNAL = 1;
constexpr int ROOT = 1, CAPACITY = 5;
using Node = std::array<int, 11>;
static_assert(sizeof(int) == 4, "This index requires 4-byte integers");

void CreateIndexFileFile(std::string filename, int numberOfRecords);
void DisplayIndexFileContent(std::string filename);
int SearchARecord(std::string filename, int RecordID);
int InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset);

// Open the file in binary mode for both reading and writing when modifying nodes.
Node emptyNode(int type);
Node readNode(std::istream& file, int index);
void writeNode(std::fstream& file, int index, const Node& node);
int allocateNode(std::fstream& file, int type = LEAF);

// The path includes the root and the destination leaf.
int findLeaf(std::istream& file, int key, std::vector<int>& path);
