#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <climits>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;
const int MAX_DEVICES = 20;       // maximum devices in the network
const int MAX_SAVED_LINKS = 40;   // links saved when a device is deleted (for undo)
const int DEQ_CAP = 30;           // size of the undo / redo deques
const int INF = INT_MAX;
const int SCREEN_W = 64;          // width of titles and separators
// ---- CONSOLE COLORS (Windows color codes; ANSI codes on other systems) ----
//  Scheme: cyan = headings, green = success, red = warning/error,
//  yellow = important information, white = normal text
const int COL_DEFAULT = 7;
const int COL_GREY = 8;
const int COL_BLUE = 9;
const int COL_GREEN = 10;
const int COL_CYAN = 11;
const int COL_RED = 12;
const int COL_MAGENTA = 13;
const int COL_YELLOW = 14;
const int COL_WHITE = 15;
// Theme "CYAN PULSE" (first screen + main menu): cyan = main accent, steel blue = second accent,
// deep blue = heading bars, white = text, grey = hints, red = exit / warnings only.
const int COL_STEEL = 3;                // steel blue
const int COL_SILVER = 7;               // light grey (neutral bars)
const int COL_DEEP = 1;                 // deep blue
// Function to change the text color
inline void setColor(int c) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)c);
#else
    const char* code = "0";
    switch (c) {
        case COL_GREY:    code = "1;30"; break;
        case COL_BLUE:    code = "1;34"; break;
        case COL_GREEN:   code = "1;32"; break;
        case COL_CYAN:    code = "1;36"; break;
        case COL_RED:     code = "1;31"; break;
        case COL_MAGENTA: code = "1;35"; break;
        case COL_YELLOW:  code = "1;33"; break;
        case COL_WHITE:   code = "1;37"; break;
        case COL_STEEL:   code = "36";   break;
        case COL_DEEP:    code = "34";   break;
        default:          code = "0";    break;
    }
    cout << "\033[" << code << "m";
#endif
}
// Function to clear the screen
inline void clearScreen() {
#ifdef _WIN32
    int r = system("cls");
#else
    int r = system("clear");
#endif
    (void)r;
}
// Function to find the width of the console window (used to center the screens)
inline int getConsoleWidth() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
        return info.srWindow.Right - info.srWindow.Left + 1;
#endif
    return 80;
}
// Function to find the height of the console window (used to center the welcome screen)
inline int getConsoleHeight() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
        return info.srWindow.Bottom - info.srWindow.Top + 1;
#endif
    return 30;
}
// Function to wait a few milliseconds (used for the loading bar)
inline void delayMs(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    (void)ms;
#endif
}
// risk score colors: red = high, yellow = medium, green = low
inline int riskColor(int risk) {
    if (risk >= 8) return COL_RED;
    if (risk >= 5) return COL_YELLOW;
    return COL_GREEN;
}
// link difficulty colors: a LOW difficulty is easy for the attacker (dangerous)
inline int costColor(int cost) {
    if (cost <= 3) return COL_RED;
    if (cost <= 6) return COL_YELLOW;
    return COL_GREEN;
}
// ---- SMALL STRING HELPERS ----
inline string itos(int v) {
    ostringstream o;
    o << v;
    return o.str();
}
inline string trim(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
    return s.substr(a, b - a);
}
inline string toLower(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = (char)(s[i] - 'A' + 'a');
    return s;
}
inline string toUpper(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] >= 'a' && s[i] <= 'z') s[i] = (char)(s[i] - 'a' + 'A');
    return s;
}
inline string padRight(const string& s, int w) {
    string r = s;
    while ((int)r.size() < w) r += ' ';
    return r;
}
inline string padLeft(const string& s, int w) {
    string r = s;
    while ((int)r.size() < w) r = " " + r;
    return r;
}
// cut a long text so that it fits in a table column
inline string fitText(const string& s, int w) {
    if ((int)s.size() <= w) return s;
    if (w <= 2) return s.substr(0, w);
    return s.substr(0, w - 2) + "..";
}
// ---- SCREEN HELPERS : titles, headings, messages, menus ----
inline void printRepeat(char ch, int n) {
    for (int i = 0; i < n; i++) cout << ch;
}
// Function to print a centered title between two lines of "="
inline void printTitle(const string& title, int color) {
    setColor(color);
    printRepeat('=', SCREEN_W);
    cout << "\n";
    int pad = (SCREEN_W - (int)title.size()) / 2;
    if (pad < 0) pad = 0;
    printRepeat(' ', pad);
    cout << title << "\n";
    printRepeat('=', SCREEN_W);
    cout << "\n";
    setColor(COL_DEFAULT);
}
// heading of an operation, for example: [ ADD NEW DEVICE ]
inline void printSub(const string& text) {
    setColor(COL_CYAN);
    cout << "\n[ " << toUpper(text) << " ]\n\n";
    setColor(COL_DEFAULT);
}
// status label such as [ DEVICE REGISTERED ]
inline void printTag(const string& tag, int color) {
    setColor(color);
    cout << "[ " << tag << " ] ";
    setColor(COL_DEFAULT);
}
inline void msgOk(const string& s) {
    printTag("SUCCESS", COL_GREEN);
    cout << s << "\n";
}
inline void msgErr(const string& s) {
    printTag("ERROR", COL_RED);
    cout << s << "\n";
}
inline void msgInfo(const string& s) {
    printTag("INFO", COL_CYAN);
    cout << s << "\n";
}
inline void msgWarn(const string& s) {
    printTag("WARNING", COL_YELLOW);
    cout << s << "\n";
}
inline void menuItem(const string& key, const string& text) {
    cout << "  ";
    setColor(COL_YELLOW);
    cout << padRight("[" + key + "]", 6);
    setColor(COL_WHITE);
    cout << text << "\n";
    setColor(COL_DEFAULT);
}
// a "Label : value" line with the value in a color
inline void printField(const string& label, const string& value, int color) {
    cout << "  " << padRight(label, 18) << ": ";
    setColor(color);
    cout << value << "\n";
    setColor(COL_DEFAULT);
}
// ---- COLOUR "CHIPS": dark text on a bright coloured background. ----
//  Used for the menu keys and for the heading bars (they really pop).
//  Works with the colours COL_GREEN, COL_CYAN, COL_RED, COL_MAGENTA,
//  COL_YELLOW and COL_WHITE.
void setChip(int c) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)(c << 4));
#else
    setColor(c);
    cout << "\033[7m";      // reverse video: the colour becomes the background
#endif
}
// Bar with its own text colour: background bg, text fg (e.g. white text on a blue bar)
void setBar(int bg, int fg) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)((bg << 4) | fg));
#else
    const char* b = "100";
    switch (bg) {
        case COL_DEEP: b = "44"; break;
        case COL_STEEL: b = "46"; break;
        case COL_SILVER: b = "47"; break;
        case COL_BLUE: b = "104"; break;
        case COL_GREEN: b = "102"; break;
        case COL_CYAN: b = "106"; break;
        case COL_RED: b = "101"; break;
        case COL_MAGENTA: b = "105"; break;
        case COL_YELLOW: b = "103"; break;
        case COL_WHITE: b = "107"; break;
    }
    cout << "\033[" << b << ";" << (fg == COL_WHITE ? "97" : (fg == COL_CYAN ? "96" : "30")) << "m";
#endif
}
// ---- STEP TRACE HELPERS (DFS, Dijkstra, BFS and BST search show their steps in this style) ----
inline string stepNo(int n) {
    string s = itos(n);
    if (n < 10) s = "0" + s;
    return s;
}
// header of one step:   [03]  POP    WebSrv          shortest distance = 5
inline void stepHeader(int n, const string& action, int color, const string& name, const string& info) {
    cout << "  ";
    setColor(COL_GREY);
    cout << "[" << stepNo(n) << "] ";
    setChip(color);
    cout << " " << padRight(action, 7) << " ";
    setColor(COL_DEFAULT);
    cout << " ";
    setColor(COL_WHITE);
    cout << padRight(name, 16);
    setColor(COL_DEFAULT);
    cout << info << "\n";
}
// detail line of a step:        Stack    : Firewall -> WebSrv
inline void stepField(const string& label, const string& value, int color = COL_DEFAULT) {
    cout << "       ";
    setColor(COL_CYAN);
    cout << padRight(label, 10);
    setColor(COL_DEFAULT);
    cout << ": ";
    setColor(color);
    cout << value << "\n";
    setColor(COL_DEFAULT);
}
// highlighted result line of a step (for example: ATTACK PATH 1 FOUND)
inline void stepBanner(const string& text, int color) {
    cout << "       ";
    setChip(color);
    cout << " " << text << " ";
    setColor(COL_DEFAULT);
    cout << "\n";
}
// ---- TABLES (bordered tables used on every screen) ----
// one table row: up to 8 cells, each with its own color
struct Row {
    string cell[8];
    int color[8];
    int n;
    Row() : n(0) {}
    Row& add(const string& text, int c = COL_DEFAULT) {
        cell[n] = text;
        color[n] = c;
        n++;
        return *this;
    }
};
// Function to print a horizontal border line:  +------+------+
inline void tableLine(const int w[], int n) {
    setColor(COL_CYAN);
    cout << "+";
    for (int i = 0; i < n; i++) {
        printRepeat('-', w[i] + 2);
        cout << "+";
    }
    cout << "\n";
    setColor(COL_DEFAULT);
}
// Function to print one table row
inline void tableRow(const Row& r, const int w[]) {
    setColor(COL_CYAN);
    cout << "|";
    for (int i = 0; i < r.n; i++) {
        setColor(r.color[i]);
        cout << " " << padRight(fitText(r.cell[i], w[i]), w[i]) << " ";
        setColor(COL_CYAN);
        cout << "|";
    }
    cout << "\n";
    setColor(COL_DEFAULT);
}
// Function to print the heading of a table (border, column names, border)
inline void tableHeader(const Row& r, const int w[]) {
    Row h = r;
    for (int i = 0; i < h.n; i++) h.color[i] = COL_CYAN;
    tableLine(w, h.n);
    tableRow(h, w);
    tableLine(w, h.n);
}
// ---- INPUT HELPERS (everything uses getline so input never gets stuck) ----
inline string readLine(const string& prompt) {
    setColor(COL_WHITE);
    cout << prompt;
    setColor(COL_DEFAULT);
    string s;
    if (!getline(cin, s)) {
        cout << "\n";
        exit(0);
    }
    return trim(s);
}
inline bool parseInt(const string& s, int& out) {
    if (s.empty() || s.size() > 6) return false;
    size_t i = 0;
    bool neg = false;
    if (s[0] == '-') {
        neg = true;
        i = 1;
        if (s.size() == 1) return false;
    }
    int v = 0;
    for (; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        v = v * 10 + (s[i] - '0');
    }
    out = neg ? -v : v;
    return true;
}
// Function to read a whole number inside a range (asks again if the input is wrong)
inline int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = readLine(prompt);
        int v = 0;
        if (parseInt(s, v) && v >= lo && v <= hi) return v;
        printTag("WARNING: INVALID INPUT", COL_RED);
        cout << "Please enter a number from " << lo << " to " << hi << ".\n";
    }
}
inline bool readYesNo(const string& prompt) {
    while (true) {
        string s = toLower(readLine(prompt));
        if (s == "y" || s == "yes") return true;
        if (s == "n" || s == "no") return false;
        printTag("WARNING: INVALID INPUT", COL_RED);
        cout << "Please type y or n.\n";
    }
}
inline void pauseScreen() {
    setColor(COL_GREY);
    cout << "\n  Press Enter to continue...";
    setColor(COL_DEFAULT);
    string s;
    if (!getline(cin, s)) exit(0);
}
// ---- IP ADDRESS HELPER: "10.0.1.20" -> number (used as the BST key) ----
inline bool parseIP(const string& ip, unsigned long& key) {
    int parts = 0, digits = 0;
    long val = 0;
    key = 0;
    for (size_t i = 0; i <= ip.size(); i++) {
        char c = (i < ip.size()) ? ip[i] : '.';
        if (c >= '0' && c <= '9') {
            val = val * 10 + (c - '0');
            digits++;
            if (val > 255 || digits > 3) return false;
        } else if (c == '.') {
            if (digits == 0) return false;
            key = key * 256 + (unsigned long)val;
            parts++;
            val = 0;
            digits = 0;
            if (parts > 4) return false;
        } else {
            return false;
        }
    }
    return parts == 4;
}
// ---- SHARED DATA TYPES: device data, undo/redo actions, and the deque ----
struct DevData {
    string name;
    string ip;
    string type;
    int risk;
    DevData() : risk(0) {}
};
enum ActionKind { ACT_ADD_DEV = 1, ACT_DEL_DEV, ACT_UPD_DEV, ACT_ADD_LINK, ACT_DEL_LINK };
struct Action {
    int kind;
    int id;                      // device id (device actions)
    DevData before, after;       // device data before / after the change
    int from, to, cost;          // link data (link actions)
    int nLinks;                  // links removed together with a deleted device
    int lf[MAX_SAVED_LINKS];
    int lt[MAX_SAVED_LINKS];
    int lc[MAX_SAVED_LINKS];
    string text;                 // description shown in the history list
    Action() : kind(0), id(-1), from(0), to(0), cost(0), nLinks(0) {}
};
// Deque (double-ended queue) stored in a circular array.
// Used for the undo history (new actions at the back, oldest dropped at the front).
struct ActionDeque {
    Action items[DEQ_CAP];
    int front;
    int count;
    ActionDeque() : front(0), count(0) {}
    bool isEmpty() const { return count == 0; }
    int size() const { return count; }
    void clear() { front = 0; count = 0; }
    Action deleteFront() {
        Action a = items[front];
        front = (front + 1) % DEQ_CAP;
        count--;
        return a;
    }
    Action deleteBack() {
        Action a = items[(front + count - 1) % DEQ_CAP];
        count--;
        return a;
    }
    void insertBack(const Action& a) {
        if (count == DEQ_CAP) deleteFront();      // full: drop the oldest action
        items[(front + count) % DEQ_CAP] = a;
        count++;
    }
    void insertFront(const Action& a) {
        if (count == DEQ_CAP) deleteBack();
        front = (front - 1 + DEQ_CAP) % DEQ_CAP;
        items[front] = a;
        count++;
    }
    const Action& at(int i) const { return items[(front + i) % DEQ_CAP]; }
};
ActionDeque undoDeque;
ActionDeque redoDeque;
// record a new change so it can be undone (a new change clears the redo history)
inline void historyRecord(const Action& a) {
    undoDeque.insertBack(a);
    redoDeque.clear();
}
// functions defined in Module 2 but needed by Module 1
int graphCollectLinksOf(int id, int lf[], int lt[], int lc[], int maxn);
void graphRemoveLinksOf(int id);
// ==================================================
// MODULE 1: DEVICE MANAGEMENT AND SCAN SCHEDULER
// Data structures : doubly linked list, BST, circular linked list, queue
// Algorithms      : BST search, linear search, in-order traversal (recursion)
// ---- DEVICE RECORDS  (doubly linked list) ----
struct Device {
    int id;
    string name;
    string ip;
    string type;
    int risk;                  // 1 (low) to 10 (high)
    unsigned long ipKey;       // IP address as a number (BST key)
    Device* prev;
    Device* next;
};
Device* devHead = NULL;
Device* devTail = NULL;
int devCount = 0;
Device* devById[MAX_DEVICES];  // quick lookup: id -> device (array)
const char* DEVICE_TYPES[] = {"Server", "Firewall", "Router", "Workstation",
                              "Database", "External", "Other"};
