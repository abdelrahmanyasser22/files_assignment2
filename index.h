#pragma once
#include <array>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

constexpr int FREE = -1, LEAF = 0, INTERNAL = 1;
constexpr int ROOT = 1, CAPACITY = 5;
using Node =array<int,11>;
static_assert(sizeof(int) == 4, "This index requires 4-byte integers");

void CreateIndexFileFile(string filename, int numberOfRecords);
void DisplayIndexFileContent(string filename);
int SearchARecord(string filename, int RecordID);
int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset); // Person 2

// Use a binary stream opened for both input and output for modifications.
Node emptyNode(int type);
Node readNode(istream& file, int index);
void writeNode(fstream& file, int index, const Node& node);
int allocateNode(fstream& file, int type = LEAF);

// Person 3 replaces the sample implementation. Include the leaf in the path.
// For a key above all maxima, descend into the last child for insertion.
int findLeaf(istream& file, int key,vector<int>& path);
