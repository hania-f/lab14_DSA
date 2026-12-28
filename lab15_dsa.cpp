/*
 * DSA Lab 15: Hashing and Collision Resolution
 * Name:hania farooq
 * Registration No:556013
 * Section:BSDS 3A
 */
#include <iostream>
#include <string>
#include <vector>
using namespace std;

const int EMPTY = -1;
const int DELETED = -2;

void check(const string& name, int expected, int actual) {
    cout << (expected == actual ? "PASS " : "FAIL ") << name
         << " | expected " << expected << ", actual " << actual << "\n";
}

// ---------- Task 1: separate chaining ----------
class Chaining {
    vector<vector<int> > table;
    int count;
public:
    Chaining() : table(7), count(0) {}
    bool insertKey(int key) {
        if (key < 0) return false;
        table[key % 7].push_back(key);
        count++;
        return true;
    }
    bool searchKey(int key) const {
        if (key < 0) return false;
        for (int x : table[key % 7])
            if (x == key) return true;
        return false;
    }
    bool removeKey(int key) {
        if (key < 0) return false;
        vector<int>& b = table[key % 7];
        for (size_t i = 0; i < b.size(); i++) {
            if (b[i] == key) {
                // erase shifts all later elements left: O(bucket size)
                b.erase(b.begin() + i);
                count--;
                return true;
            }
        }
        return false;
    }
    void displayTable() const {
        for (int i = 0; i < 7; i++) {
            cout << "  [" << i << "]:";
            for (int x : table[i]) cout << " " << x;
            cout << "\n";
        }
    }
    int size() const { return count; }
    void printLoad() const {
        cout << "Stored keys = " << count
             << ", load factor = " << static_cast<double>(count) / 7 << "\n";
    }
};

// ---------- Tasks 2-4: open addressing ----------
enum Method { LINEAR, QUADRATIC, DOUBLE_HASH };

class OpenTable {
    static const int M = 11;
    int slot[M];
    Method method;

    int probe(int key, int i) const {
        int h = key % M;
        if (method == LINEAR) return (h + i) % M;
        if (method == QUADRATIC) return (h + i * i) % M;
        int h2 = 7 - (key % 7);          // fixed for this key, range 1..7
        return (h + i * h2) % M;
    }
public:
    int probes;                          // slots inspected by last operation

    OpenTable(Method m) : method(m), probes(0) { reset(); }

    void reset() {
        for (int i = 0; i < M; i++) slot[i] = EMPTY;
    }
    bool insertKey(int key, bool trace = false) {
        probes = 0;
        if (key < 0) return false;
        if (trace) {
            cout << "Insert " << key;
            if (method == DOUBLE_HASH)
                cout << " (h1=" << key % M << ", h2=" << 7 - (key % 7) << ")";
            cout << " visits:";
        }
        for (int i = 0; i < M; i++) {
            int idx = probe(key, i);
            probes++;
            if (trace) cout << " " << idx;
            if (slot[idx] == EMPTY || slot[idx] == DELETED) {
                slot[idx] = key;
                if (trace) cout << " -> success (" << probes << " probes)\n";
                return true;
            }
        }
        if (trace) cout << " -> FAILED (" << probes << " probes)\n";
        return false;
    }
    int searchKey(int key) {
        probes = 0;
        if (key < 0) return -1;
        for (int i = 0; i < M; i++) {
            int idx = probe(key, i);
            probes++;
            if (slot[idx] == EMPTY) return -1;   // DELETED does not stop us
            if (slot[idx] == key) return idx;
        }
        return -1;
    }
    bool removeKey(int key) {
        int idx = searchKey(key);        // same probe sequence as search
        if (idx == -1) return false;
        slot[idx] = DELETED;
        return true;
    }
    void displayTable() const {
        for (int i = 0; i < M; i++) {
            cout << "  [" << i << "]: ";
            if (slot[i] == EMPTY) cout << "EMPTY";
            else if (slot[i] == DELETED) cout << "DELETED";
            else cout << slot[i];
            cout << "\n";
        }
    }
};

// Full-table and empty-table tests (Tasks 2 and 4)
void fullTableTest(Method method) {
    OpenTable t(method);
    check("search on empty table", -1, t.searchKey(5));
    check("delete on empty table", 0, t.removeKey(5));
    bool all = true;
    for (int k = 0; k <= 10; k++)
        if (!t.insertKey(k)) all = false;
    check("insert 0..10", 1, all);
    check("insert 11 into full table", 0, t.insertKey(11));
    check("delete 3", 1, t.removeKey(3));
    check("insert 11 again", 1, t.insertKey(11));
    check("11 is searchable", 1, t.searchKey(11) != -1);
}