const int NUM_TYPES = 7;
// ---- BST ordered by IP address ----
struct BSTNode {
    unsigned long key;
    int id;
    BSTNode* left;
    BSTNode* right;
};
BSTNode* bstRoot = NULL;
// Function to insert a new device into the BST
BSTNode* bstInsert(BSTNode* r, unsigned long key, int id) {
    if (r == NULL) {
        BSTNode* n = new BSTNode;
        n->key = key;
        n->id = id;
        n->left = NULL;
        n->right = NULL;
        return n;
    }
    if (key < r->key) r->left = bstInsert(r->left, key, id);
    else r->right = bstInsert(r->right, key, id);
    return r;
}
// Function to find the smallest node of a BST
BSTNode* bstMin(BSTNode* r) {
    while (r->left != NULL) r = r->left;
    return r;
}
// Function to delete a device from the BST
BSTNode* bstDelete(BSTNode* r, unsigned long key) {
    if (r == NULL) return NULL;
    if (key < r->key) {
        r->left = bstDelete(r->left, key);
    } else if (key > r->key) {
        r->right = bstDelete(r->right, key);
    } else {
        if (r->left == NULL) {            // 0 children, or only a right child
            BSTNode* t = r->right;
            delete r;
            return t;
        }
        if (r->right == NULL) {           // only a left child
            BSTNode* t = r->left;
            delete r;
            return t;
        }
        BSTNode* s = bstMin(r->right);    // 2 children: use the in-order successor
        r->key = s->key;
        r->id = s->id;
        r->right = bstDelete(r->right, s->key);
    }
    return r;
}
// Function to search a device by IP address in the BST.
// When show is true, every visited node is printed. Returns the device id or -1.
int bstSearch(unsigned long key, bool show) {
    BSTNode* cur = bstRoot;
    int steps = 0;
    while (cur != NULL) {
        steps++;
        Device* d = devById[cur->id];
        string ip = d ? d->ip : "?";
        if (key == cur->key) {
            if (show) {
                stepHeader(steps, "VISIT", COL_CYAN, ip, d ? d->name : string("?"));
                stepField("Decision", "FOUND - this is the device", COL_GREEN);
                cout << "\n";
            }
            return cur->id;
        }
        if (key < cur->key) {
            if (show) {
                stepHeader(steps, "VISIT", COL_CYAN, ip, d ? d->name : string("?"));
                stepField("Decision", "searched IP is smaller, go LEFT", COL_YELLOW);
                cout << "\n";
            }
            cur = cur->left;
        } else {
            if (show) {
                stepHeader(steps, "VISIT", COL_CYAN, ip, d ? d->name : string("?"));
                stepField("Decision", "searched IP is bigger, go RIGHT", COL_YELLOW);
                cout << "\n";
            }
            cur = cur->right;
        }
    }
    if (show) {
        stepBanner("NOT FOUND after " + itos(steps) + " step(s)", COL_RED);
        cout << "\n";
    }
    return -1;
}
// ---- DEVICE TABLE HELPERS (the same table style is used everywhere) ----
const int DEV_W[5] = {4, 16, 16, 13, 6};
void deviceTableHeader(const string& firstColumn) {
    tableHeader(Row().add(firstColumn).add("Device").add("IP Address").add("Type").add("Risk"), DEV_W);
}
void deviceTableRow(const string& first, const Device* d) {
    tableRow(Row().add(first).add(d->name).add(d->ip).add(d->type).add(itos(d->risk), riskColor(d->risk)), DEV_W);
}
void deviceTableEnd() {
    tableLine(DEV_W, 5);
}
// Function to do an in-order traversal (recursion): prints devices sorted by IP address
void bstInorder(BSTNode* r, int& n) {
    if (r == NULL) return;
    bstInorder(r->left, n);
    n++;
    deviceTableRow(itos(n), devById[r->id]);
    bstInorder(r->right, n);
}
// ---- SCAN SCHEDULER : circular linked list, queue, and scan history ----
struct ScanNode {            // circular singly linked list (round-robin order)
    int id;
    ScanNode* next;
};
ScanNode* scanTail = NULL;   // tail->next is the head
ScanNode* scanCur = NULL;    // next device to scan
struct QNode {               // queue of pending scan requests
    int id;
    QNode* next;
};
QNode* qFront = NULL;
QNode* qRear = NULL;
int qCount = 0;
struct HistNode {            // doubly linked list: scan history
    int num;
    string name;
    string ip;
    string result;
    int level;               // 0 = ok, 1 = warning, 2 = critical
    HistNode* prev;
    HistNode* next;
};
HistNode* histHead = NULL;
HistNode* histTail = NULL;
int histCount = 0;
int scanCounter = 0;
// Function to add a device to the circular linked list
void scanListAdd(int id) {
    ScanNode* n = new ScanNode;
    n->id = id;
    if (scanTail == NULL) {
        n->next = n;
        scanTail = n;
        scanCur = n;
    } else {
        n->next = scanTail->next;
        scanTail->next = n;
        scanTail = n;
    }
}
// Function to remove a device from the circular linked list
void scanListRemove(int id) {
    if (scanTail == NULL) return;
    ScanNode* prev = scanTail;
    ScanNode* cur = scanTail->next;
    do {
        if (cur->id == id) {
            if (cur == prev) {            // it was the only node
                scanTail = NULL;
                scanCur = NULL;
            } else {
                prev->next = cur->next;
                if (cur == scanTail) scanTail = prev;
                if (scanCur == cur) scanCur = cur->next;
            }
            delete cur;
            return;
        }
        prev = cur;
        cur = cur->next;
    } while (prev != scanTail);
}
// Function to add a scan request at the rear of the queue (enqueue)
void enqueueScan(int id) {
    QNode* n = new QNode;
    n->id = id;
    n->next = NULL;
    if (qRear == NULL) { qFront = n; qRear = n; }
    else { qRear->next = n; qRear = n; }
    qCount++;
}
// Function to take the scan request at the front of the queue (dequeue)
int dequeueScan() {
    QNode* n = qFront;
    int id = n->id;
    qFront = n->next;
    if (qFront == NULL) qRear = NULL;
    delete n;
    qCount--;
    return id;
}
// ---- RAW DEVICE OPERATIONS (no undo recording; also used by undo/redo) ----
int allocId() {
    for (int i = 0; i < MAX_DEVICES; i++)
        if (devById[i] == NULL) return i;
    return -1;
}
DevData toDevData(const Device* d) {
    DevData x;
    x.name = d->name;
    x.ip = d->ip;
    x.type = d->type;
    x.risk = d->risk;
    return x;
}
// Function to insert a new device at the end of the doubly linked list
Device* addDeviceRaw(int id, const DevData& d) {
    Device* n = new Device;
    n->id = id;
    n->name = d.name;
    n->ip = d.ip;
    n->type = d.type;
    n->risk = d.risk;
    n->ipKey = 0;
    parseIP(d.ip, n->ipKey);
    n->next = NULL;
    n->prev = devTail;
    if (devTail != NULL) devTail->next = n;
    else devHead = n;
    devTail = n;
    devById[id] = n;
    devCount++;
    bstRoot = bstInsert(bstRoot, n->ipKey, id);
    scanListAdd(id);
    return n;
}
// Function to delete a device from the list, the BST and the scan cycle
void deleteDeviceRaw(int id) {
    Device* n = devById[id];
    if (n == NULL) return;
    if (n->prev != NULL) n->prev->next = n->next; else devHead = n->next;
    if (n->next != NULL) n->next->prev = n->prev; else devTail = n->prev;
    bstRoot = bstDelete(bstRoot, n->ipKey);
    scanListRemove(id);
    devById[id] = NULL;
    devCount--;
    delete n;
}
// Function to update the information of a device
void updateDeviceRaw(int id, const DevData& d) {
    Device* n = devById[id];
    if (n == NULL) return;
    if (n->ip != d.ip) {
        bstRoot = bstDelete(bstRoot, n->ipKey);
        n->ip = d.ip;
        parseIP(d.ip, n->ipKey);
        bstRoot = bstInsert(bstRoot, n->ipKey, id);
    }
    n->name = d.name;
    n->type = d.type;
    n->risk = d.risk;
}
// Function to search a device by name using LINEAR SEARCH (case-insensitive).
// comparisons returns how many devices were checked.
Device* findByName(const string& name, int& comparisons) {
    comparisons = 0;
    string want = toLower(name);
    for (Device* d = devHead; d != NULL; d = d->next) {
        comparisons++;
        if (toLower(d->name) == want) return d;
    }
    return NULL;
}
// ---- DISPLAY HELPERS ----
// Function to display all devices in a table
void showDevicesTable() {
    if (devCount == 0) {
        msgInfo("No devices yet. Add a device or load the demo network.");
        return;
    }
    deviceTableHeader("ID");
    for (Device* d = devHead; d != NULL; d = d->next) deviceTableRow(itos(d->id), d);
    deviceTableEnd();
}
// ask the user for a device id; returns -1 if cancelled
int chooseDevice(const string& prompt, int exclude) {
    while (true) {
        string s = readLine("  " + padRight(prompt, 22) + ": ");
        if (s.empty()) return -1;
        int v = 0;
        if (!parseInt(s, v) || v < 0 || v >= MAX_DEVICES || devById[v] == NULL) {
            msgErr("No device with that ID. (Press Enter to cancel)");
            continue;
        }
        if (v == exclude) {
            msgErr("Please choose a different device.");
            continue;
        }
        return v;
    }
}
// show the device types and read the choice
int chooseType() {
    cout << "  Types: ";
    for (int i = 0; i < NUM_TYPES; i++) cout << (i + 1) << "=" << DEVICE_TYPES[i] << "  ";
    cout << "\n";
    return readInt("  Enter Device Type (1-" + itos(NUM_TYPES) + ") : ", 1, NUM_TYPES) - 1;
}
// ---- DEVICE MENU ACTIONS ----
// Function to add a new device
void addDeviceUI() {
    printSub("Add new device");
    if (devCount >= MAX_DEVICES) { msgErr("The network is full (maximum " + itos(MAX_DEVICES) + " devices)."); return; }
    DevData d;
    int cmp = 0;
    while (true) {
        d.name = readLine("  Enter Device Name   : ");
        if (d.name.empty()) { msgErr("Name cannot be empty."); continue; }
        if (d.name.find(' ') != string::npos) { msgErr("Use a name without spaces (example: Web-Server)."); continue; }
        if (findByName(d.name, cmp) != NULL) { msgErr("A device with this name already exists."); continue; }
        break;
    }
    unsigned long key = 0;
    while (true) {
        d.ip = readLine("  Enter IP Address    : ");
        if (!parseIP(d.ip, key)) { msgErr("Invalid IP address. Example: 192.168.1.10"); continue; }
        if (bstSearch(key, false) != -1) { msgErr("This IP address is already used by another device."); continue; }
        break;
    }
    d.type = DEVICE_TYPES[chooseType()];
    d.risk = readInt("  Enter Risk Score    : ", 1, 10);
    int id = allocId();
    addDeviceRaw(id, d);
    Action a;
    a.kind = ACT_ADD_DEV;
    a.id = id;
    a.after = d;
    a.text = "Add device " + d.name;
    historyRecord(a);
    cout << "\n";
    printTag("DEVICE REGISTERED", COL_GREEN);
    cout << d.name << " received ID " << id << ".\n";
    msgOk("Device added successfully!");
}
// Function to delete a device (its links are removed too)
void deleteDeviceUI() {
    printSub("Delete device");
    if (devCount == 0) { msgErr("There are no devices to delete."); return; }
    showDevicesTable();
    cout << "\n";
    int id = chooseDevice("Device ID to delete", -1);
    if (id < 0) return;
    Device* d = devById[id];
    if (!readYesNo("  Delete " + d->name + " and all its links? (y/n) : ")) { msgInfo("Cancelled."); return; }
    Action a;
    a.kind = ACT_DEL_DEV;
    a.id = id;
    a.before = toDevData(d);
    a.nLinks = graphCollectLinksOf(id, a.lf, a.lt, a.lc, MAX_SAVED_LINKS);
    a.text = "Delete device " + d->name + " (and " + itos(a.nLinks) + " link(s))";
    string name = d->name;
    graphRemoveLinksOf(id);
    deleteDeviceRaw(id);
    historyRecord(a);
    msgOk("Device " + name + " deleted successfully!");
}
// Function to update a device
void updateDeviceUI() {
    printSub("Update device");
    if (devCount == 0) { msgErr("There are no devices to update."); return; }
    showDevicesTable();
    cout << "\n";
    int id = chooseDevice("Device ID to update", -1);
    if (id < 0) return;
    Device* d = devById[id];
    DevData before = toDevData(d);
    DevData after = before;
    msgInfo("Press Enter to keep the current value.");
    cout << "\n";
    while (true) {
        string s = readLine("  New Name [" + before.name + "] : ");
        if (s.empty()) break;
        if (s.find(' ') != string::npos) { msgErr("Use a name without spaces."); continue; }
        int cmp = 0;
        Device* other = findByName(s, cmp);
        if (other != NULL && other->id != id) { msgErr("A device with this name already exists."); continue; }
        after.name = s;
        break;
    }
    while (true) {
        string s = readLine("  New IP [" + before.ip + "] : ");
        if (s.empty()) break;
        unsigned long key = 0;
        if (!parseIP(s, key)) { msgErr("Invalid IP address."); continue; }
        int owner = bstSearch(key, false);
        if (owner != -1 && owner != id) { msgErr("This IP address is already used."); continue; }
        after.ip = s;
        break;
    }
    if (readYesNo("  Change the type (now " + before.type + ")? (y/n) : "))
        after.type = DEVICE_TYPES[chooseType()];
    while (true) {
        string s = readLine("  New Risk [" + itos(before.risk) + "] : ");
        if (s.empty()) break;
        int v = 0;
        if (!parseInt(s, v) || v < 1 || v > 10) { msgErr("Invalid risk score. Enter a number from 1 to 10."); continue; }
        after.risk = v;
        break;
    }
    if (after.name == before.name && after.ip == before.ip && after.type == before.type && after.risk == before.risk) {
        msgInfo("Nothing was changed.");
        return;
    }
    updateDeviceRaw(id, after);
    Action a;
    a.kind = ACT_UPD_DEV;
    a.id = id;
    a.before = before;
    a.after = after;
    a.text = "Update device " + before.name;
    historyRecord(a);
    msgOk("Device updated successfully!");
}
// Function to display the devices from head to tail
void displayForwardUI() {
    printSub("All registered devices (head to tail)");
    showDevicesTable();
}
// Function to display the devices from tail to head (using the prev pointers)
void displayBackwardUI() {
    printSub("All registered devices (tail to head)");
    if (devCount == 0) { msgInfo("No devices yet."); return; }
    deviceTableHeader("ID");
    for (Device* d = devTail; d != NULL; d = d->prev) deviceTableRow(itos(d->id), d);
    deviceTableEnd();
}
// Function to search a device by IP address (BST search)
void searchByIpUI() {
    printSub("Search device by IP address (BST)");
    if (devCount == 0) { msgInfo("No devices yet."); return; }
    string ip = readLine("  Enter IP Address    : ");
    unsigned long key = 0;
    if (!parseIP(ip, key)) { msgErr("Invalid IP address."); return; }
    cout << "\n";
    int id = bstSearch(key, true);
    cout << "\n";
    if (id >= 0) {
        deviceTableHeader("ID");
        deviceTableRow(itos(id), devById[id]);
        deviceTableEnd();
    } else {
        msgErr("No device has this IP address.");
    }
}
// Function to search a device by name (linear search)
void searchByNameUI() {
    printSub("Search device by name (linear search)");
    if (devCount == 0) { msgInfo("No devices yet."); return; }
    string name = readLine("  Enter Device Name   : ");
    int cmp = 0;
    Device* d = findByName(name, cmp);
    cout << "\n  Devices compared : " << cmp << "\n\n";
    if (d != NULL) {
        deviceTableHeader("ID");
        deviceTableRow(itos(d->id), d);
        deviceTableEnd();
    } else {
        msgErr("No device with this name.");
    }
}
// Function to show the devices sorted by IP address (BST in-order traversal)
void sortedByIpUI() {
    printSub("Devices sorted by IP address (BST in-order)");
    if (devCount == 0) { msgInfo("No devices yet."); return; }
    deviceTableHeader("No.");
    int n = 0;
    bstInorder(bstRoot, n);
    deviceTableEnd();
}
// ---- SCAN SCHEDULER SCREENS ----
const int SCAN_W[4] = {6, 12, 15, 30};
void scanTableHeader() {
    tableHeader(Row().add("Scan").add("Device").add("IP Address").add("Result"), SCAN_W);
}
void scanTableRow(const HistNode* h) {
    int col = (h->level == 2) ? COL_RED : (h->level == 1 ? COL_YELLOW : COL_GREEN);
    tableRow(Row().add("#" + itos(h->num)).add(h->name).add(h->ip).add(h->result, col), SCAN_W);
}
// Function to scan one device and store the result in the scan history
HistNode* performScan(Device* d) {
    string res = "OK: no issues found";
    int level = 0;
    if (d->risk >= 8) { res = "CRITICAL: weak configuration"; level = 2; }
    else if (d->risk >= 5) { res = "WARNING: outdated software"; level = 1; }
    HistNode* h = new HistNode;
    h->num = ++scanCounter;
    h->name = d->name;
    h->ip = d->ip;
    h->result = res;
    h->level = level;
    h->next = NULL;
    h->prev = histTail;
    if (histTail != NULL) histTail->next = h; else histHead = h;
    histTail = h;
    histCount++;
    return h;
}
// Function to show the circular scan cycle
void showScanCycle() {
    if (scanTail == NULL) return;
    cout << "\n  Scan cycle (circular list):\n  ";
    ScanNode* n = scanTail->next;
    do {
        if (n == scanCur) setColor(COL_GREEN);
        cout << "[" << devById[n->id]->name << (n == scanCur ? "*" : "") << "]";
        setColor(COL_DEFAULT);
        cout << " -> ";
        n = n->next;
    } while (n != scanTail->next);
    cout << "(back to start)\n";
    cout << "  (* = next device to scan)\n";
}
// Function to scan the next device in the circular list
void scanNextUI() {
    printSub("Scan next device (round-robin)");
    if (scanCur == NULL) { msgErr("There are no devices to scan."); return; }
    printTag("SCANNING DEVICE", COL_YELLOW);
    cout << "\n\n";
    HistNode* h = performScan(devById[scanCur->id]);
    scanCur = scanCur->next;
    scanTableHeader();
    scanTableRow(h);
    tableLine(SCAN_W, 4);
    showScanCycle();
}
// Function to scan every device once
void scanRoundUI() {
    printSub("Full scan round");
    if (scanCur == NULL) { msgErr("There are no devices to scan."); return; }
    printTag("SCANNING DEVICE", COL_YELLOW);
    cout << "\n\n";
    scanTableHeader();
    int n = devCount;
    for (int i = 0; i < n; i++) {
        HistNode* h = performScan(devById[scanCur->id]);
        scanCur = scanCur->next;
        scanTableRow(h);
    }
    tableLine(SCAN_W, 4);
    cout << "\n";
    msgOk("Scan round finished: " + itos(n) + " device(s) scanned.");
}
// Function to display the pending scan requests
void showQueueUI() {
    printSub("Pending scan requests (queue)");
    if (qCount == 0) { msgInfo("The scan queue is empty."); return; }
    const int w[3] = {10, 16, 16};
    tableHeader(Row().add("Position").add("Device").add("IP Address"), w);
    int pos = 1;
    for (QNode* q = qFront; q != NULL; q = q->next, pos++) {
        Device* d = devById[q->id];
        string label = (pos == 1) ? "1 (front)" : (pos == qCount ? itos(pos) + " (rear)" : itos(pos));
        tableRow(Row().add(label).add(d ? d->name : string("(deleted)")).add(d ? d->ip : string("-")), w);
    }
    tableLine(w, 3);
}
// Function to add a scan request to the queue (enqueue)
void requestScanUI() {
    printSub("Add scan request");
    if (devCount == 0) { msgErr("There are no devices."); return; }
    showDevicesTable();
    cout << "\n";
    int id = chooseDevice("Device ID to scan", -1);
    if (id < 0) return;
    enqueueScan(id);
    msgOk("ENQUEUE: scan request for " + devById[id]->name + " added.");
    showQueueUI();
}
// Function to process the scan queue (dequeue until it is empty)
void processQueueUI() {
    printSub("Process scan queue (first come, first served)");
    if (qCount == 0) { msgInfo("The scan queue is empty."); return; }
    printTag("SCANNING QUEUE", COL_YELLOW);
    cout << "\n\n";
    scanTableHeader();
    int skipped = 0;
    while (qCount > 0) {
        int id = dequeueScan();
        if (devById[id] == NULL) { skipped++; continue; }
        scanTableRow(performScan(devById[id]));
    }
    tableLine(SCAN_W, 4);
    cout << "\n";
    if (skipped > 0) msgWarn(itos(skipped) + " request(s) skipped because the device was deleted.");
    msgOk("The scan queue is now empty.");
}
// Function to browse the scan history forward and backward (doubly linked list)
void browseHistoryUI() {
    printSub("Scan history (doubly linked list)");
    if (histTail == NULL) { msgInfo("No scans yet. Run a scan first."); return; }
    HistNode* cur = histTail;
    while (true) {
        cout << "  Entry " << cur->num << " of " << histCount << "\n";
        scanTableHeader();
        scanTableRow(cur);
        tableLine(SCAN_W, 4);
        string s = toLower(readLine("\n  [P]revious (older)  [N]ext (newer)  [Q]uit : "));
        cout << "\n";
        if (s == "q") break;
        if (s == "p") {
            if (cur->prev != NULL) cur = cur->prev; else msgInfo("This is the oldest scan.");
        } else if (s == "n") {
            if (cur->next != NULL) cur = cur->next; else msgInfo("This is the newest scan.");
        } else {
            printTag("WARNING: INVALID INPUT", COL_RED);
            cout << "Type P, N or Q.\n";
        }
    }
}
// ---- MODULE 1 MENU ----
void module1Menu() {
    while (true) {
        clearScreen();
        printTitle("MODULE 1 : DEVICE MANAGEMENT AND SCAN SCHEDULER", COL_CYAN);
        cout << "\n";
        setColor(COL_MAGENTA); cout << "  DEVICE MANAGEMENT\n"; setColor(COL_DEFAULT);
        menuItem("1", "Add device");
        menuItem("2", "Delete device");
        menuItem("3", "Update device");
        menuItem("4", "Display all devices (head to tail)");
        menuItem("5", "Display all devices (tail to head)");
        menuItem("6", "Search by IP address (BST search)");
        menuItem("7", "Search by name (linear search)");
        menuItem("8", "Devices sorted by IP (BST in-order)");
        cout << "\n";
        setColor(COL_MAGENTA); cout << "  SCAN SCHEDULER\n"; setColor(COL_DEFAULT);
        menuItem("9", "Scan next device (circular list)");
        menuItem("10", "Run a full scan round");
        menuItem("11", "Add a scan request (queue)");
        menuItem("12", "Process the scan queue");
        menuItem("13", "Show the scan queue");
        menuItem("14", "Browse scan history (forward / backward)");
        cout << "\n";
        menuItem("0", "BACK TO MAIN MENU");
        cout << "\n";
        int c = readInt("  Select an option : ", 0, 14);
        if (c == 0) return;
        clearScreen();
        printTitle("MODULE 1 : DEVICE MANAGEMENT AND SCAN SCHEDULER", COL_CYAN);
        switch (c) {
            case 1: addDeviceUI(); break;
            case 2: deleteDeviceUI(); break;
            case 3: updateDeviceUI(); break;
            case 4: displayForwardUI(); break;
            case 5: displayBackwardUI(); break;
            case 6: searchByIpUI(); break;
            case 7: searchByNameUI(); break;
            case 8: sortedByIpUI(); break;
            case 9: scanNextUI(); break;
            case 10: scanRoundUI(); break;
            case 11: requestScanUI(); break;
            case 12: processQueueUI(); break;
            case 13: showQueueUI(); break;
            case 14: browseHistoryUI(); break;
        }
        pauseScreen();
    }
}
// ==================================================
// MODULE 2: NETWORK TOPOLOGY, UNDO AND REPORTS
// Data structures : graph (linked-list adjacency lists), circular queue, deque
// Algorithms      : BFS, merge sort (recursion)
// ---- GRAPH : adjacency lists (one linked list of links per device) ----
//  Links are one-way (attacker direction). cost = difficulty 1..10
struct Edge {
    int to;
    int cost;
    Edge* next;
};
Edge* adj[MAX_DEVICES];   // adj[i] = first link leaving device i
// Function to check if a link already exists
bool edgeExists(int from, int to) {
    for (Edge* e = adj[from]; e != NULL; e = e->next)
        if (e->to == to) return true;
    return false;
}
// Function to get the difficulty of a link (-1 if there is no link)
int getEdgeCost(int from, int to) {
    for (Edge* e = adj[from]; e != NULL; e = e->next)
        if (e->to == to) return e->cost;
    return -1;
}
// Function to add a link at the end of the adjacency list of a device
void addEdgeRaw(int from, int to, int cost) {
    if (devById[from] == NULL || devById[to] == NULL || edgeExists(from, to)) return;
    Edge* e = new Edge;
    e->to = to;
    e->cost = cost;
    e->next = NULL;
    if (adj[from] == NULL) {
        adj[from] = e;
    } else {
        Edge* t = adj[from];
        while (t->next != NULL) t = t->next;
        t->next = e;
    }
}
// Function to remove a link from the adjacency list
bool removeEdgeRaw(int from, int to) {
    Edge* prev = NULL;
    for (Edge* e = adj[from]; e != NULL; prev = e, e = e->next) {
        if (e->to == to) {
            if (prev == NULL) adj[from] = e->next;
            else prev->next = e->next;
            delete e;
            return true;
        }
    }
    return false;
}
int countLinks() {
    int n = 0;
    for (int i = 0; i < MAX_DEVICES; i++)
        for (Edge* e = adj[i]; e != NULL; e = e->next) n++;
    return n;
}
int inDegree(int id) {
    int n = 0;
    for (int i = 0; i < MAX_DEVICES; i++)
        for (Edge* e = adj[i]; e != NULL; e = e->next)
            if (e->to == id) n++;
    return n;
}
int outDegree(int id) {
    int n = 0;
    for (Edge* e = adj[id]; e != NULL; e = e->next) n++;
    return n;
}
// Function to save every link that touches a device (needed to undo a device deletion)
int graphCollectLinksOf(int id, int lf[], int lt[], int lc[], int maxn) {
    int n = 0;
    for (int i = 0; i < MAX_DEVICES; i++) {
        for (Edge* e = adj[i]; e != NULL; e = e->next) {
            if ((i == id || e->to == id) && n < maxn) {
                lf[n] = i;
                lt[n] = e->to;
                lc[n] = e->cost;
                n++;
            }
        }
    }
    return n;
}
// Function to remove every link that touches a device
void graphRemoveLinksOf(int id) {
    while (adj[id] != NULL) removeEdgeRaw(id, adj[id]->to);
    for (int i = 0; i < MAX_DEVICES; i++)
        if (edgeExists(i, id)) removeEdgeRaw(i, id);
}
// ---- CIRCULAR QUEUE (array based) : used by BFS ----
struct CircularQueue {
    int data[MAX_DEVICES];
    int front, rear, count;
    CircularQueue() : front(0), rear(-1), count(0) {}
    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == MAX_DEVICES; }
    void enqueue(int x) {
        rear = (rear + 1) % MAX_DEVICES;     // the rear wraps around the array
        data[rear] = x;
        count++;
    }
    int dequeue() {
        int x = data[front];
        front = (front + 1) % MAX_DEVICES;   // the front wraps around the array
        count--;
        return x;
    }
    string toString() const {
        string s = "[";
        for (int i = 0; i < count; i++) {
            if (i > 0) s += ", ";
            s += devById[data[(front + i) % MAX_DEVICES]]->name;
        }
        return s + "]";
    }
};
// ---- NETWORK CONNECTIONS AND MAP ----
const int CONN_W[5] = {4, 16, 16, 10, 8};
// Function to display all connections in a table
void showConnectionsTable() {
    if (countLinks() == 0) { msgInfo("There are no connections yet."); return; }
    tableHeader(Row().add("No.").add("From").add("To").add("Difficulty").add("Level"), CONN_W);
    int n = 0;
    for (Device* d = devHead; d != NULL; d = d->next) {
        for (Edge* e = adj[d->id]; e != NULL; e = e->next) {
            n++;
            string level = (e->cost <= 3) ? "EASY" : (e->cost <= 6 ? "MEDIUM" : "HARD");
            tableRow(Row().add(itos(n)).add(d->name).add(devById[e->to]->name)
                     .add(itos(e->cost), costColor(e->cost)).add(level, costColor(e->cost)), CONN_W);
        }
    }
    tableLine(CONN_W, 5);
    cout << "\n  Difficulty: 1 = easy for the attacker, 10 = hard for the attacker.\n";
}
// Function to display the network map as adjacency lists
void showNetworkMap() {
    if (devCount == 0) { msgInfo("No devices yet."); return; }
    setColor(COL_YELLOW);
    cout << "  Device  ->  Neighbor(difficulty)  ->  ...  ->  NULL\n\n";
    setColor(COL_DEFAULT);
    for (Device* d = devHead; d != NULL; d = d->next) {
        cout << "  ";
        setColor(COL_WHITE); cout << padRight(d->name, 14); setColor(COL_DEFAULT);
        cout << " -> ";
        for (Edge* e = adj[d->id]; e != NULL; e = e->next) {
            cout << devById[e->to]->name << "(";
            setColor(costColor(e->cost)); cout << e->cost; setColor(COL_DEFAULT);
            cout << ") -> ";
        }
        cout << "NULL\n";
    }
    cout << "\n  Devices: " << devCount << "    Connections: " << countLinks() << "\n";
}
// Function to add a connection between two devices
void addLinkUI() {
    printSub("Add connection");
    if (devCount < 2) { msgErr("You need at least 2 devices to add a connection."); return; }
    showDevicesTable();
    cout << "\n";
    int from = chooseDevice("Connect FROM device ID", -1);
    if (from < 0) return;
    int to = chooseDevice("Connect TO device ID", from);
    if (to < 0) return;
    if (edgeExists(from, to)) { msgErr("This connection already exists."); return; }
    int cost = readInt("  Difficulty (1 - 10)   : ", 1, 10);
    addEdgeRaw(from, to, cost);
    Action a;
    a.kind = ACT_ADD_LINK;
    a.from = from; a.to = to; a.cost = cost;
    a.text = "Add connection " + devById[from]->name + " -> " + devById[to]->name + " (" + itos(cost) + ")";
    historyRecord(a);
    cout << "\n";
    printTag("NETWORK TOPOLOGY UPDATED", COL_GREEN);
    cout << devById[from]->name << " -> " << devById[to]->name << " (difficulty " << cost << ")\n";
    msgOk("Connection added successfully!");
}
// Function to remove a connection between two devices
void removeLinkUI() {
    printSub("Remove connection");
    if (countLinks() == 0) { msgErr("There are no connections to remove."); return; }
    showConnectionsTable();
    cout << "\n";
    int from = chooseDevice("Connection FROM ID", -1);
    if (from < 0) return;
    int to = chooseDevice("Connection TO ID", from);
    if (to < 0) return;
    int cost = getEdgeCost(from, to);
    if (cost < 0) { msgErr("There is no connection between these devices."); return; }
    removeEdgeRaw(from, to);
    Action a;
    a.kind = ACT_DEL_LINK;
    a.from = from; a.to = to; a.cost = cost;
    a.text = "Remove connection " + devById[from]->name + " -> " + devById[to]->name + " (" + itos(cost) + ")";
    historyRecord(a);
    cout << "\n";
    printTag("NETWORK TOPOLOGY UPDATED", COL_GREEN);
    cout << "connection removed\n";
    msgOk("Connection removed successfully!");
}
// ---- Function to perform Breadth First Search (BFS): ----
//  which devices can a compromised device reach?
void reachabilityUI() {
    printSub("Reachability from a compromised device (BFS)");
    if (devCount < 2) { msgErr("You need at least 2 devices."); return; }
    if (countLinks() == 0) { msgErr("There are no connections in the network. Add connections first."); return; }
    showDevicesTable();
    cout << "\n";
    int src = chooseDevice("Compromised device ID", -1);
    if (src < 0) return;
    int level[MAX_DEVICES];
    bool seen[MAX_DEVICES];
    for (int i = 0; i < MAX_DEVICES; i++) { level[i] = -1; seen[i] = false; }
    CircularQueue q;
    seen[src] = true;
    level[src] = 0;
    q.enqueue(src);
    cout << "\n";
    printTag("ANALYZING REACHABILITY", COL_YELLOW);
    cout << "\n\n";
    stepHeader(0, "START", COL_CYAN, devById[src]->name, "compromised device (level 0)");
    stepField("Queue", q.toString());
    cout << "\n";
    int maxLevel = 0;
    int step = 0;
    while (!q.isEmpty()) {
        int u = q.dequeue();
        step++;
        stepHeader(step, "DEQUEUE", COL_YELLOW, devById[u]->name, "level " + itos(level[u]));
        if (adj[u] == NULL) stepField("Neighbors", "none (dead end)", COL_GREY);
        for (Edge* e = adj[u]; e != NULL; e = e->next) {
            if (!seen[e->to]) {
                seen[e->to] = true;
                level[e->to] = level[u] + 1;
                if (level[e->to] > maxLevel) maxLevel = level[e->to];
                q.enqueue(e->to);
                stepField("ENQUEUE", devById[e->to]->name + "  (level " + itos(level[e->to]) + ")", COL_GREEN);
            } else {
                stepField("SKIP", devById[e->to]->name + "  (already visited)", COL_GREY);
            }
        }
        stepField("Queue", q.toString());
        cout << "\n";
    }
    printSub("BFS result");
    const int w[3] = {7, 44, 7};
    tableHeader(Row().add("Level").add("Devices reached").add("Count"), w);
    int reached = 0;
    for (int L = 1; L <= maxLevel; L++) {
        string list;
        int cnt = 0;
        for (Device* d = devHead; d != NULL; d = d->next) {
            if (level[d->id] == L) {
                if (cnt > 0) list += ", ";
                list += d->name;
                cnt++;
            }
        }
        reached += cnt;
        tableRow(Row().add(itos(L)).add(list, COL_YELLOW).add(itos(cnt)), w);
    }
    string safe;
    int safeCount = 0;
    for (Device* d = devHead; d != NULL; d = d->next) {
        if (!seen[d->id]) {
            if (safeCount > 0) safe += ", ";
            safe += d->name;
            safeCount++;
        }
    }
    if (safeCount > 0) tableRow(Row().add("-").add(safe, COL_GREEN).add(itos(safeCount)), w);
    tableLine(w, 3);
    cout << "\n";
    if (reached == 0) msgInfo(devById[src]->name + " cannot reach any other device.");
    else msgWarn(devById[src]->name + " can reach " + itos(reached) + " other device(s).");
    if (safeCount > 0) cout << "  (green row = devices that cannot be reached)\n";
}
// ---- UNDO / REDO (deque of actions) ----
// Function to apply an action again (used by redo)
void applyForward(const Action& a) {
    switch (a.kind) {
        case ACT_ADD_DEV: addDeviceRaw(a.id, a.after); break;
        case ACT_DEL_DEV: graphRemoveLinksOf(a.id); deleteDeviceRaw(a.id); break;
        case ACT_UPD_DEV: updateDeviceRaw(a.id, a.after); break;
        case ACT_ADD_LINK: addEdgeRaw(a.from, a.to, a.cost); break;
        case ACT_DEL_LINK: removeEdgeRaw(a.from, a.to); break;
    }
}
// Function to reverse an action (used by undo)
void applyBackward(const Action& a) {
    switch (a.kind) {
        case ACT_ADD_DEV: graphRemoveLinksOf(a.id); deleteDeviceRaw(a.id); break;
        case ACT_DEL_DEV:
            addDeviceRaw(a.id, a.before);
            for (int i = 0; i < a.nLinks; i++) addEdgeRaw(a.lf[i], a.lt[i], a.lc[i]);
            break;
        case ACT_UPD_DEV: updateDeviceRaw(a.id, a.before); break;
        case ACT_ADD_LINK: removeEdgeRaw(a.from, a.to); break;
        case ACT_DEL_LINK: addEdgeRaw(a.from, a.to, a.cost); break;
    }
}
// Function to undo the last change
void undoUI() {
    printSub("Undo last change");
    if (undoDeque.isEmpty()) { msgInfo("Nothing to undo."); return; }
    Action a = undoDeque.deleteBack();
    applyBackward(a);
    redoDeque.insertBack(a);
    printTag("NETWORK TOPOLOGY UPDATED", COL_GREEN);
    cout << "\n";
    msgOk("Undone: " + a.text);
}
// Function to redo the last undone change
void redoUI() {
    printSub("Redo");
    if (redoDeque.isEmpty()) { msgInfo("Nothing to redo."); return; }
    Action a = redoDeque.deleteBack();
    applyForward(a);
    undoDeque.insertBack(a);
    printTag("NETWORK TOPOLOGY UPDATED", COL_GREEN);
    cout << "\n";
    msgOk("Redone: " + a.text);
}
// Function to show the undo and redo history
void showHistoryUI() {
    const int w[3] = {4, 52, 14};
    printSub("Undo history (oldest at the front, newest at the back)");
    if (undoDeque.isEmpty()) {
        msgInfo("The undo history is empty.");
    } else {
        tableHeader(Row().add("No.").add("Action").add("Status"), w);
        for (int i = 0; i < undoDeque.size(); i++) {
            bool next = (i == undoDeque.size() - 1);
            tableRow(Row().add(itos(i + 1)).add(undoDeque.at(i).text).add(next ? "<- NEXT UNDO" : "", COL_GREEN), w);
        }
        tableLine(w, 3);
    }
    printSub("Redo history");
    if (redoDeque.isEmpty()) {
        msgInfo("The redo history is empty.");
    } else {
        tableHeader(Row().add("No.").add("Action").add("Status"), w);
        for (int i = 0; i < redoDeque.size(); i++) {
            bool next = (i == redoDeque.size() - 1);
            tableRow(Row().add(itos(i + 1)).add(redoDeque.at(i).text).add(next ? "<- NEXT REDO" : "", COL_GREEN), w);
        }
        tableLine(w, 3);
    }
}
// ---- MERGE SORT : sorted device report ----
int reportKey = 1;   // 1 = name, 2 = risk (high first), 3 = IP address
// Function to decide which of two devices comes first in the report
bool comesBefore(int a, int b) {
    Device* x = devById[a];
    Device* y = devById[b];
    if (reportKey == 1) return toLower(x->name) < toLower(y->name);
    if (reportKey == 2) return x->risk > y->risk;
    return x->ipKey < y->ipKey;
}
// Function to sort the devices with Merge Sort (recursion)
void mergeSort(int arr[], int tmp[], int lo, int hi) {
    if (lo >= hi) return;
    int mid = (lo + hi) / 2;
    mergeSort(arr, tmp, lo, mid);          // sort the left half
    mergeSort(arr, tmp, mid + 1, hi);      // sort the right half
    int i = lo, j = mid + 1, k = lo;       // merge the two sorted halves
    while (i <= mid && j <= hi) {
        if (comesBefore(arr[j], arr[i])) tmp[k++] = arr[j++];
        else tmp[k++] = arr[i++];
    }
    while (i <= mid) tmp[k++] = arr[i++];
    while (j <= hi) tmp[k++] = arr[j++];
    for (int t = lo; t <= hi; t++) arr[t] = tmp[t];
}
// Function to generate the sorted device report
void reportUI() {
    printSub("Sorted device report (merge sort)");
    if (devCount == 0) { msgInfo("No devices yet."); return; }
    cout << "  Sort the report by:\n";
    cout << "    1 = Device name (A to Z)\n    2 = Risk score (highest first)\n    3 = IP address\n\n";
    reportKey = readInt("  Select an option : ", 1, 3);
    int arr[MAX_DEVICES], tmp[MAX_DEVICES];
    int n = 0;
    for (Device* d = devHead; d != NULL; d = d->next) arr[n++] = d->id;
    mergeSort(arr, tmp, 0, n - 1);
    cout << "\n";
    const int w[7] = {4, 12, 15, 11, 5, 4, 4};
    tableHeader(Row().add("No.").add("Device").add("IP Address").add("Type").add("Risk").add("Out").add("In"), w);
    for (int i = 0; i < n; i++) {
        Device* d = devById[arr[i]];
        tableRow(Row().add(itos(i + 1)).add(d->name).add(d->ip).add(d->type)
                 .add(itos(d->risk), riskColor(d->risk)).add(itos(outDegree(d->id))).add(itos(inDegree(d->id))), w);
    }
    tableLine(w, 7);
    cout << "\n  Out = connections leaving the device, In = connections entering it.\n";
    cout << "  Total devices: " << n << "    Total connections: " << countLinks() << "\n";
}
// ---- MODULE 2 MENU ----
void module2Menu() {
    while (true) {
        clearScreen();
        printTitle("MODULE 2 : NETWORK TOPOLOGY, UNDO AND REPORTS", COL_CYAN);
        cout << "\n";
        setColor(COL_MAGENTA); cout << "  NETWORK TOPOLOGY\n"; setColor(COL_DEFAULT);
        menuItem("1", "Add connection");
        menuItem("2", "Remove connection");
        menuItem("3", "Display network connections (table)");
        menuItem("4", "Display network map (adjacency lists)");
        menuItem("5", "Reachable devices from a compromised device (BFS)");
        cout << "\n";
        setColor(COL_MAGENTA); cout << "  UNDO, REDO AND REPORTS\n"; setColor(COL_DEFAULT);
        menuItem("6", "Undo last change");
        menuItem("7", "Redo");
        menuItem("8", "Show undo / redo history (deque)");
        menuItem("9", "Sorted device report (merge sort)");
        cout << "\n";
        menuItem("0", "BACK TO MAIN MENU");
        cout << "\n";
        int c = readInt("  Select an option : ", 0, 9);
        if (c == 0) return;
        clearScreen();
        printTitle("MODULE 2 : NETWORK TOPOLOGY, UNDO AND REPORTS", COL_CYAN);
        switch (c) {
            case 1: addLinkUI(); break;
            case 2: removeLinkUI(); break;
            case 3: printSub("Network connections"); showConnectionsTable(); break;
            case 4: printSub("Network map"); showNetworkMap(); break;
            case 5: reachabilityUI(); break;
            case 6: undoUI(); break;
            case 7: redoUI(); break;
            case 8: showHistoryUI(); break;
            case 9: reportUI(); break;
        }
        pauseScreen();
    }
}
// ==================================================
// MODULE 3: ATTACK PATH ANALYSIS
// Data structures : stack, min-heap, graph (from Module 2),
//                   singly linked list (saved attack scenarios, CRUD)
// Algorithms      : recursive DFS with backtracking, Dijkstra's algorithm
// ---- STACK (array based) : holds the attack path being explored ----
struct Stack {
    int data[MAX_DEVICES + 1]; //max device
    int top; //top
    Stack() : top(-1) {}  //top empty
    void push(int x) { data[++top] = x; }  //push data
    int pop() { return data[top--]; } //pop function
    bool isEmpty() const { return top < 0; }// if empty return
    int size() const { return top + 1; } //no. of items
    // stack content as text, bottom to top: Internet -> Firewall -> ...
    string toString(const string& arrow) const {  // converting string to text
        string s;
        for (int i = 0; i <= top; i++) {
            if (i > 0) s += arrow;
            s += devById[data[i]]->name;  //adding name with id
        }
        return s;
    }
};

