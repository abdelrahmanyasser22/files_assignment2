#include "index.h"
#include <exception>
#include <iostream>
#include <limits>

using namespace std;

static bool readNumber(const string& prompt, int& value) {
    while (true) {
        cout << prompt;
        if (cin >> value) {
            return true;
        }
        if (cin.eof() || cin.bad()) {
            return false;
        }

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Please enter an integer.\n";
    }
}

int main() {
    const string filename = "index.bin";
    cout << "Modified B-Tree (" << filename << ")\n";

    while (true) {
        cout << "\n1. Create a new index\n"
             << "2. Insert a record\n"
             << "3. Display the index\n"
             << "4. Search for a record\n"
             << "0. Exit\n";

        int choice;
        if (!readNumber("Choice: ", choice) || choice == 0) {
            return 0;
        }
        if (choice < 1 || choice > 4) {
            cout << "Choose a number from 0 to 4.\n";
            continue;
        }

        bool exists = ifstream(filename, ios::binary).good();
        if (!exists && choice != 1) {
            cout << "Create the index first using option 1.\n";
            continue;
        }

        try {
            if (choice == 1) {
                int count;
                if (!readNumber("Number of nodes including node 0 (e.g. 10): ", count)) {
                    return 0;
                }
                if (count < 2) {
                    cout << "Use at least 2 nodes for the header and root.\n";
                    continue;
                }
                if (exists) {
                    cout << "Replace " << filename << " and erase its records? (y/n): ";
                    string answer;
                    if (!(cin >> answer)) {
                        return 0;
                    }
                    if (answer != "y" && answer != "Y") {
                        continue;
                    }
                }
                CreateIndexFileFile(filename, count);
                cout << "Created " << filename << " with " << count << " nodes.\n";
            } else if (choice == 2) {
                int key, offset;
                if (!readNumber("Key: ", key) || !readNumber("Byte offset: ", offset)) {
                    return 0;
                }

                int node = InsertNewRecordAtIndex(filename, key, offset);
                if (node != -1) {
                    cout << "Inserted in node " << node << ".\n";
                } else if (key == -1 || offset == -1) {
                    cout << "Cannot insert -1. It marks an empty slot.\n";
                } else if (SearchARecord(filename, key) != -1) {
                    cout << "Key already exists.\n";
                } else {
                    cout << "Not enough space to insert the record.\n";
                }
            } else if (choice == 3) {
                DisplayIndexFileContent(filename);
            } else {
                int key;
                if (!readNumber("Record ID: ", key)) {
                    return 0;
                }
                int offset = SearchARecord(filename, key);
                if (offset == -1) {
                    cout << "Record not found.\n";
                } else {
                    cout << "Byte offset: " << offset << '\n';
                }
            }
        } catch (const exception& error) {
            cout << "Error: " << error.what() << '\n';
        }
    }
}