void task1() {
    cout << "\n===== Task 1: Separate chaining =====\n";
    Chaining c;
    for (int k : {7, 18, 25, 10, 15, 20}) c.insertKey(k);
    c.displayTable();
    check("search 25", 1, c.searchKey(25));
    check("search 99", 0, c.searchKey(99));
    cout << "Before deletion: ";
    c.printLoad();
    check("remove 25", 1, c.removeKey(25));
    check("search 25 after removal", 0, c.searchKey(25));
    check("remove 99", 0, c.removeKey(99));
    cout << "After deletion: ";
    c.printLoad();
    check("stored-key count", 5, c.size());
    c.displayTable();
}

void task2() {
    cout << "\n===== Task 2: Linear probing =====\n";
    OpenTable t(LINEAR);
    for (int k : {10, 21, 32}) t.insertKey(k, true);
    check("delete 21", 1, t.removeKey(21));
    check("search 32 past DELETED", 1, t.searchKey(32));
    t.insertKey(43, true);
    check("43 reuses slot 0", 0, t.searchKey(43));
    check("search 99", -1, t.searchKey(99));
    t.displayTable();
    cout << "-- Fresh table: full and empty tests --\n";
    fullTableTest(LINEAR);
}

void task3() {
    cout << "\n===== Task 3: Quadratic probing =====\n";
    OpenTable t(QUADRATIC);
    for (int k : {4, 15, 26, 37, 48, 59}) t.insertKey(k, true);
    check("insert 70 fails", 0, t.insertKey(70, true));
    t.displayTable();
    // i*i % 11 only gives {0,1,4,9,5,3}, so keys hashing to 4 reach only
    // slots {4,5,8,2,9,7}. Slots 0,1,3,6,10 are never reached, so insertion
    // fails although 5 slots are still empty.
    check("delete 15", 1, t.removeKey(15));
    check("search 59", 7, t.searchKey(59));
    // The DELETED marker at slot 5 keeps searches going and is reusable,
    // so 70 can now be stored there.
    check("insert 70 again", 1, t.insertKey(70, true));
    check("search missing key 81", -1, t.searchKey(81));
    check("probes are bounded at 11", 11, t.probes);
    t.displayTable();
}

void task4() {
    cout << "\n===== Task 4: Double hashing =====\n";
    OpenTable t(DOUBLE_HASH);
    for (int k : {4, 15, 26, 37, 48, 59, 70}) t.insertKey(k, true);
    t.displayTable();
    // 70: quadratic probing failed after 11 probes; double hashing succeeds
    // in 2 (slots 4, 0) because h2 = 7 differs from other keys' steps.
    // The step h2 is 1..7 and 11 is prime, so gcd(h2, 11) = 1. Therefore
    // i*h2 % 11 is different for every i = 0..10: all slots get visited.
    check("search 48", 5, t.searchKey(48));
    check("search 99", -1, t.searchKey(99));
    check("delete 15", 1, t.removeKey(15));
    check("search 15 after delete", -1, t.searchKey(15));
    for (int k : {4, 26, 37, 48, 59, 70})
        check("still found " + to_string(k), 1, t.searchKey(k) != -1);
    cout << "-- Fresh table: full and empty tests --\n";
    fullTableTest(DOUBLE_HASH);
}


int main() {
    task1();
    task2();
    task3();
    task4();
    return 0;
}

/* REVIEW QUESTIONS
 * Q1. A DELETED slot once held a key, so later keys in the same probe
 *     sequence may lie beyond it: search must continue. An EMPTY slot was
 *     never used, so the wanted key would have been placed there or earlier.
 * Q2. Linear probing steps by 1 and visits all m slots, so it finds any
 *     free slot. Quadratic probing (i*i, m = 11) visits only 6 distinct
 *     slots from a home index; if those are full it fails.
 * Q3. h2 sets the step size, so keys with the same h1 can follow different
 *     sequences. This reduces clustering. Keys with equal h1 AND h2 still
 *     share a sequence.
 * Q4. alpha = n / m measures how full the table is. A higher alpha means
 *     longer chains or probe sequences, so searches usually cost more.
 *     DELETED markers are not counted in n but still lengthen searches.
 * Q5. Worst-case search: chaining O(n), n = number of stored keys (all in
 *     one bucket). Open addressing O(m), m = number of slots.
 * Erasing from a vector bucket may shift all later elements: O(bucket size).
 */