// ---- MIN-HEAP (array based) : used by Dijkstra. Smallest distance on top.
//A min-heap is a special tree stored in an array. The smallest distance is always at the top.
const int HEAP_CAP = 500; //Maximum 500 entries in the heap.
struct HeapNode {
    int dist;
    int node;
};
struct MinHeap {
    HeapNode a[HEAP_CAP]; //array holds heap
    int size;
    MinHeap() : size(0) {} //starts empty
    bool isEmpty() const { return size == 0; }
    void swapNodes(int i, int j) {
        HeapNode t = a[i];
        a[i] = a[j];
        a[j] = t;
    }
    
    // Function to insert into the min-heap (bubble up) distance and device
    void insert(int d, int n) {
        a[size].dist = d; //distance in first free spot
        a[size].node = n;
        int i = size++; //increment size
        while (i > 0 && a[(i - 1) / 2].dist > a[i].dist) {  //While the entry is not at the top and its parent is bigger, it is in the wrong place.
            swapNodes(i, (i - 1) / 2); //swap with parent
            i = (i - 1) / 2;
        }
    }
    
    // Function to remove the smallest distance from the min-heap (bubble down)
    HeapNode extractMin() {
        HeapNode top = a[0]; //smallest at index 0
        a[0] = a[--size];  //Shrink the heap by 1 and move the last entry to the top to fill the gap
        int i = 0;
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, smallest = i; //Find the left child, the right child, and assume the current one is smallest
            if (l < size && a[l].dist < a[smallest].dist) smallest = l; //if the left child exist and is small then becommes smalles
            if (r < size && a[r].dist < a[smallest].dist) smallest = r;//same for right
            if (smallest == i) break; //heap stops if its already smallest
            swapNodes(i, smallest);// if not then swap
            i = smallest;
        }
        return top;
    }
    //printing heap
    string toString() const { //turns heap into text
        string s = "[";
        for (int i = 0; i < size; i++) {
            if (i > 0) s += ", ";
            s += "(" + itos(a[i].dist) + "," + devById[a[i].node]->name + ")";
        }
        return s + "]";
    }
};

