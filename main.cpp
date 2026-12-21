#include "Index.h"
#include <iostream>
#include <stdexcept>
using namespace std;

void check(bool result) {
    if (!result) throw std::runtime_error("Test failed");
}

int main() {
    const string name = "person1_demo.bin";
    CreateIndexFileFile(name, 10);
    cout << "Initial file\n";
    DisplayIndexFileContent(name);
    check(SearchARecord(name, 19) == -1);
    {
        fstream file(name,ios::binary | ios::in | ios::out);
        for (int i = 0; i < 10; ++i) {
            Node expected = emptyNode(FREE);
            expected[1] = i == 9 ? -1 : i + 1;
            check(readNode(file, i) == expected);
        }
        check(allocateNode(file) == 1);
        writeNode(file, 1, { 0,3,12,7,24,10,48,14,72,24,60 });
    }
    check(SearchARecord(name, 14) == 72);
    check(SearchARecord(name, 19) == -1);
    {
        fstream file(name, ios::binary | ios::in | ios::out);
        check(allocateNode(file) == 2);
        check(allocateNode(file) == 3);
        check(readNode(file, 0)[1] == 4);
        writeNode(file, 1, { 1,10,2,24,3,-1,-1,-1,-1,-1,-1 });
        writeNode(file, 2, { 0,3,12,7,24,10,48,-1,-1,-1,-1 });
        writeNode(file, 3, { 0,14,72,19,84,24,60,-1,-1,-1,-1 });
    }
    cout << "\nPage 2 example\n";
    DisplayIndexFileContent(name);
    check(SearchARecord(name, 10) == 48);
    check(SearchARecord(name, 19) == 84);
    check(SearchARecord(name, 20) == -1);
    check(SearchARecord(name, 31) == -1);
    cout << "19 -> " << SearchARecord(name, 19)
        << "\n20 -> " << SearchARecord(name, 20) << '\n';
    {
        fstream file(name,ios::binary | ios::in | ios::out);
        for (int i = 4; i <= 9; ++i)
            check(allocateNode(file, i >= 8 ? INTERNAL : LEAF) == i);
        check(allocateNode(file) == -1 && readNode(file, 0)[1] == -1);
        writeNode(file, 1, { 1,10,8,30,9,-1,-1,-1,-1,-1,-1 });
        writeNode(file, 2, { 0,0,276,1,120,2,144,-1,-1,-1,-1 });
        writeNode(file, 3, { 0,11,204,12,216,13,228,14,72,15,108 });
        writeNode(file, 4, { 0,6,180,7,24,8,156,9,168,10,48 });
        writeNode(file, 5, { 0,16,264,17,240,18,252,-1,-1,-1,-1 });
        writeNode(file, 6, { 0,19,84,24,60,30,96,-1,-1,-1,-1 });
        writeNode(file, 7, { 0,3,12,4,192,5,132,-1,-1,-1,-1 });
        writeNode(file, 8, { 1,2,2,5,7,10,4,-1,-1,-1,-1 });
        writeNode(file, 9, { 1,15,3,18,5,30,6,-1,-1,-1,-1 });
    }
    check(SearchARecord(name, 0) == 276);
    check(SearchARecord(name, 5) == 132);
    check(SearchARecord(name, 10) == 48);
    check(SearchARecord(name, 19) == 84);
    check(SearchARecord(name, 20) == -1);
    check(SearchARecord(name, 30) == 96);
    cout << "All tests passed.\n";
}