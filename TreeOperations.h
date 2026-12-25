#pragma once
#include "index.h"

void updateParents(
    fstream& file,
    const vector<int>& path
);

bool splitLeafAndUpdate(
    fstream& file,
    const vector<int>& path,
    const Node& left,
    const Node& right
);