// ---- END POINTS chosen by the user (attacker entry point and target) ----
int attackSrc = -1;//attacker starts
int attackDst = -1; //attacker wants to reach
bool endpointsValid() {
    return attackSrc >= 0 && attackDst >= 0 && devById[attackSrc] != NULL && devById[attackDst] != NULL;//True only if both are chosen and both devices still exist (not deleted).
}
// Function to let the user choose the entry point and the target device
bool chooseEndpoints() {
    if (devCount < 2) { msgErr("You need at least 2 devices. Add devices or load the demo network."); return false; }
    showDevicesTable();
    cout << "\n";
    int s = chooseDevice("Entry point device ID", -1);
    if (s < 0) return false;
    int t = chooseDevice("Target device ID", s);
    if (t < 0) return false;
    attackSrc = s;
    attackDst = t;
    return true;
}
// Function to make sure an entry point and a target are selected
bool ensureEndpoints(bool skipAsk = false) {
    if (endpointsValid()) {
        if (skipAsk) return true;
        printField("Entry point", devById[attackSrc]->name, COL_YELLOW);
        printField("Target", devById[attackDst]->name, COL_YELLOW);
        cout << "\n";
        if (readYesNo("  Use these? (y/n) : ")) return true;
        cout << "\n";
    }
    return chooseEndpoints();
}

