#pragma once

#include "index.h"

// A split adds a new right sibling. Otherwise only the maximum keys change.
void updateParents(std::fstream& file, const std::vector<int>& path, int rightSiblingIndex = -1);
bool splitLeafAndUpdate(std::fstream& file, const std::vector<int>& path,
                        const Node& left, const Node& right);
