#include "TreeOperations.h"
#include <iostream>
#include <stdexcept>
#include <cstdio>
using namespace std;

static void verify(bool condition, int line) {

    if (!condition)
        throw runtime_error("Failed at line " + to_string(line));
}
#define check(...) verify((__VA_ARGS__), __LINE__)

// Exercise the public insertion function, including the node index it returns.
static void testInsertion(const string& name) {
    const int keys[] = {3, 7, 10, 24, 14, 19, 30, 15, 1, 5, 2,
                        8, 9, 6, 4, 11, 12, 13, 17, 18, 16, 0};
    const int offsets[] = {12, 24, 48, 60, 72, 84, 96, 108, 120, 132, 144,
                           156, 168, 180, 192, 204, 216, 228, 240, 252, 264, 276};
    const int leaves[] = {1, 1, 1, 1, 1, 3, 3, 3, 2, 2, 2,
                          4, 4, 4, 2, 3, 3, 3, 5, 5, 5, 2};

    for (int size : {9, 10}) {
        CreateIndexFileFile(name, size);
        for (int i = 0; i < 21; ++i) {
            check(InsertNewRecordAtIndex(name, keys[i], offsets[i]) == leaves[i]);
            if (keys[i] == 6) {
                ifstream file(name, ios::binary);
                check(readNode(file, 0)[1] == 5);
                check(readNode(file, 2) == Node{0, 1, 120, 2, 144, 3, 12, 5, 132, -1, -1});
                check(readNode(file, 4) == Node{0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48});
            }
        }
        vector<Node> before;
        {
            ifstream file(name, ios::binary);
            for (int j = 0; j < size; ++j) before.push_back(readNode(file, j));
        }
        int result = InsertNewRecordAtIndex(name, keys[21], offsets[21]);
        ifstream file(name, ios::binary);
        if (size == 9) {
            check(result == -1);
            for (int j = 0; j < size; ++j) check(readNode(file, j) == before[j]);
            check(SearchARecord(name, 0) == -1);
        } else {
            check(result == leaves[21]);
            check(readNode(file, 0)[1] == -1);
            check(readNode(file, 1) == Node{1, 10, 8, 30, 9, -1, -1, -1, -1, -1, -1});
            check(SearchARecord(name, 0) == 276);
        }
        for (int j = 0; j < 21; ++j) check(SearchARecord(name, keys[j]) == offsets[j]);
    }

    // No free nodes remain, but the right sibling can take the largest key.
    CreateIndexFileFile(name, 4);
    for (int k : {10, 20, 30, 40, 50, 60, 5, 15})
        check(InsertNewRecordAtIndex(name, k, k * 2) != -1);
    check(InsertNewRecordAtIndex(name, 25, 50) == 2);
    check(SearchARecord(name, 30) == 60);
    check(SearchARecord(name, 25) == 50);
    check(InsertNewRecordAtIndex(name, 25, 99) == -1);
    check(SearchARecord(name, 25) == 50);
    cout << "Person 2 insertion and search passed.\n";
}