// ---- PART 1 : ALL ATTACK PATHS (recursive DFS + backtracking) ----
//  Finds all SIMPLE paths (no device is visited twice in one path).
const int MAX_STORE = 100;     // Only the first 100 paths are saved for display.
const int PATH_CAP = 5000;     // safety limit on the number of paths counted
bool dfsVisited[MAX_DEVICES];   //Marks which devices are already in the current path.
Stack dfsPath;
int dfsTotal = 0;                       // number of paths found
int dfsPass[MAX_DEVICES];               // how many paths pass through each device
bool dfsCapped = false;
bool dfsVerbose = false;
int dfsStep = 0;
int dfsStored = 0;
int dfsStoreLen[MAX_STORE];  //length
int dfsStoreCost[MAX_STORE]; //cost
int dfsStoreNodes[MAX_STORE][MAX_DEVICES];  //The device IDs of each saved path. It is a table: row = path number, column = position in the path.

// Function to print the next devices that the DFS can still visit
string dfsNextOptions(int u) {
    string s;
    for (Edge* e = adj[u]; e != NULL; e = e->next) { //Go through every link of device u, one by one.
        if (!dfsVisited[e->to]) {
            if (!s.empty()) s += ", ";
            s += devById[e->to]->name + "(" + itos(e->cost) + ")"; //Add the neighbour's name and the link cost, like Firewall(3).
        }
    }
    return s.empty() ? "none (dead end or target reached)" : s;
}

