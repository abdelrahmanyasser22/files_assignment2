#pragma once

#include "index.h"

void updateParents(std::fstream& file, const std::vector<int>& path);
bool splitLeafAndUpdate(std::fstream& file, const std::vector<int>& path,
                        const Node& left, const Node& right);