int main() try {
    const string name = "TreeOperations_scratch.bin";
    testInsertion(name);
    vector<int> path;

    for (int size : {9, 10}) {
        CreateIndexFileFile(name, size);
        fstream file(name, ios::binary | ios::in | ios::out);

        // ==========================================
        // TEST 1: Empty Tree
        // ==========================================
        check(findLeaf(file, 19, path) == -1);

        // ==========================================
        // TEST 2: Root as a Leaf - Page 1
        // ==========================================
        check(allocateNode(file) == ROOT);
        writeNode(file, ROOT, {0, 3, 12, 7, 24, 10, 48, 14, 72, 24, 60});
        check(findLeaf(file, 19, path) == 1);
        check(path == vector<int>{1});

        // ==========================================
        // TEST 3: First Root Split - Page 2
        // ==========================================
        check(splitLeafAndUpdate(file, path, {0, 3, 12, 7, 24, 10, 48, -1, -1, -1, -1},
            {0, 14, 72, 19, 84, 24, 60, -1, -1, -1, -1}));
        check(readNode(file, 1) == Node{1, 10, 2, 24, 3, -1, -1, -1, -1, -1, -1});
        check(readNode(file, 2) == Node{0, 3, 12, 7, 24, 10, 48, -1, -1, -1, -1});
        check(readNode(file, 3) == Node{0, 14, 72, 19, 84, 24, 60, -1, -1, -1, -1});
        check(readNode(file, 0)[1] == 4);

        // ==========================================
        // TEST 4: Tree Traversal
        // ==========================================
        check(findLeaf(file, 10, path) == 2);
        check(path == vector<int>{1, 2});
        check(findLeaf(file, 19, path) == 3 && path == vector<int>{1, 3});
        check(findLeaf(file, 30, path) == 3);

        // ==========================================
        // TEST 5: Parent Maximum Update - Page 3
        // ==========================================
        writeNode(file, 3, {0, 14, 72, 15, 108, 19, 84, 24, 60, 30, 96});
        updateParents(file, path);
        check(readNode(file, 1)[3] == 30);

        // ==========================================
        // TEST 6: Non-Root Leaf Split - Page 3
        // ==========================================

        writeNode(file, 2, {0, 1, 120, 3, 12, 5, 132, 7, 24, 10, 48});
        check(findLeaf(file, 2, path) == 2);
        check(splitLeafAndUpdate(file, path,
            {0, 1, 120, 2, 144, 3, 12, -1, -1, -1, -1},
            {0, 5, 132, 7, 24, 10, 48, -1, -1, -1, -1}));
        check(readNode(file, 1) == Node{1, 3, 2, 10, 4, 30, 3, -1, -1, -1, -1});
        check(readNode(file, 0)[1] == 5);

        // ==========================================
        // TEST 7: Redistribution - Pages 4 and 5
        // ==========================================
        writeNode(file, 4, {0, 5, 132, 7, 24, 8, 156, 9, 168, 10, 48});
        check(findLeaf(file, 6, path) == 4);
        writeNode(file, 2, {0, 1, 120, 2, 144, 3, 12, 5, 132, -1, -1});
        writeNode(file, 4, {0, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48});
        updateParents(file, path);
        check(readNode(file, 1)[1] == 5 && readNode(file, 0)[1] == 5);

        // ==========================================
        // TEST 8: Leaf Split after inserting 11
        // Page 6
        // ==========================================
        writeNode(file, 2, {0, 1, 120, 2, 144, 3, 12, 4, 192, 5, 132});
        check(findLeaf(file, 11, path) == 3);
        check(splitLeafAndUpdate(file, path,
            {0, 11, 204, 14, 72, 15, 108, -1, -1, -1, -1},
            {0, 19, 84, 24, 60, 30, 96, -1, -1, -1, -1}
        ));

        // ==========================================
        // TEST 9: Full Root - Pages 7 and 8
        // ==========================================
        writeNode(file, 3, {0, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108});
        writeNode(file, 5, {0, 17, 240, 18, 252, 19, 84, 24, 60, 30, 96});
        check(findLeaf(file, 16, path) == 5);
        check(splitLeafAndUpdate(file, path,
            {0, 16, 264, 17, 240, 18, 252, -1, -1, -1, -1},
            {0, 19, 84, 24, 60, 30, 96, -1, -1, -1, -1}
        ));
        check(readNode(file, 1) ==
            Node{1, 5, 2, 10, 4, 15, 3, 18, 5, 30, 6});

        // ==========================================
        // TEST 10: Insufficient Space
        // ==========================================
        check(findLeaf(file, 0, path) == 2);
        vector<Node> before;
        for (int i = 0; i < size; ++i) {
            before.push_back(readNode(file, i));
        }
        bool success = splitLeafAndUpdate(file, path,
            {0, 0, 276, 1, 120, 2, 144, -1, -1, -1, -1},
            {0, 3, 12, 4, 192, 5, 132, -1, -1, -1, -1}
        );
        if (size == 9) {
            check(!success);
            for (int i = 0; i < size; ++i) {
                check(before[i] == readNode(file, i));
            }
            cout << "Insufficient space left every row unchanged.\n";
            continue;
        }

        // ==========================================
        // TEST 11: Internal Root Split - Page 9
        // ==========================================
        check(success && readNode(file, 0)[1] == -1);
        check(readNode(file, 1) == Node{1, 10, 8, 30, 9, -1, -1, -1, -1, -1, -1});
        check(readNode(file, 8) == Node{1, 2, 2, 5, 7, 10, 4, -1, -1, -1, -1});
        check(readNode(file, 9) == Node{1, 15, 3, 18, 5, 30, 6, -1, -1, -1, -1});

        // ==========================================
        // TEST 12: Multi-Level Traversal
        // ==========================================
        check(findLeaf(file, 19, path) == 6 && path == vector<int>{1, 9, 6});
        check(findLeaf(file, 4, path) == 7 && path == vector<int>{1, 8, 7});
        check(findLeaf(file, 35, path) == 6);

        // ==========================================
        // TEST 13: Multi-Level Maximum Propagation
        // ==========================================
        writeNode(file, 6, {0, 19, 84, 24, 60, 30, 96, 35, 288, -1, -1});
        updateParents(file, path);
        check(readNode(file, 9)[5] == 35 && readNode(file, 1)[3] == 35);
        file.close();

        // ==========================================
        // TEST 14: Integration with Person 1's Search
        // ==========================================
        check(SearchARecord(name, 19) == 84);
        check(SearchARecord(name, 20) == -1);
        check(SearchARecord(name, 0) == 276);
        check(SearchARecord(name, 35) == 288);
        check(SearchARecord(name, 30) == 96);
        cout << "PDF checkpoints, propagation and reopened search passed.\n";
    }

    // ==========================================
    // TEST 15: Cascading Internal Splits
    // ==========================================
    CreateIndexFileFile(name, 60);
    fstream file(name, ios::binary | ios::in | ios::out);
    check(allocateNode(file) == 1);
    for (int i = 0; i < 30; ++i) {
        int k = 3 * i;
        int leafIndex = findLeaf(file, k, path);
        writeNode(file, leafIndex,
            {0, k, k, k+1, k+1, k+2, k+2,
             k+3, k+3, k+4, k+4});
        check(splitLeafAndUpdate(file, path, {0, k, k, k+1, k+1, k+2, k+2, -1, -1, -1, -1},
            {0, k+3, k+3, k+4, k+4, k+5, k+5, -1, -1, -1, -1}));
    }

    file.close();
    for (int k = 0; k < 93; ++k) {

        check(SearchARecord(name, k) == k);
    }
    remove(name.c_str());
    cout << "Cascading internal splits passed.\n";
    cout << "ALL TESTS PASSED\n";
    return 0;
}

catch (const exception& e) {
    cerr << e.what() << endl;
    return 1;
}