// Function to perform Depth First Search with recursion and backtracking
void dfsVisit(int u, int dst, int cost) {
    dfsVisited[u] = true;               // mark the device as visited in this path
    dfsPath.push(u);                    // step forward: push the device on the stack
    if (dfsVerbose) {
        dfsStep++;
        stepHeader(dfsStep, "PUSH", COL_GREEN, devById[u]->name, "total cost so far: " + itos(cost));
        stepField("Stack", dfsPath.toString(" -> "));
        stepField("Visited", dfsPath.toString(", "));
        stepField("Next", dfsNextOptions(u));
    }
    if (u == dst) {                     // base case: reached the target
        dfsTotal++;
        for (int i = 0; i <= dfsPath.top; i++) dfsPass[dfsPath.data[i]]++; //For every device on this path, add 1 to its "paths passing through" counter.
        if (dfsStored < MAX_STORE) { //Save the path only if there is still room
            dfsStoreLen[dfsStored] = dfsPath.size();
            dfsStoreCost[dfsStored] = cost;
            for (int i = 0; i <= dfsPath.top; i++) dfsStoreNodes[dfsStored][i] = dfsPath.data[i];
            dfsStored++;
        }
        if (dfsVerbose) {
            stepBanner("ATTACK PATH " + itos(dfsTotal) + " FOUND  (total cost " + itos(cost) + ")", COL_RED);
            cout << "\n";
        }
    } else {
        if (dfsVerbose) cout << "\n";
        for (Edge* e = adj[u]; e != NULL; e = e->next) {
            if (dfsTotal >= PATH_CAP) { dfsCapped = true; break; }
            if (!dfsVisited[e->to]) dfsVisit(e->to, dst, cost + e->cost);   // recursion
        }
    }
    dfsPath.pop();                      // BACKTRACK: undo the step
    dfsVisited[u] = false;              // the device can be used by another path
    if (dfsVerbose) {
        dfsStep++;
        stepHeader(dfsStep, "POP", COL_YELLOW, devById[u]->name, "backtrack: device unmarked");
        stepField("Stack", dfsPath.isEmpty() ? string("(empty - search finished)") : dfsPath.toString(" -> "));
        cout << "\n";
    }
}
// Function to find all simple paths from src to dst (also counts the paths through each device)
int analyzePaths(int src, int dst, bool verbose) {
    for (int i = 0; i < MAX_DEVICES; i++) { dfsVisited[i] = false; dfsPass[i] = 0; }
    dfsPath = Stack();
    dfsTotal = 0;
    dfsStep = 0;
    dfsStored = 0;
    dfsCapped = false;
    dfsVerbose = verbose;
    dfsVisit(src, dst, 0);
    return dfsTotal;
}
// Function to show all attack paths found by DFS
void allPathsUI(bool skipAsk = false) {
    printSub("All attack paths (recursive DFS)");
    if (countLinks() == 0) { msgErr("The network has no connections. Add connections in Module 2 first."); return; }
    if (!ensureEndpoints(skipAsk)) return;
    bool verbose = readYesNo("  Show every DFS step (push / pop)? (y/n) : ");
    cout << "\n";
    printTag("ANALYZING ATTACK PATHS", COL_YELLOW);
    cout << "\n\n";
    int total = analyzePaths(attackSrc, attackDst, verbose);
    printSub("Attack paths: " + devById[attackSrc]->name + " to " + devById[attackDst]->name);
    if (total == 0) {
        msgOk("No attack path exists. The target cannot be reached from this entry point.");
        return;
    }
    int best = 0;
    for (int i = 1; i < dfsStored; i++)
        if (dfsStoreCost[i] < dfsStoreCost[best]) best = i;
    const int w[4] = {4, 46, 5, 9};
    tableHeader(Row().add("No.").add("Attack path (route)").add("Cost").add("Remark"), w);
    for (int i = 0; i < dfsStored; i++) {
        string route;
        for (int k = 0; k < dfsStoreLen[i]; k++) {
            if (k > 0) route += "->";
            route += devById[dfsStoreNodes[i][k]]->name;
        }
        int col = (i == best) ? COL_GREEN : COL_YELLOW;
        tableRow(Row().add(itos(i + 1)).add(route).add(itos(dfsStoreCost[i]), col).add(i == best ? "EASIEST" : "", COL_GREEN), w);
    }
    tableLine(w, 4);
    cout << "\n";
    msgWarn("Total attack paths found: " + itos(total));
    if (dfsCapped) msgWarn("The search stopped at " + itos(PATH_CAP) + " paths (safety limit).");
    if (total > dfsStored) msgInfo("Only the first " + itos(MAX_STORE) + " paths are listed.");
}
// ---- PART 2 : EASIEST ATTACK PATH (Dijkstra + min-heap) ----
//  Valid because every link difficulty is non-negative (1..10).
// Function to find the lowest-cost attack path using Dijkstra's algorithm
void easiestPathUI(bool skipAsk = false) {
    printSub("Easiest attack path (Dijkstra's algorithm)");
    if (countLinks() == 0) { msgErr("The network has no connections. Add connections in Module 2 first."); return; }
    if (!ensureEndpoints(skipAsk)) return;
    bool verbose = readYesNo("  Show every Dijkstra step? (y/n) : ");
    int src = attackSrc, dst = attackDst;
    int dist[MAX_DEVICES], parent[MAX_DEVICES];
    bool done[MAX_DEVICES];
    int order[MAX_DEVICES];            // devices in the order they were finalized (visited)
    int orderCount = 0;
    for (int i = 0; i < MAX_DEVICES; i++) { dist[i] = INF; parent[i] = -1; done[i] = false; }
    MinHeap heap;
    dist[src] = 0;
    heap.insert(0, src);
    cout << "\n";
    printTag("ANALYZING ATTACK PATHS", COL_YELLOW);
    cout << "\n\n";
    int step = 0;
    if (verbose) {
        stepHeader(0, "START", COL_CYAN, devById[src]->name, "entry point, distance 0");
        stepField("Heap", heap.toString());
        cout << "\n";
    }
    while (!heap.isEmpty()) {
        HeapNode cur = heap.extractMin();            // closest unvisited device
        int u = cur.node;
        if (done[u]) continue;                       // skip outdated heap entries
        done[u] = true;
        order[orderCount++] = u;
        if (verbose) {
            step++;
            stepHeader(step, "POP", COL_YELLOW, devById[u]->name, "shortest distance = " + itos(dist[u]));
            string vis;
            for (int k = 0; k < orderCount; k++) { if (k > 0) vis += ", "; vis += devById[order[k]]->name; }
            stepField("Visited", vis);
        }
        bool relaxedAny = false;
        for (Edge* e = adj[u]; e != NULL; e = e->next) {
            int v = e->to;
            int nd = dist[u] + e->cost;
            if (nd < dist[v]) {                      // relaxation: a cheaper route was found
                if (verbose) {
                    if (dist[v] == INF) stepField("PUSH", padRight(devById[v]->name, 10) + " distance " + itos(nd), COL_GREEN);
                    else stepField("UPDATE", padRight(devById[v]->name, 10) + " distance " + itos(dist[v]) + " -> " + itos(nd), COL_GREEN);
                }
                dist[v] = nd;
                parent[v] = u;
                heap.insert(nd, v);
                relaxedAny = true;
            }
        }
        if (verbose) {
            if (!relaxedAny) stepField("Relax", "no cheaper route found", COL_GREY);
            stepField("Heap", heap.toString());
            cout << "\n";
        }
    }
    printSub("Distance table");
    const int w[3] = {14, 19, 16};
    tableHeader(Row().add("Device").add("Distance from entry").add("Previous device"), w);
    for (Device* d = devHead; d != NULL; d = d->next) {
        bool reach = (dist[d->id] != INF);
        tableRow(Row().add(d->name).add(reach ? itos(dist[d->id]) : "unreachable", reach ? COL_DEFAULT : COL_GREEN)
                 .add(parent[d->id] >= 0 ? devById[parent[d->id]]->name : "-"), w);
    }
    tableLine(w, 3);
    printSub("Final result");
    if (dist[dst] == INF) {
        msgOk("No attack path exists. The target cannot be reached from this entry point.");
        return;
    }
    Stack s;                                          // rebuild the path using the parent array
    for (int v = dst; v != -1; v = parent[v]) s.push(v);
    cout << "  EASIEST ATTACK PATH:\n\n  ";
    setColor(COL_GREEN);
    int prev = -1;
    while (!s.isEmpty()) {
        int v = s.pop();
        if (prev != -1) cout << " -(" << getEdgeCost(prev, v) << ")-> ";
        cout << devById[v]->name;
        prev = v;
    }
    setColor(COL_DEFAULT);
    cout << "\n\n";
    printField("Total cost", itos(dist[dst]), COL_RED);
    cout << "  (a lower cost means an easier route for the attacker)\n";
}
// ---- SAVED ATTACK SCENARIOS : CRUD (Create, Read, Update, Delete) ----
//  A scenario remembers a name, an entry point, a target and a note.
//  Stored in a singly linked list.
struct Scenario {
    int sid;
    string name;
    string note;
    int src;
    int dst;
    Scenario* next;
};
Scenario* scenHead = NULL;
int scenCount = 0;
int scenNextId = 1;
Scenario* scenFind(int sid) {
    for (Scenario* s = scenHead; s != NULL; s = s->next)
        if (s->sid == sid) return s;
    return NULL;
}
Scenario* scenFindByName(const string& name, int exceptSid) {
    string want = toLower(name);
    for (Scenario* s = scenHead; s != NULL; s = s->next)
        if (s->sid != exceptSid && toLower(s->name) == want) return s;
    return NULL;
}
// Function to create a new scenario (CREATE)
Scenario* scenarioAdd(const string& name, const string& note, int src, int dst) {
    Scenario* n = new Scenario;
    n->sid = scenNextId++;
    n->name = name;
    n->note = note;
    n->src = src;
    n->dst = dst;
    n->next = NULL;
    if (scenHead == NULL) {
        scenHead = n;
    } else {
        Scenario* t = scenHead;
        while (t->next != NULL) t = t->next;
        t->next = n;
    }
    scenCount++;
    return n;
}
// Function to delete a scenario (DELETE)
bool scenarioDelete(int sid) {
    Scenario* prev = NULL;
    for (Scenario* s = scenHead; s != NULL; prev = s, s = s->next) {
        if (s->sid == sid) {
            if (prev == NULL) scenHead = s->next;
            else prev->next = s->next;
            delete s;
            scenCount--;
            return true;
        }
    }
    return false;
}
void scenarioClear() {
    while (scenHead != NULL) scenarioDelete(scenHead->sid);
    scenNextId = 1;
}
bool scenarioValid(const Scenario* s) {
    return devById[s->src] != NULL && devById[s->dst] != NULL;
}
string deviceNameOrMissing(int id) {
    return devById[id] != NULL ? devById[id]->name : string("(deleted)");
}
// Function to list all scenarios in a table (READ)
const int SCEN_W[5] = {3, 16, 10, 10, 20};
void listScenarios() {
    if (scenCount == 0) {
        msgInfo("No saved scenarios yet. Choose Create to add one.");
        return;
    }
    tableHeader(Row().add("ID").add("Scenario").add("Entry").add("Target").add("Note"), SCEN_W);
    for (Scenario* s = scenHead; s != NULL; s = s->next) {
        tableRow(Row().add(itos(s->sid)).add(s->name)
                 .add(deviceNameOrMissing(s->src), devById[s->src] != NULL ? COL_DEFAULT : COL_RED)
                 .add(deviceNameOrMissing(s->dst), devById[s->dst] != NULL ? COL_DEFAULT : COL_RED)
                 .add(s->note), SCEN_W);
    }
    tableLine(SCEN_W, 5);
}
// ask for a scenario id; returns NULL if cancelled
Scenario* chooseScenario(const string& prompt) {
    while (true) {
        string line = readLine("  " + padRight(prompt, 22) + ": ");
        if (line.empty()) return NULL;
        int v = 0;
        Scenario* s = NULL;
        if (parseInt(line, v)) s = scenFind(v);
        if (s == NULL) { msgErr("No scenario with that ID. (Press Enter to cancel)"); continue; }
        return s;
    }
}
void createScenarioUI() {
    printSub("Create attack scenario");
    if (devCount < 2) { msgErr("You need at least 2 devices to create a scenario."); return; }
    string name;
    while (true) {
        name = readLine("  Enter Scenario Name : ");
        if (name.empty()) { msgErr("Name cannot be empty."); continue; }
        if (scenFindByName(name, -1) != NULL) { msgErr("A scenario with this name already exists."); continue; }
        break;
    }
    cout << "\n";
    showDevicesTable();
    cout << "\n";
    int s = chooseDevice("Entry point device ID", -1);
    if (s < 0) { msgInfo("Cancelled."); return; }
    int t = chooseDevice("Target device ID", s);
    if (t < 0) { msgInfo("Cancelled."); return; }
    string note = readLine("  Note (optional)     : ");
    Scenario* n = scenarioAdd(name, note, s, t);
    cout << "\n";
    msgOk("Scenario #" + itos(n->sid) + " created: " + name + " (" + devById[s]->name + " -> " + devById[t]->name + ").");
}
void readScenariosUI() {
    printSub("Saved attack scenarios");
    listScenarios();
    if (scenCount > 0) cout << "\n  Total scenarios: " << scenCount << "\n";
}
void updateScenarioUI() {
    printSub("Update attack scenario");
    if (scenCount == 0) { msgInfo("No saved scenarios yet."); return; }
    listScenarios();
    cout << "\n";
    Scenario* sc = chooseScenario("Scenario ID to update");
    if (sc == NULL) return;
    msgInfo("Press Enter to keep the current value.");
    cout << "\n";
    while (true) {
        string name = readLine("  New Name [" + sc->name + "] : ");
        if (name.empty()) break;
        if (scenFindByName(name, sc->sid) != NULL) { msgErr("A scenario with this name already exists."); continue; }
        sc->name = name;
        break;
    }
    if (readYesNo("  Change the entry point and target? (y/n) : ")) {
        if (devCount < 2) {
            msgErr("You need at least 2 devices.");
        } else {
            cout << "\n";
            showDevicesTable();
            cout << "\n";
            int s = chooseDevice("New entry point ID", -1);
            if (s >= 0) {
                int t = chooseDevice("New target ID", s);
                if (t >= 0) { sc->src = s; sc->dst = t; }
            }
        }
    }
    string note = readLine("  New Note (Enter = keep, - = clear) : ");
    if (note == "-") sc->note = "";
    else if (!note.empty()) sc->note = note;
    cout << "\n";
    msgOk("Scenario #" + itos(sc->sid) + " updated successfully!");
}
void deleteScenarioUI() {
    printSub("Delete attack scenario");
    if (scenCount == 0) { msgInfo("No saved scenarios yet."); return; }
    listScenarios();
    cout << "\n";
    Scenario* sc = chooseScenario("Scenario ID to delete");
    if (sc == NULL) return;
    if (!readYesNo("  Delete scenario \"" + sc->name + "\"? (y/n) : ")) { msgInfo("Cancelled."); return; }
    string name = sc->name;
    scenarioDelete(sc->sid);
    msgOk("Scenario \"" + name + "\" deleted successfully!");
}
void runScenarioUI() {
    printSub("Run a saved scenario");
    if (scenCount == 0) { msgInfo("No saved scenarios yet. Choose Create to add one."); return; }
    listScenarios();
    cout << "\n";
    Scenario* sc = chooseScenario("Scenario ID to run");
    if (sc == NULL) return;
    if (!scenarioValid(sc)) {
        msgErr("This scenario uses a device that was deleted. Update the scenario first.");
        return;
    }
    attackSrc = sc->src;
    attackDst = sc->dst;
    cout << "\n";
    msgOk("Running scenario: " + sc->name + " (" + devById[attackSrc]->name + " -> " + devById[attackDst]->name + ")");
    allPathsUI(true);
    cout << "\n";
    easiestPathUI(true);
}
// ---- MODULE 3 MENU ----
void module3Menu() {
    while (true) {
        clearScreen();
        printTitle("MODULE 3 : ATTACK PATH ANALYSIS", COL_CYAN);
        if (endpointsValid()) {
            cout << "\n";
            printField("Entry point", devById[attackSrc]->name, COL_YELLOW);
            printField("Target", devById[attackDst]->name, COL_YELLOW);
        }
        cout << "\n";
        setColor(COL_MAGENTA); cout << "  ATTACK PATH ANALYSIS\n"; setColor(COL_DEFAULT);
        menuItem("1", "Choose entry point and target");
        menuItem("2", "Find ALL attack paths (recursive DFS)");
        menuItem("3", "Find the EASIEST attack path (Dijkstra)");
        cout << "\n";
        setColor(COL_MAGENTA); cout << "  SAVED ATTACK SCENARIOS (CRUD)\n"; setColor(COL_DEFAULT);
        menuItem("4", "Create a scenario");
        menuItem("5", "Read (list) scenarios");
        menuItem("6", "Update a scenario");
        menuItem("7", "Delete a scenario");
        menuItem("8", "Run a saved scenario");
        cout << "\n";
        menuItem("0", "BACK TO MAIN MENU");
        cout << "\n";
        int c = readInt("  Select an option : ", 0, 8);
        if (c == 0) return;
        clearScreen();
        printTitle("MODULE 3 : ATTACK PATH ANALYSIS", COL_CYAN);
        switch (c) {
            case 1:
                printSub("Choose entry point and target");
                if (chooseEndpoints()) {
                    cout << "\n";
                    msgOk("Entry point: " + devById[attackSrc]->name + "   Target: " + devById[attackDst]->name);
                }
                break;
            case 2: allPathsUI(); break;
            case 3: easiestPathUI(); break;
            case 4: createScenarioUI(); break;
            case 5: readScenariosUI(); break;
            case 6: updateScenarioUI(); break;
            case 7: deleteScenarioUI(); break;
            case 8: runScenarioUI(); break;
        }
        pauseScreen();
    }
}
// ==================================================
// MODULE 4: RISK RANKING AND PATCH ADVICE
// Data structures : max-heap, array (vector)
// Algorithms      : heap sort, heap insertion, extract maximum
// This module is built on the heap code written by Hafiza Hina
// (MaxHeap class, heapify, heap sort, tree and array display).
// It now reads the REAL devices of Module 1 and the REAL attack paths of Module 3.
// Device information stored in the heap
struct RiskDevice {
    int id;          // device id shared with Module 1
    string name;
    int risk;        // risk score 1..10
    int blocked;     // number of attack paths that pass through this device
};
// Max Heap
class MaxHeap {
public:
    vector<RiskDevice> heap;
    // Heapify: maintain max heap
    void heapify(int i) {
        int size = (int)heap.size();
        int largest = i;
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        if (left < size && heap[left].risk > heap[largest].risk)
            largest = left;
        if (right < size && heap[right].risk > heap[largest].risk)
            largest = right;
        if (largest != i) {
            swap(heap[i], heap[largest]);
            heapify(largest);
        }
    }
    // Insert device
    void insert(RiskDevice d) {
        heap.push_back(d);
        int i = (int)heap.size() - 1;
        while (i > 0 &&
               heap[(i - 1) / 2].risk < heap[i].risk) {
            swap(heap[i], heap[(i - 1) / 2]);
            i = (i - 1) / 2;
        }
    }
    // Extract maximum risk device
    RiskDevice extractMax() {
        RiskDevice maxDevice = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty())
            heapify(0);
        return maxDevice;
    }
    // Display heap as array (in a table)
    void showArray() {
        const int w[4] = {6, 16, 6, 8};
        tableHeader(Row().add("Index").add("Device").add("Risk").add("Parent"), w);
        for (int i = 0; i < (int)heap.size(); i++) {
            string parent = (i == 0) ? "root" : itos((i - 1) / 2);
            tableRow(Row().add(itos(i)).add(heap[i].name)
                     .add(itos(heap[i].risk), riskColor(heap[i].risk)).add(parent), w);
        }
        tableLine(w, 4);
    }
    // Display heap as tree (sideways: the root is on the left)
    void showTree(int i, int space) {
        if (i >= (int)heap.size())
            return;
        space += 8;
        showTree(2 * i + 2, space);       // right child is printed above
        cout << "  ";
        for (int j = 8; j < space; j++)
            cout << " ";
        setColor(riskColor(heap[i].risk));
        cout << heap[i].name << "(" << heap[i].risk << ")" << endl;
        setColor(COL_DEFAULT);
        showTree(2 * i + 1, space);       // left child is printed below
    }
    void displayTree() {
        cout << "  Sideways tree: the root is on the left, the right child is above its parent.\n\n";
        showTree(0, 0);
    }
    // Get a copy of heap
    vector<RiskDevice> getDevices() {
        return heap;
    }
};
// Heap sort
void heapifySort(vector<RiskDevice>& a, int n, int i) {
    int largest = i;
    int l = 2 * i + 1;
    int r = 2 * i + 2;
    if (l < n && a[l].risk > a[largest].risk)
        largest = l;
    if (r < n && a[r].risk > a[largest].risk)
        largest = r;
    if (largest != i) {
        swap(a[i], a[largest]);
        heapifySort(a, n, largest);
    }
}
// Function to sort the devices with Heap Sort (the result is in ascending order of risk)
void heapSort(vector<RiskDevice>& a) {
    int n = (int)a.size();
    // Build max heap
    for (int i = n / 2 - 1; i >= 0; i--)
        heapifySort(a, n, i);
    // Sort
    for (int i = n - 1; i > 0; i--) {
        swap(a[0], a[i]);
        heapifySort(a, i, 0);
    }
}
// ---- Connection with the other modules ----
int riskTotalPaths = -1;   // number of attack paths used for the counts (-1 = not available)
// Function to build the max-heap from the real devices of Module 1.
// If an entry point and a target are selected (Module 3), the number of attack paths through
// every device is calculated with the DFS of Module 3.
void buildRiskHeap(MaxHeap& h) {
    riskTotalPaths = -1;
    bool haveCounts = false;
    if (endpointsValid() && countLinks() > 0) {
        riskTotalPaths = analyzePaths(attackSrc, attackDst, false);
        haveCounts = true;
    }
    for (Device* d = devHead; d != NULL; d = d->next) {
        RiskDevice r;
        r.id = d->id;
        r.name = d->name;
        r.risk = d->risk;
        r.blocked = haveCounts ? dfsPass[d->id] : 0;
        h.insert(r);
    }
}
string pathsText(const RiskDevice& r) {
    if (riskTotalPaths < 0) return "-";
    return itos(r.blocked) + " of " + itos(riskTotalPaths);
}
// ---- RISK RANKING ----
// Function to show the devices ranked from the highest risk to the lowest risk
void showRanking(const vector<RiskDevice>& ascending) {
    const int w[5] = {5, 16, 16, 6, 12};
    tableHeader(Row().add("Rank").add("Device").add("IP Address").add("Risk").add("Attack paths"), w);
    int rank = 1;
    for (int i = (int)ascending.size() - 1; i >= 0; i--, rank++) {
        const RiskDevice& r = ascending[i];
        tableRow(Row().add("#" + itos(rank)).add(r.name).add(devById[r.id]->ip)
                 .add(itos(r.risk), riskColor(r.risk)).add(pathsText(r)), w);
    }
    tableLine(w, 5);
}
// Function to rank the devices by risk (max-heap and heap sort)
void riskRankingUI() {
    printSub("Risk ranking (max-heap + heap sort)");
    if (devCount == 0) { msgErr("No devices available! Add devices in Module 1 first."); return; }
    MaxHeap h;
    buildRiskHeap(h);
    cout << "  Step 1: every device is inserted into a MAX-HEAP (highest risk on top)\n\n";
    h.showArray();
    vector<RiskDevice> sorted = h.getDevices();
    heapSort(sorted);
    cout << "\n  Step 2: HEAP SORT arranges the devices (the final ranking is shown below)\n";
    printSub("Devices ranked by risk");
    showRanking(sorted);
    cout << "\n";
    if (riskTotalPaths < 0)
        msgInfo("Select an entry point and a target in Module 3 to see the attack paths of each device.");
    else
        msgInfo("Attack paths = how many of the " + itos(riskTotalPaths) + " attack paths pass through the device.");
    printTag("RISK ASSESSMENT COMPLETE", COL_GREEN);
    cout << "\n";
}
// ---- PATCH ADVICE ----
//  Count how many simple attack paths contain each intermediate device.
//  The entry point and the target are not patch candidates.
//  Ties are broken by the higher risk score.
// Function to decide if device x is a better patch choice than device y
bool betterPatch(const RiskDevice& x, const RiskDevice& y) {
    if (x.blocked != y.blocked) return x.blocked > y.blocked;
    return x.risk > y.risk;
}
// Function to recommend the device that should be patched first
void recommendPatch(vector<RiskDevice> a, int totalPaths) {
    if (a.empty()) {
        msgErr("No devices available!");
        return;
    }
    // keep only the intermediate devices that are on at least one attack path
    vector<RiskDevice> candidates;
    for (int i = 0; i < (int)a.size(); i++) {
        if (a[i].id == attackSrc || a[i].id == attackDst) continue;
        if (a[i].blocked > 0) candidates.push_back(a[i]);
    }
    if (candidates.empty()) {
        msgInfo("No intermediate device is on an attack path (the target is reached directly). Nothing to recommend.");
        return;
    }
    // find the best device: most attack paths, then the higher risk score
    int best = 0;
    for (int i = 1; i < (int)candidates.size(); i++) {
        if (betterPatch(candidates[i], candidates[best]))
            best = i;
    }
    RiskDevice chosen = candidates[best];
    // sort the candidates for the table (selection sort with the same rule)
    for (int i = 0; i < (int)candidates.size() - 1; i++) {
        int pick = i;
        for (int j = i + 1; j < (int)candidates.size(); j++)
            if (betterPatch(candidates[j], candidates[pick])) pick = j;
        swap(candidates[i], candidates[pick]);
    }
    const int w[5] = {8, 14, 13, 9, 5};
    tableHeader(Row().add("Priority").add("Device").add("Attack paths").add("Blocked").add("Risk"), w);
    for (int i = 0; i < (int)candidates.size(); i++) {
        const RiskDevice& r = candidates[i];
        int col = (i == 0) ? COL_GREEN : COL_DEFAULT;
        tableRow(Row().add("#" + itos(i + 1), col).add(r.name, col).add(itos(r.blocked) + " of " + itos(totalPaths), col)
                 .add(itos(r.blocked * 100 / totalPaths) + "%", col).add(itos(r.risk), riskColor(r.risk)), w);
    }
    tableLine(w, 5);
    cout << "\n";
    printTag("PATCH RECOMMENDATION GENERATED", COL_GREEN);
    cout << "\n\n";
    setColor(COL_GREEN);
    cout << "  Recommended Device to Patch First:\n\n";
    setColor(COL_DEFAULT);
    printField("Device", chosen.name, COL_GREEN);
    printField("Blocked attack paths", itos(chosen.blocked) + " of " + itos(totalPaths), COL_GREEN);
    printField("Risk score", itos(chosen.risk), riskColor(chosen.risk));
    cout << "\n";
    if (chosen.blocked == totalPaths)
        msgInfo(chosen.name + " is on every attack path, so fixing it stops all of them.");
}
// Function to prepare and show the patch recommendation
void patchAdviceUI() {
    printSub("Patch recommendation");
    if (devCount == 0) { msgErr("No devices available! Add devices in Module 1 first."); return; }
    if (countLinks() == 0) { msgErr("The network has no connections. Add connections in Module 2 first."); return; }
    if (!ensureEndpoints()) return;
    MaxHeap h;
    buildRiskHeap(h);
    cout << "\n";
    printTag("ANALYZING ATTACK PATHS", COL_YELLOW);
    cout << "\n\n";
    if (riskTotalPaths == 0) {
        msgOk("No attack path exists from " + devById[attackSrc]->name + " to " + devById[attackDst]->name + ". Nothing to patch.");
        return;
    }
    printField("Entry point", devById[attackSrc]->name, COL_YELLOW);
    printField("Target", devById[attackDst]->name, COL_YELLOW);
    printField("Attack paths found", itos(riskTotalPaths) + (dfsCapped ? " (limit reached)" : ""), COL_YELLOW);
    cout << "\n";
    recommendPatch(h.getDevices(), riskTotalPaths);
}
// Function to display the heap as a tree
void heapTreeUI() {
    printSub("Max-heap as a tree");
    if (devCount == 0) { msgErr("Heap is empty! Add devices in Module 1 first."); return; }
    MaxHeap h;
    buildRiskHeap(h);
    h.displayTree();
}
// Function to display the heap as an array
void heapArrayUI() {
    printSub("Max-heap as an array");
    if (devCount == 0) { msgErr("Heap is empty! Add devices in Module 1 first."); return; }
    MaxHeap h;
    buildRiskHeap(h);
    h.showArray();
}
// Function to extract the device with the maximum risk
void extractMaxUI() {
    printSub("Extract maximum risk device");
    if (devCount == 0) { msgErr("Heap is empty! Add devices in Module 1 first."); return; }
    MaxHeap h;
    buildRiskHeap(h);
    cout << "  Heap BEFORE extraction:\n\n";
    h.showArray();
    RiskDevice d = h.extractMax();
    cout << "\n";
    setColor(COL_GREEN);
    cout << "  Extracted: " << d.name << " | Risk: " << d.risk << "\n";
    setColor(COL_DEFAULT);
    cout << "\n  Heap AFTER extraction (the last device moved to the root and was heapified):\n\n";
    if (h.heap.empty()) msgInfo("The heap is now empty.");
    else h.showArray();
    cout << "\n";
    msgInfo("Only the heap copy changed. The devices of the network were not removed.");
}
// ---- MODULE 4 MENU ----
void module4Menu() {
    while (true) {
        clearScreen();
        printTitle("MODULE 4 : RISK RANKING AND PATCH RECOMMENDATIONS", COL_CYAN);
        cout << "\n";
        menuItem("1", "Add device (opens the registration of Module 1)");
        menuItem("2", "Rank devices by risk (max-heap + heap sort)");
        menuItem("3", "Recommend the device to patch first");
        menuItem("4", "Display heap as a tree");
        menuItem("5", "Display heap as an array");
        menuItem("6", "Extract the maximum risk device");
        cout << "\n";
        menuItem("0", "BACK TO MAIN MENU");
        cout << "\n";
        int c = readInt("  Select an option : ", 0, 6);
        if (c == 0) return;
        clearScreen();
        printTitle("MODULE 4 : RISK RANKING AND PATCH RECOMMENDATIONS", COL_CYAN);
        switch (c) {
            case 1: addDeviceUI(); break;
            case 2: riskRankingUI(); break;
            case 3: patchAdviceUI(); break;
            case 4: heapTreeUI(); break;
            case 5: heapArrayUI(); break;
            case 6: extractMaxUI(); break;
        }
        pauseScreen();
    }
}
// ==================================================
// MAIN PROGRAM: welcome screen, main menu, project information and demo data
// DEVELOPED BY: HAFIZA HINA
// ==================================================
// ---- RESET AND DEMO DATA ----
// Function to delete the whole scan history (and restart the scan numbers)
void clearScanHistory() {
    while (histHead != NULL) {
        HistNode* h = histHead;
        histHead = h->next;
        delete h;
    }
    histTail = NULL;
    histCount = 0;
    scanCounter = 0;
}
// Function to remove every device, connection, scenario and history entry
void resetNetwork() {
    while (devHead != NULL) {
        int id = devHead->id;
        graphRemoveLinksOf(id);
        deleteDeviceRaw(id);
    }
    undoDeque.clear();
    redoDeque.clear();
    scenarioClear();
    while (qCount > 0) dequeueScan();
    clearScanHistory();
    attackSrc = -1;
    attackDst = -1;
}
// Function to load the demo network (7 devices, 7 connections, 2 scenarios)
void loadDemoNetwork() {
    resetNetwork();
    const char* names[7] = {"Internet", "Firewall", "WebSrv", "VPN", "AppSrv", "AdminPC", "Database"};
    const char* ips[7]   = {"172.16.0.1", "10.0.0.1", "192.168.1.10", "10.0.0.5", "192.168.1.20", "172.16.5.15", "10.0.3.30"};
    const char* types[7] = {"External", "Firewall", "Server", "Router", "Server", "Workstation", "Database"};
    int risks[7]         = {1, 3, 5, 6, 7, 8, 9};
    for (int i = 0; i < 7; i++) {
        DevData d;
        d.name = names[i];
        d.ip = ips[i];
        d.type = types[i];
        d.risk = risks[i];
        addDeviceRaw(i, d);
    }
    // from, to, difficulty
    addEdgeRaw(0, 1, 2);   // Internet -> Firewall
    addEdgeRaw(1, 2, 5);   // Firewall -> WebSrv
    addEdgeRaw(1, 3, 7);   // Firewall -> VPN
    addEdgeRaw(2, 4, 4);   // WebSrv   -> AppSrv
    addEdgeRaw(3, 5, 6);   // VPN      -> AdminPC
    addEdgeRaw(4, 6, 8);   // AppSrv   -> Database
    addEdgeRaw(5, 6, 3);   // AdminPC  -> Database
    scenarioAdd("Data-theft", "Attacker wants the customer database", 0, 6);
    scenarioAdd("Admin-takeover", "Attacker wants the admin computer", 0, 5);
}
// Function to print a centered line
void printCentered(const string& text, int color) {
    int pad = (SCREEN_W - (int)text.size()) / 2;
    if (pad < 0) pad = 0;
    printRepeat(' ', pad);
    setColor(color);
    cout << text << "\n";
    setColor(COL_DEFAULT);
}
// ---- FRAME: a bordered panel that is centered in the console window ----
int BOX_W = 74;                  // total width of the frame (can change per screen)
int BOX_IN = BOX_W - 2;          // width inside the frame
void setBoxWidth(int w) {
    BOX_W = w;
    BOX_IN = w - 2;
}
int boxMargin = 0;                 // spaces on the left, so the frame is centered
int boxColor = COL_CYAN;           // colour of the frame lines
// Function to calculate the left margin that centers the frame
void centerBox() {
    boxMargin = (getConsoleWidth() - BOX_W) / 2;
    if (boxMargin < 0) boxMargin = 0;
}
// Function to print a horizontal border of the frame
void boxBorder(char ch) {
    printRepeat(' ', boxMargin);
    setColor(boxColor);
    cout << "+";
    printRepeat(ch, BOX_IN);
    cout << "+\n";
    setColor(COL_DEFAULT);
}
// start and end of one line inside the frame
void boxBegin() {
    printRepeat(' ', boxMargin);
    setColor(boxColor);
    cout << "|";
    setColor(COL_DEFAULT);
}
void boxEnd() {
    setColor(boxColor);
    cout << "|\n";
    setColor(COL_DEFAULT);
}
void boxBlank() {
    boxBegin();
    printRepeat(' ', BOX_IN);
    boxEnd();
}
// Function to print a thin dotted separator inside the frame
void boxDots() {
    boxBegin();
    printRepeat(' ', 5);
    setColor(COL_GREY);
    printRepeat('.', BOX_IN - 10);
    setColor(COL_DEFAULT);
    printRepeat(' ', 5);
    boxEnd();
}
// Function to print a text in the center of the frame
void boxCenter(const string& text, int color) {
    int left = (BOX_IN - (int)text.size()) / 2;
    int right = BOX_IN - left - (int)text.size();
    boxBegin();
    printRepeat(' ', left);
    setColor(color);
    cout << text;
    setColor(COL_DEFAULT);
    printRepeat(' ', right);
    boxEnd();
}
// Function to print a heading bar: the text sits on a bright bar that fills the frame
void boxBar(const string& text, int color) {
    int left = (BOX_IN - (int)text.size()) / 2;
    int right = BOX_IN - left - (int)text.size();
    boxBegin();
    setChip(color);
    printRepeat(' ', left);
    cout << text;
    printRepeat(' ', right);
    setColor(COL_DEFAULT);      // reset BEFORE the border so the bar stops at the frame
    boxEnd();
}
// Function to print one row of big block letters: every '#' becomes a solid coloured block
void boxBlocks(const string& row, int width, int color) {
    string r = padRight(row, width);
    int total = width * 2;                 // every letter cell is 2 characters wide
    int left = (BOX_IN - total) / 2;
    int right = BOX_IN - left - total;
    boxBegin();
    printRepeat(' ', left);
    for (size_t i = 0; i < r.size(); i++) {
        if (r[i] == '#') setChip(color); else setColor(COL_DEFAULT);
        cout << "  ";
    }
    setColor(COL_DEFAULT);
    printRepeat(' ', right);
    boxEnd();
}
// Function to print several colored pieces on one centered line
void boxCenterRow(const Row& r, int gap) {
    int total = gap * (r.n - 1);
    for (int i = 0; i < r.n; i++) total += (int)r.cell[i].size();
    int left = (BOX_IN - total) / 2;
    int right = BOX_IN - left - total;
    boxBegin();
    printRepeat(' ', left);
    for (int i = 0; i < r.n; i++) {
        setColor(r.color[i]);
        cout << r.cell[i];
        setColor(COL_DEFAULT);
        if (i < r.n - 1) printRepeat(' ', gap);
    }
    printRepeat(' ', right);
    boxEnd();
}
// Function to print a two-column line (the block of columns is centered)
void boxColumns(const string& a, int colorA, const string& b, int colorB) {
    const int colA = 18, colB = 44;
    int indent = (BOX_IN - colA - colB) / 2;
    boxBegin();
    printRepeat(' ', indent);
    setColor(colorA);
    cout << padRight(a, colA);
    setColor(colorB);
    cout << padRight(b, colB);
    setColor(COL_DEFAULT);
    printRepeat(' ', BOX_IN - indent - colA - colB);
    boxEnd();
}
// Function to print a heading bar with its own text colour (side = free space left and right of the bar)
void boxHeading(const string& text, int bg, int fg, int side = 0) {
    int width = BOX_IN - 2 * side;
    int left = (width - (int)text.size()) / 2;
    int right = width - left - (int)text.size();
    boxBegin();
    printRepeat(' ', side);
    setBar(bg, fg);
    printRepeat(' ', left);
    cout << text;
    printRepeat(' ', right);
    setColor(COL_DEFAULT);
    printRepeat(' ', side);
    boxEnd();
}

// Function to print small highlighted labels on one centered line (every label is a coloured chip)
void boxChipRow(const Row& r, int gap) {
    int total = gap * (r.n - 1);
    for (int i = 0; i < r.n; i++) total += (int)r.cell[i].size() + 2;
    int left = (BOX_IN - total) / 2;
    int right = BOX_IN - left - total;
    boxBegin();
    printRepeat(' ', left);
    for (int i = 0; i < r.n; i++) {
        setChip(r.color[i]);
        cout << " " << r.cell[i] << " ";
        setColor(COL_DEFAULT);
        if (i < r.n - 1) printRepeat(' ', gap);
    }
    printRepeat(' ', right);
    boxEnd();
}
// ---- MAIN MENU TEXT STYLES (only text colours, no background colours) ----
// Function to put a space between the letters ("MENU" -> "M E N U"): looks bigger on the console
string spaceOut(const string& s) {
    string r = "";
    for (size_t i = 0; i < s.size(); i++) {
        r += s[i];
        if (i + 1 < s.size()) r += ' ';
    }
    return r;
}
// Function to use the spaced text only if it fits in the given width (otherwise the normal text)
string spaceIfFits(const string& s, int maxWidth) {
    string t = spaceOut(s);
    if ((int)t.size() <= maxWidth) return t;
    return s;
}
// Function to print one menu option:  [1]   TITLE   (no background colour)
// All options start at the same column (indent), so the numbers and the titles line up.
void boxMenuLine(const string& key, const string& title, int color, int keyColor, int indent, int titleW) {
    boxBegin();
    printRepeat(' ', indent);
    setColor(keyColor);
    cout << "[" << key << "]   ";
    setColor(color);
    cout << padRight(title, titleW);
    setColor(COL_DEFAULT);
    printRepeat(' ', BOX_IN - indent - 6 - titleW);
    boxEnd();
}

// Function to show a loading bar inside the frame (red -> yellow -> green)
void boxLoading(bool animate = true) {
    const string before = "Initializing security modules  [";
    const int barLength = 30;
    int total = (int)before.size() + barLength + 6;     // 6 = "] 100%"
    int left = (BOX_IN - total) / 2;
    int right = BOX_IN - left - total;
    boxBegin();
    printRepeat(' ', left);
    setColor(COL_WHITE);
    cout << before;
    for (int i = 0; i < barLength; i++) {
        if (i < barLength / 3) setColor(COL_STEEL);
        else if (i < 2 * barLength / 3) setColor(COL_CYAN);
        else setColor(COL_WHITE);
        cout << "#";
        cout.flush();
        if (animate) delayMs(25);
    }
    setColor(COL_WHITE);
    cout << "] ";
    setColor(COL_CYAN);
    cout << "100%";
    setColor(COL_DEFAULT);
    printRepeat(' ', right);
    boxEnd();
}
// ---- SCREEN 1 : WELCOME SCREEN ----
// Function to draw the welcome screen once (animate = false: no loading animation)
void drawWelcomeScreen(bool animate) {
    // NSMS in a clean 6-row block font (one letter = 6 columns, every dot is a solid block)
    const char* banner[6] = {
        "#    #  ####  #    #  #### ",
        "##   # #    # ##  ## #    #",
        "# #  # #      # ## # #     ",
        "#  # #  ####  #    #  #### ",
        "#   ##      # #    #      #",
        "#    #  ####  #    #  #### ",
    };
    // cyan on top, steel blue at the bottom
    const int bannerColor[6] = {COL_CYAN, COL_CYAN, COL_CYAN, COL_STEEL, COL_STEEL, COL_STEEL};

    int w = getConsoleWidth() - 6;
    if (w > 84) w = 84;
    if (w < 74) w = 74;
    setBoxWidth(w);
    centerBox();
    boxColor = COL_CYAN;
    clearScreen();
    int top = (getConsoleHeight() - 30) / 2;   // free rows above the screen (vertical centering)
    if (top < 0) top = 0;
    if (top > 4) top = 4;
    for (int i = 0; i <= top; i++) cout << "\n";
    boxBorder('=');
    boxBlank();
    int bannerW = 0;
    for (int i = 0; i < 6; i++) if ((int)string(banner[i]).size() > bannerW) bannerW = (int)string(banner[i]).size();
    for (int i = 0; i < 6; i++) boxBlocks(banner[i], bannerW, bannerColor[i]);
    boxBlank();
    boxCenter("NETWORK SECURITY MANAGEMENT SYSTEM", COL_WHITE);
    boxCenter("ATTACK PATH ANALYSIS & RISK MANAGEMENT", COL_CYAN);
    boxCenter("Detect  *  Analyze  *  Protect", COL_GREY);
    boxBlank();
    boxBorder('-');

    Row status;
    status.add("STATUS: SECURE", COL_CYAN).add("FIREWALL: ACTIVE", COL_STEEL).add("MODE: SIMULATED", COL_WHITE);
    boxChipRow(status, 3);
    boxBorder('-');
    boxBlank();

    boxCenter("BS Cyber Security  |  3rd Semester  |  Data Structures & Algorithms", COL_WHITE);
    boxBlank();
    boxColumns("MEMBER", COL_CYAN, "MODULE", COL_CYAN);
    boxColumns("Wadeeda Abassi", COL_WHITE, "Module 1: Device Management & Scan Scheduler", COL_CYAN);
    boxColumns("Maryam Manzoor", COL_WHITE, "Module 2: Network Topology, Undo & Reports", COL_STEEL);
    boxColumns("Omaima Zeeshan", COL_WHITE, "Module 3: Attack Path Analysis", COL_CYAN);
    boxColumns("Hafiza Hina", COL_WHITE, "Module 4: Risk Ranking & Patch Advice", COL_STEEL);
    boxBlank();
    boxLoading(animate);
    boxBlank();
    boxBar(">>>   PRESS ENTER TO CONTINUE   <<<", COL_CYAN);
    boxBorder('=');
}

// Function to show the welcome screen. The window can still be resizing while the program
// starts, so the screen is drawn again (without animation) if the window size changed.
void showWelcomeScreen() {
    int usedW = getConsoleWidth(), usedH = getConsoleHeight();
    drawWelcomeScreen(true);
    if (getConsoleWidth() != usedW || getConsoleHeight() != usedH) drawWelcomeScreen(false);
    string s;
    if (!getline(cin, s)) exit(0);
}

// ---- PROJECT INFORMATION ----
// Function to show the project information screen
void showProjectInfo() {
    while (true) {
        clearScreen();
        printTitle("PROJECT INFORMATION", COL_CYAN);
        cout << "\n";
        const int w[2] = {22, 40};
        tableHeader(Row().add("Detail").add("Information"), w);
        tableRow(Row().add("Project").add("Network Security Management System"), w);
        tableRow(Row().add("Subtitle").add("Attack Path Analysis and Risk Mgmt"), w);
        tableRow(Row().add("Course").add("Data Structures and Algorithms"), w);
        tableRow(Row().add("Department").add("BS Cyber Security, 3rd Semester"), w);
        tableRow(Row().add("University").add("Riphah International University"), w);
        tableRow(Row().add("Submitted to").add("Ma'am Ishrat"), w);
        tableRow(Row().add("Language / IDE").add("C++ (Dev-C++), console based"), w);
        tableLine(w, 2);
        cout << "\n";
        const int m[3] = {16, 8, 38};
        tableHeader(Row().add("Member").add("Roll No.").add("Module"), m);
        tableRow(Row().add("Wadeeda Abassi").add("74674").add("1: Device Mgmt and Scan Scheduler", COL_CYAN), m);
        tableRow(Row().add("Maryam Manzoor").add("74598").add("2: Topology, Undo and Reports", COL_STEEL), m);
        tableRow(Row().add("Omaima Zeeshan").add("72134").add("3: Attack Path Analysis", COL_CYAN), m);
        tableRow(Row().add("Hafiza Hina").add("74617").add("4: Risk Ranking and Patch Advice", COL_STEEL), m);
        tableLine(m, 3);
        cout << "\n";
        msgInfo("This system works with SIMULATED devices and connections only.");
        msgInfo("It does not scan real networks or detect real attacks.");
        cout << "\n";
        menuItem("1", "Load the demo network");
        menuItem("0", "BACK TO MAIN MENU");
        cout << "\n";
        int c = readInt("  Select an option : ", 0, 1);
        if (c == 0) return;
        cout << "\n";
        if (devCount > 0) {
            msgWarn("This will replace the current network.");
            if (!readYesNo("  Continue? (y/n) : ")) { msgInfo("Cancelled."); pauseScreen(); continue; }
        }
        loadDemoNetwork();
        printTag("SYSTEM INITIALIZED", COL_GREEN);
        cout << "\n";
        msgOk("Demo network loaded: 7 devices, 7 connections and 2 attack scenarios.");
        pauseScreen();
    }
}
// Function to load the demo network from the main menu
void loadDemoFromMenu() {
    clearScreen();
    printTitle("LOAD DEMO NETWORK", COL_CYAN);
    cout << "\n";
    msgInfo("The demo network has 7 devices, 7 connections and 2 attack scenarios.");
    if (devCount > 0) {
        msgWarn("This will replace the current network.");
        if (!readYesNo("  Continue? (y/n) : ")) { msgInfo("Cancelled."); pauseScreen(); return; }
    }
    loadDemoNetwork();
    cout << "\n";
    printTag("SYSTEM INITIALIZED", COL_GREEN);
    cout << "\n";
    msgOk("Demo network loaded successfully!");
    pauseScreen();
}
// ---- SCREEN 2 : MAIN MENU ----
// Function to show the main menu (everything is centered; only the status labels have a background)
void drawMainMenu() {
    int w = getConsoleWidth() - 6;           // use the width of the window (broad look)
    if (w > 110) w = 110;
    if (w < 74) w = 74;
    setBoxWidth(w);
    centerBox();
    boxColor = COL_CYAN;
    clearScreen();
    int top = (getConsoleHeight() - 27) / 2;       // free rows above the screen (vertical centering)
    if (top < 1) top = 1;
    for (int i = 0; i < top; i++) cout << "\n";
    boxBorder('=');
    boxCenter(spaceIfFits("NETWORK SECURITY MANAGEMENT SYSTEM", BOX_IN - 4), COL_WHITE);
    boxCenter(spaceIfFits("ATTACK PATH ANALYSIS & RISK MANAGEMENT", BOX_IN - 4), COL_CYAN);
    boxBorder('-');
    boxBlank();
    // heading: normal text with spaced letters (no background colour)
    boxCenterRow(Row().add("<<<", COL_CYAN).add("M A I N   M E N U", COL_WHITE).add(">>>", COL_CYAN), 3);
    boxBlank();
    boxBorder('-');
    boxBlank();

    // live status of the network (the only labels that keep a background colour)
    Row status;
    status.add("DEVICES: " + itos(devCount), COL_SILVER)
          .add("CONNECTIONS: " + itos(countLinks()), COL_SILVER)
          .add("UNDO STEPS: " + itos(undoDeque.size()), COL_SILVER);
    if (devCount == 0) status.add("NETWORK: EMPTY", COL_RED);
    else status.add("NETWORK: READY", COL_CYAN);
    boxChipRow(status, 3);
    if (devCount == 0) boxCenter("TIP: no network loaded yet - choose [5] to load the demo", COL_CYAN);
    else boxBlank();
    boxBorder('-');
    boxBlank();

    // menu options: letters are spaced out when the window is wide enough
    const int longest = 36;                                   // longest option title
    bool spaced = (BOX_IN >= 2 * longest - 1 + 6 + 4);
    int titleW = spaced ? 2 * longest - 1 : longest;
    int indent = (BOX_IN - (6 + titleW)) / 2;                // the whole list sits in the middle

    string t1 = "DEVICE MANAGEMENT & SCAN SCHEDULER";
    string t2 = "NETWORK TOPOLOGY, UNDO & REPORTS";
    string t3 = "ATTACK PATH ANALYSIS";
    string t4 = "RISK RANKING & PATCH RECOMMENDATIONS";
    string t5 = "LOAD DEMO NETWORK (SAMPLE DATA)";
    string t6 = "VIEW PROJECT INFORMATION";
    string t7 = "EXIT SYSTEM";
    if (spaced) {
        t1 = spaceOut(t1); t2 = spaceOut(t2); t3 = spaceOut(t3); t4 = spaceOut(t4);
        t5 = spaceOut(t5); t6 = spaceOut(t6); t7 = spaceOut(t7);
    }
    boxMenuLine("1", t1, COL_STEEL, COL_CYAN, indent, titleW);
    boxMenuLine("2", t2, COL_STEEL, COL_CYAN, indent, titleW);
    boxMenuLine("3", t3, COL_STEEL, COL_CYAN, indent, titleW);
    boxMenuLine("4", t4, COL_STEEL, COL_CYAN, indent, titleW);
    boxBlank();
    boxMenuLine("5", t5, COL_SILVER, COL_CYAN, indent, titleW);
    boxMenuLine("6", t6, COL_SILVER, COL_CYAN, indent, titleW);
    boxBlank();
    boxMenuLine("7", t7, COL_RED, COL_RED, indent, titleW);
    boxBlank();
    boxBorder('=');
    cout << "\n";
}

// Function to show the goodbye screen
void showGoodbyeScreen() {
    setBoxWidth(74);
    centerBox();
    boxColor = COL_RED;
    clearScreen();
    cout << "\n";
    boxBorder('=');
    boxBlank();
    boxCenter("THANK YOU FOR USING NSMS", COL_WHITE);
    boxCenter("STAY SECURE!", COL_YELLOW);
    boxBlank();
    boxBar("[ SYSTEM SHUTDOWN ]", COL_RED);
    boxBorder('=');
    boxColor = COL_CYAN;
    pauseScreen();
}
// Function to run the main menu
void mainMenu() {
    while (true) {
        drawMainMenu();
        int c = readInt(string(boxMargin + 2, ' ') + "Select an option [1-7] : ", 1, 7);
        switch (c) {
            case 1: module1Menu(); break;
            case 2: module2Menu(); break;
            case 3: module3Menu(); break;
            case 4: module4Menu(); break;
            case 5: loadDemoFromMenu(); break;
            case 6: showProjectInfo(); break;
            case 7: showGoodbyeScreen(); return;
        }
    }
}
// ---- PROGRAM START: welcome screen, then straight to the main menu ----
int main() {
#ifdef _WIN32
    system("title Network Security Management System");
#endif
    showWelcomeScreen();
    loadDemoNetwork();      // start with a ready network so the menu looks alive
    mainMenu();
    return 0;
}
