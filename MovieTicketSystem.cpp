
// Movie Ticket Booking System - C++ OOP Project
// Demonstrates OOP concepts and data structures for a real-world application.
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cmath>
#include <ctime>
#include <cstdlib>
using namespace std;

// ============================================================
//  UTILITY : Random ID Generator
// ============================================================
long generateID(int digits) {
    long id = 0;
    for (int i = digits - 1; i >= 0; i--)
        id += (long)(rand() % 9 + 1) * (long)pow(10, i);
    return id;
}

// ============================================================
//  STRUCTS
// ============================================================

struct MovieNode {
    long   movie_ID;
    string title;
    string genre;
    int    duration;   // in minutes
    float  rating;
    MovieNode* next;
};

struct ShowNode {
    long   show_ID;
    long   movie_ID;
    int    screen_no;       // 1-based
    string show_time;       // e.g. "10:00 AM"
    string show_date;       // e.g. "20-05-2026"
    float  ticket_price;
    bool   seat_map[8][8];  // true = booked, false = free
    int    total_seats;
    int    available_seats;
    ShowNode* next;
};

struct CustomerNode {
    long   customer_ID;
    string name;
    string contact;
    float  loyalty_points;
    CustomerNode* next;
};

struct TicketNode {
    long   ticket_ID;
    long   show_ID;
    long   customer_ID;
    int    seat_row;
    int    seat_col;
    float  amount_paid;
    string payment_mode;
    bool   is_cancelled;
    TicketNode* next;
};

// ============================================================
//  STACK  – Cancellation History
// ============================================================
struct StackNode {
    long ticket_ID;
    StackNode* next;
};

class CancelStack {
    StackNode* top;
public:
    CancelStack() : top(nullptr) {}
    void push(long tid) {
        StackNode* n = new StackNode{tid, top};
        top = n;
    }
    long pop() {
        if (!top) return -1;
        long id = top->ticket_ID;
        StackNode* t = top;
        top = top->next;
        delete t;
        return id;
    }
    void printHistory() {
        if (!top) { cout << "  No cancellations yet.\n"; return; }
        StackNode* t = top;
        cout << "  Recent Cancellations (latest first):\n";
        while (t) { cout << "   Ticket ID: " << t->ticket_ID << "\n"; t = t->next; }
    }
    ~CancelStack() { while (top) pop(); }
};

// ============================================================
//  QUEUE  – Waiting List per Show
// ============================================================
struct QueueNode {
    long customer_ID;
    QueueNode* next;
};

class WaitingQueue {
    QueueNode* front;
    QueueNode* rear;
public:
    WaitingQueue() : front(nullptr), rear(nullptr) {}
    void enqueue(long cid) {
        QueueNode* n = new QueueNode{cid, nullptr};
        if (!rear) { front = rear = n; }
        else { rear->next = n; rear = n; }
        cout << "  Customer " << cid << " added to waiting list.\n";
    }
    long dequeue() {
        if (!front) return -1;
        long id = front->customer_ID;
        QueueNode* t = front;
        front = front->next;
        if (!front) rear = nullptr;
        delete t;
        return id;
    }
    bool isEmpty() { return front == nullptr; }
    void printQueue() {
        if (!front) { cout << "  Waiting list is empty.\n"; return; }
        QueueNode* t = front;
        cout << "  Waiting List:\n";
        int pos = 1;
        while (t) { cout << "   " << pos++ << ". Customer ID: " << t->customer_ID << "\n"; t = t->next; }
    }
    ~WaitingQueue() { while (!isEmpty()) dequeue(); }
};

// ============================================================
//  ABSTRACT BASE CLASS : Payment
// ============================================================
class Payment {
protected:
    float amount;
public:
    Payment(float a) : amount(a) {}
    virtual void pay() = 0;               // Pure virtual
    virtual string getMode() const = 0;   // Pure virtual
    float getAmount() const { return amount; }
    virtual ~Payment() {}
};

class CashPayment : public Payment {
public:
    CashPayment(float a) : Payment(a) {}
    void pay() override {
        cout << "  [CASH] Payment of Rs." << fixed << setprecision(2) << amount << " received.\n";
    }
    string getMode() const override { return "Cash"; }
};

class CardPayment : public Payment {
    string last4;
public:
    CardPayment(float a, string l4) : Payment(a), last4(l4) {}
    void pay() override {
        cout << "  [CARD] Payment of Rs." << fixed << setprecision(2)
             << amount << " charged to card ending " << last4 << ".\n";
    }
    string getMode() const override { return "Card(*" + last4 + ")"; }
};

class UPIPayment : public Payment {
    string upi_id;
public:
    UPIPayment(float a, string uid) : Payment(a), upi_id(uid) {}
    void pay() override {
        cout << "  [UPI]  Payment of Rs." << fixed << setprecision(2)
             << amount << " via UPI ID: " << upi_id << ".\n";
    }
    string getMode() const override { return "UPI(" + upi_id + ")"; }
};

// ============================================================
//  BASE CLASS : TheaterInventory
//  Manages Movies + Shows via Hash Tables
// ============================================================
class TheaterInventory {
    static MovieNode* movie_table[15];
    static ShowNode*  show_table[15];
    static int        screen_count;

protected:
    // ---- Movie Operations ----
    void addMovie(long id, string title, string genre, int dur, float rat) {
        int idx = id % 15;
        MovieNode* n = new MovieNode{id, title, genre, dur, rat, nullptr};
        if (!movie_table[idx]) { movie_table[idx] = n; return; }
        MovieNode* cur = movie_table[idx];
        while (cur->next) cur = cur->next;
        cur->next = n;
    }

    void deleteMovie(long id) {
        int idx = id % 15;
        MovieNode* par = movie_table[idx];
        if (!par) { cout << "Movie ID " << id << " not found.\n"; return; }
        if (par->movie_ID == id) { movie_table[idx] = par->next; delete par; return; }
        MovieNode* cur = par->next;
        while (cur && cur->movie_ID != id) { par = cur; cur = cur->next; }
        if (!cur) { cout << "Movie ID " << id << " not found.\n"; return; }
        par->next = cur->next; delete cur;
    }

    void updateMovie(long id, float newRating) {
        MovieNode* m = findMovie(id);
        if (m) m->rating = newRating;
    }

    // ---- Show Operations ----
    void addShow(long sid, long mid, int screen, string time, string date, float price) {
        int idx = sid % 15;
        ShowNode* n = new ShowNode;
        n->show_ID       = sid;
        n->movie_ID      = mid;
        n->screen_no     = screen;
        n->show_time     = time;
        n->show_date     = date;
        n->ticket_price  = price;
        n->total_seats   = 64;   // 8x8
        n->available_seats = 64;
        n->next          = nullptr;
        memset(n->seat_map, false, sizeof(n->seat_map));
        if (!show_table[idx]) { show_table[idx] = n; return; }
        ShowNode* cur = show_table[idx];
        while (cur->next) cur = cur->next;
        cur->next = n;
    }

    void deleteShow(long sid) {
        int idx = sid % 15;
        ShowNode* par = show_table[idx];
        if (!par) { cout << "Show ID " << sid << " not found.\n"; return; }
        if (par->show_ID == sid) { show_table[idx] = par->next; delete par; return; }
        ShowNode* cur = par->next;
        while (cur && cur->show_ID != sid) { par = cur; cur = cur->next; }
        if (!cur) { cout << "Show ID " << sid << " not found.\n"; return; }
        par->next = cur->next; delete cur;
    }

    bool bookSeat(long sid, int row, int col) {
        ShowNode* s = findShow(sid);
        if (!s) { cout << "Show not found.\n"; return false; }
        if (row < 0 || row >= 8 || col < 0 || col >= 8) {
            cout << "  Invalid seat position.\n"; return false;
        }
        if (s->seat_map[row][col]) { cout << "  Seat [" << row+1 << "][" << col+1 << "] already booked!\n"; return false; }
        s->seat_map[row][col] = true;
        s->available_seats--;
        return true;
    }

    bool cancelSeat(long sid, int row, int col) {
        ShowNode* s = findShow(sid);
        if (!s) return false;
        if (!s->seat_map[row][col]) { cout << "  Seat was not booked.\n"; return false; }
        s->seat_map[row][col] = false;
        s->available_seats++;
        return true;
    }

public:
    static void initTables() {
        for (int i = 0; i < 15; i++) { movie_table[i] = nullptr; show_table[i] = nullptr; }
        screen_count = 3;
    }

    MovieNode* findMovie(long id) {
        int idx = id % 15;
        MovieNode* cur = movie_table[idx];
        while (cur && cur->movie_ID != id) cur = cur->next;
        return cur;
    }

    ShowNode* findShow(long sid) {
        int idx = sid % 15;
        ShowNode* cur = show_table[idx];
        while (cur && cur->show_ID != sid) cur = cur->next;
        return cur;
    }

    void printAllMovies() {
        cout << "\n  ╔══════════════════════════════════════════════════════╗\n";
        cout << "  ║               ALL MOVIES IN THEATER                 ║\n";
        cout << "  ╠════════════╦══════════════════╦══════════╦═══════════╣\n";
        cout << "  ║ Movie ID   ║ Title            ║ Genre    ║ Rating    ║\n";
        cout << "  ╠════════════╬══════════════════╬══════════╬═══════════╣\n";
        for (int i = 0; i < 15; i++) {
            MovieNode* cur = movie_table[i];
            while (cur) {
                cout << "  ║ " << setw(10) << left << cur->movie_ID
                     << " ║ " << setw(16) << left << cur->title
                     << " ║ " << setw(8)  << left << cur->genre
                     << " ║ " << setw(9)  << left << cur->rating << " ║\n";
                cur = cur->next;
            }
        }
        cout << "  ╚════════════╩══════════════════╩══════════╩═══════════╝\n";
    }

    void printAllShows() {
        cout << "\n  ╔═══════════════════════════════════════════════════════════════╗\n";
        cout << "  ║                      ALL SHOWS                               ║\n";
        cout << "  ╠══════════════╦════════════╦════════╦══════════╦══════════════╣\n";
        cout << "  ║ Show ID      ║ Movie ID   ║ Screen ║ Time     ║ Avail.Seats  ║\n";
        cout << "  ╠══════════════╬════════════╬════════╬══════════╬══════════════╣\n";
        for (int i = 0; i < 15; i++) {
            ShowNode* cur = show_table[i];
            while (cur) {
                cout << "  ║ " << setw(12) << left << cur->show_ID
                     << " ║ " << setw(10) << left << cur->movie_ID
                     << " ║ " << setw(6)  << left << cur->screen_no
                     << " ║ " << setw(8)  << left << cur->show_time
                     << " ║ " << setw(12) << left << cur->available_seats << " ║\n";
                cur = cur->next;
            }
        }
        cout << "  ╚══════════════╩════════════╩════════╩══════════╩══════════════╝\n";
    }

    void printSeatMap(long sid) {
        ShowNode* s = findShow(sid);
        if (!s) { cout << "  Show not found.\n"; return; }
        MovieNode* m = findMovie(s->movie_ID);
        cout << "\n  Show ID : " << sid;
        if (m) cout << "  |  Movie : " << m->title;
        cout << "  |  Time : " << s->show_time << "  |  Date : " << s->show_date << "\n";
        cout << "  Price : Rs." << s->ticket_price << "  |  Available : " << s->available_seats << "/64\n\n";
        cout << "      ";
        for (int c = 1; c <= 8; c++) cout << " C" << c << " ";
        cout << "\n  ";
        cout << "   +";
        for (int c = 0; c < 8; c++) cout << "----";
        cout << "+\n";
        for (int r = 0; r < 8; r++) {
            cout << "  R" << r+1 << " | ";
            for (int c = 0; c < 8; c++) {
                cout << (s->seat_map[r][c] ? " XX " : " [] ");
            }
            cout << "|\n";
        }
        cout << "  ";
        cout << "   +";
        for (int c = 0; c < 8; c++) cout << "----";
        cout << "+\n";
        cout << "  Legend : [] = Available   XX = Booked\n";
    }

    int getScreenCount() { return screen_count; }
};

MovieNode* TheaterInventory::movie_table[15];
ShowNode*  TheaterInventory::show_table[15];
int        TheaterInventory::screen_count;

// ============================================================
//  BASE CLASS : CustomerBase
//  Manages Customer Hash Table
// ============================================================
class CustomerBase {
    static CustomerNode* cust_table[15];
    static TicketNode*   ticket_table[15];

protected:
    void addCustomer(long id, string name, string contact) {
        int idx = id % 15;
        CustomerNode* n = new CustomerNode{id, name, contact, 0.0f, nullptr};
        if (!cust_table[idx]) { cust_table[idx] = n; return; }
        CustomerNode* cur = cust_table[idx];
        while (cur->next) cur = cur->next;
        cur->next = n;
    }

    void addLoyaltyPoints(long cid, float pts) {
        CustomerNode* c = findCustomer(cid);
        if (c) c->loyalty_points += pts;
    }

    void storeTicket(long tid, long sid, long cid, int r, int col, float amt, string mode) {
        int idx = tid % 15;
        TicketNode* n = new TicketNode{tid, sid, cid, r, col, amt, mode, false, nullptr};
        if (!ticket_table[idx]) { ticket_table[idx] = n; return; }
        TicketNode* cur = ticket_table[idx];
        while (cur->next) cur = cur->next;
        cur->next = n;
    }

    TicketNode* findTicket(long tid) {
        int idx = tid % 15;
        TicketNode* cur = ticket_table[idx];
        while (cur && cur->ticket_ID != tid) cur = cur->next;
        return cur;
    }

public:
    static void initCustomerTable() {
        for (int i = 0; i < 15; i++) { cust_table[i] = nullptr; ticket_table[i] = nullptr; }
    }

    CustomerNode* findCustomer(long id) {
        int idx = id % 15;
        CustomerNode* cur = cust_table[idx];
        while (cur && cur->customer_ID != id) cur = cur->next;
        return cur;
    }

    void printCustomerInfo(long cid) {
        CustomerNode* c = findCustomer(cid);
        if (!c) { cout << "  Customer not found.\n"; return; }
        cout << "\n  Customer ID   : " << c->customer_ID << "\n"
             << "  Name          : " << c->name << "\n"
             << "  Contact       : " << c->contact << "\n"
             << "  Loyalty Pts   : " << fixed << setprecision(2) << c->loyalty_points << "\n";
    }

    void printAllTicketsOfCustomer(long cid) {
        cout << "\n  Booking History for Customer " << cid << ":\n";
        bool found = false;
        for (int i = 0; i < 15; i++) {
            TicketNode* cur = ticket_table[i];
            while (cur) {
                if (cur->customer_ID == cid) {
                    cout << "  Ticket " << cur->ticket_ID
                         << " | Show " << cur->show_ID
                         << " | Seat [" << cur->seat_row+1 << "][" << cur->seat_col+1 << "]"
                         << " | Rs." << cur->amount_paid
                         << " | " << cur->payment_mode
                         << (cur->is_cancelled ? " | CANCELLED" : " | CONFIRMED") << "\n";
                    found = true;
                }
                cur = cur->next;
            }
        }
        if (!found) cout << "  No bookings found.\n";
    }
};

CustomerNode* CustomerBase::cust_table[15];
TicketNode*   CustomerBase::ticket_table[15];

// ============================================================
//  ADMIN CLASS  (inherits TheaterInventory)
//  Manager-level operations
// ============================================================
class Admin : public TheaterInventory {
public:
    long   admin_ID;
    string admin_Name;

    Admin() {}
    Admin(long id, string name) : admin_ID(id), admin_Name(name) {}

    // Expose protected methods publicly
    using TheaterInventory::addMovie;
    using TheaterInventory::deleteMovie;
    using TheaterInventory::updateMovie;
    using TheaterInventory::addShow;
    using TheaterInventory::deleteShow;

    void printDashboard() {
        cout << "\n  ┌─────────────────────────────────────┐\n";
        cout << "  │          ADMIN DASHBOARD            │\n";
        cout << "  │  ID   : " << setw(27) << left << admin_ID   << "│\n";
        cout << "  │  Name : " << setw(27) << left << admin_Name << "│\n";
        cout << "  └─────────────────────────────────────┘\n";
    }
};

// ============================================================
//  BOOKING CLASS (Multiple Inheritance: TheaterInventory + CustomerBase)
//  Handles seat booking, payment, tickets
// ============================================================
class Booking : public TheaterInventory, public CustomerBase {

public:
    using CustomerBase::addCustomer;
private:
    long   booking_ID;
    long   customer_id;
    long   show_id;
    int    booked_row;
    int    booked_col;
    float  total_amount;
    bool   payment_done;
    string payment_mode_str;
    static CancelStack cancelHistory;
    static WaitingQueue waitList;
public:
    // Compare two Booking objects by amount
    bool operator>(const Booking& other) const { return total_amount > other.total_amount; }
    bool operator<(const Booking& other) const { return total_amount < other.total_amount; }
    // Print full ticket receipt
    friend void printTicketReceipt(const Booking& b, TheaterInventory& inv);
    Booking() : booking_ID(0), customer_id(0), show_id(0),
                booked_row(-1), booked_col(-1), total_amount(0),
                payment_done(false), payment_mode_str("") {}
    Booking(long cid, long sid) : customer_id(cid), show_id(sid),
                                   booked_row(-1), booked_col(-1), total_amount(0),
                                   payment_done(false), payment_mode_str("") {
        booking_ID = generateID(10);
    }
    // Copy constructor
    Booking(const Booking& other) {
        booking_ID      = generateID(10); // New ticket ID
        customer_id     = other.customer_id;
        show_id         = other.show_id;
        booked_row      = other.booked_row;
        booked_col      = other.booked_col;
        total_amount    = other.total_amount;
        payment_done    = false;
        payment_mode_str = other.payment_mode_str;
    }

    bool selectSeat(int row, int col) {
        if (payment_done) { cout << "  Payment already done. Start a new booking.\n"; return false; }
        ShowNode* s = findShow(show_id);
        if (!s) { cout << "  Show not found.\n"; return false; }
        if (s->available_seats == 0) {
            cout << "  Show is HOUSEFULL!\n";
            waitList.enqueue(customer_id);
            return false;
        }
        bool success = bookSeat(show_id, row, col);
        if (success) {
            booked_row   = row;
            booked_col   = col;
            total_amount = s->ticket_price;
            cout << "  Seat [" << row+1 << "][" << col+1 << "] selected for Show " << show_id << ".\n";
        }
        return success;
    }

    bool cancelBooking(long ticket_id) {
        TicketNode* t = findTicket(ticket_id);
        if (!t) { cout << "  Ticket " << ticket_id << " not found.\n"; return false; }
        if (t->is_cancelled) { cout << "  Ticket already cancelled.\n"; return false; }
        bool ok = cancelSeat(t->show_ID, t->seat_row, t->seat_col);
        if (ok) {
            t->is_cancelled = true;
            cancelHistory.push(ticket_id);
            // Refund as loyalty points (50%)
            addLoyaltyPoints(t->customer_ID, t->amount_paid * 0.5f);
            cout << "  Ticket " << ticket_id << " cancelled. 50% refund added as loyalty points.\n";
            // Notify waiting list
            if (!waitList.isEmpty()) {
                long next_cid = waitList.dequeue();
                cout << "  Seat freed! Notifying customer " << next_cid << " from waiting list.\n";
            }
        }
        return ok;
    }

    void makePayment(Payment* paymentMethod) {
        if (booked_row == -1) { cout << "  No seat selected yet.\n"; return; }
        if (payment_done)     { cout << "  Payment already completed.\n"; return; }
        paymentMethod->pay();
        payment_done     = true;
        payment_mode_str = paymentMethod->getMode();
    // Store ticket
    storeTicket(booking_ID, show_id, customer_id, booked_row, booked_col,
            total_amount, payment_mode_str);
    // Add loyalty points (1 per Rs.10)
    addLoyaltyPoints(customer_id, total_amount / 10.0f);
        cout << "  Booking confirmed! Ticket ID : " << booking_ID << "\n";
        cout << "  Loyalty points earned : " << total_amount / 10.0f << "\n";
    }

    long getBookingID()   const { return booking_ID; }
    long getCustomerID()  const { return customer_id; }
    float getTotalAmount()const { return total_amount; }

    static void printCancelHistory() { cancelHistory.printHistory(); }
    static void printWaitingList()   { waitList.printQueue(); }

    ~Booking() {}
};

CancelStack  Booking::cancelHistory;
WaitingQueue Booking::waitList;

// ============================================================
//  FRIEND FUNCTION : Print Ticket Receipt
// ============================================================
void printTicketReceipt(const Booking& b, TheaterInventory& inv) {
    ShowNode*  s = inv.findShow(b.show_id);
    MovieNode* m = s ? inv.findMovie(s->movie_ID) : nullptr;
    cout << "\n  ╔══════════════════════════════════════════╗\n";
    cout << "  ║           🎬  TICKET RECEIPT             ║\n";
    cout << "  ╠══════════════════════════════════════════╣\n";
    cout << "  ║  Ticket ID   : " << setw(26) << left << b.booking_ID      << "║\n";
    cout << "  ║  Customer ID : " << setw(26) << left << b.customer_id     << "║\n";
    if (m)
    cout << "  ║  Movie       : " << setw(26) << left << m->title          << "║\n";
    if (s) {
    cout << "  ║  Show ID     : " << setw(26) << left << s->show_ID        << "║\n";
    cout << "  ║  Screen      : " << setw(26) << left << s->screen_no      << "║\n";
    cout << "  ║  Date        : " << setw(26) << left << s->show_date      << "║\n";
    cout << "  ║  Time        : " << setw(26) << left << s->show_time      << "║\n";
    }
    cout << "  ║  Seat        : [R" << b.booked_row+1 << "][C" << b.booked_col+1 << "]"
         << setw(20) << " "                                                << "║\n";
    cout << "  ║  Amount Paid : Rs." << setw(23) << left
         << fixed << setprecision(2) << b.total_amount                     << "║\n";
    cout << "  ║  Payment     : " << setw(26) << left << b.payment_mode_str<< "║\n";
    cout << "  ║  Status      : CONFIRMED                 ║\n";
    cout << "  ╚══════════════════════════════════════════╝\n";
}

// ============================================================
//  SAMPLE DATASETS
// ============================================================
struct MovieData   { long id; string title, genre; int dur; float rating; };
struct ShowData    { long sid; long mid; int screen; string time, date; float price; };
struct CustomerData{ long id; string name, contact; };

// ============================================================
//  MAIN
// ============================================================
int main() {
    srand(time(0));
    cout << "\n";
    cout << "  ████████╗██╗  ██╗███████╗ █████╗ ████████╗███████╗██████╗ \n";
    cout << "     ██╔══╝██║  ██║██╔════╝██╔══██╗╚══██╔══╝██╔════╝██╔══██╗\n";
    cout << "     ██║   ███████║█████╗  ███████║   ██║   █████╗  ██████╔╝\n";
    cout << "     ██║   ██╔══██║██╔══╝  ██╔══██║   ██║   ██╔══╝  ██╔══██╗\n";
    cout << "     ██║   ██║  ██║███████╗██║  ██║   ██║   ███████╗██║  ██║\n";
    cout << "     ╚═╝   ╚═╝  ╚═╝╚══════╝╚═╝  ╚═╝   ╚═╝   ╚══════╝╚═╝  ╚═╝\n";
    cout << "          MOVIE TICKET BOOKING SYSTEM - C++ OOP PROJECT\n\n";

    // ----------------------------------------------------------
    //  STEP 1: Initialize Static Hash Tables
    // ----------------------------------------------------------
    TheaterInventory::initTables();
    CustomerBase::initCustomerTable();

    // ----------------------------------------------------------
    //  STEP 2: Admin Setup
    // ----------------------------------------------------------
    Admin admin(100001, "Rajesh Kumar");
    admin.printDashboard();

    // ----------------------------------------------------------
    //  STEP 3: Add Movies
    // ----------------------------------------------------------
    MovieData movies[] = {
        {20010001, "Inception",        "Sci-Fi",   148, 8.8f},
        {20010002, "The Dark Knight",  "Action",   152, 9.0f},
        {20010003, "Interstellar",     "Sci-Fi",   169, 8.6f},
        {20010004, "Avengers Endgame", "Action",   181, 8.4f},
        {20010005, "3 Idiots",         "Comedy",   170, 8.4f},
        {20010006, "KGF Chapter 2",    "Action",   168, 8.2f},
    };
    for (auto& mv : movies)
        admin.addMovie(mv.id, mv.title, mv.genre, mv.dur, mv.rating);
    admin.printAllMovies();

    // ----------------------------------------------------------
    //  STEP 4: Add Shows
    // ----------------------------------------------------------
    ShowData shows[] = {
        {30020001, 20010001, 1, "10:00 AM", "21-05-2026", 200.0f},
        {30020002, 20010002, 2, "01:00 PM", "21-05-2026", 250.0f},
        {30020003, 20010003, 3, "04:00 PM", "21-05-2026", 220.0f},
        {30020004, 20010004, 1, "07:00 PM", "21-05-2026", 300.0f},
        {30020005, 20010005, 2, "10:00 PM", "21-05-2026", 180.0f},
        {30020006, 20010006, 3, "11:00 AM", "22-05-2026", 260.0f},
    };
    for (auto& sh : shows)
        admin.addShow(sh.sid, sh.mid, sh.screen, sh.time, sh.date, sh.price);
    admin.printAllShows();

    // ----------------------------------------------------------
    //  STEP 5: Add Customers
    // ----------------------------------------------------------
    CustomerData customers[] = {
        {9400000001, "Arjun Shah",   "9876543210"},
        {9400000002, "Priya Mehta",  "9123456789"},
        {9400000003, "Rahul Verma",  "9012345678"},
        {9400000004, "Sneha Patel",  "9988776655"},
        {9400000005, "Karan Joshi",  "9765432100"},
    };
    Booking regHelper;
    for (auto& c : customers)
        regHelper.addCustomer(c.id, c.name, c.contact);

    cout << "\n  ✅ 5 customers registered.\n";

    // ----------------------------------------------------------
    //  STEP 6: Show Seat Map before booking
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  📺 SEAT MAP - Show 30020001 (Inception)\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    admin.printSeatMap(30020001);

    // ----------------------------------------------------------
    //  STEP 7: BOOKING 1 - Arjun books seat for Inception
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  🎟️  BOOKING 1: Arjun Shah → Inception (10:00 AM)\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    Booking b1(9400000001, 30020001);
    b1.selectSeat(2, 3);  // Row 3, Col 4 (0-indexed)
    UPIPayment upi1(200.0f, "arjun@upi");
    b1.makePayment(&upi1);
    printTicketReceipt(b1, admin);
    admin.printSeatMap(30020001);

    // ----------------------------------------------------------
    //  STEP 8: BOOKING 2 - Priya books seat for The Dark Knight
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  🎟️  BOOKING 2: Priya Mehta → The Dark Knight (1 PM)\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    Booking b2(9400000002, 30020002);
    b2.selectSeat(0, 0);
    CardPayment card1(250.0f, "4321");
    b2.makePayment(&card1);
    printTicketReceipt(b2, admin);

    // ----------------------------------------------------------
    //  STEP 9: BOOKING 3 - Rahul books for Avengers
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  🎟️  BOOKING 3: Rahul Verma → Avengers Endgame (7 PM)\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    Booking b3(9400000003, 30020004);
    b3.selectSeat(5, 5);
    CashPayment cash1(300.0f);
    b3.makePayment(&cash1);
    printTicketReceipt(b3, admin);

    // ----------------------------------------------------------
    //  STEP 10: BOOKING 4 - Same seat conflict test
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  ⚠️   BOOKING 4: Sneha tries already-booked seat [3][4]\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    Booking b4(9400000004, 30020001);
    b4.selectSeat(2, 3);  // Same seat as Arjun → should fail
    b4.selectSeat(4, 4);  // Different seat → should succeed
    UPIPayment upi2(200.0f, "sneha@upi");
    b4.makePayment(&upi2);
    printTicketReceipt(b4, admin);

    // ----------------------------------------------------------
    //  STEP 11: BOOKING 5 - Copy Constructor demo
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  📋 Copy Constructor Demo: Karan books 3 Idiots\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    Booking b5(9400000005, 30020005);
    b5.selectSeat(3, 3);
    CashPayment cash2(180.0f);
    b5.makePayment(&cash2);
    printTicketReceipt(b5, admin);

    // ----------------------------------------------------------
    //  STEP 12: Cancellation Demo
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  ❌ CANCELLATION: Rahul cancels his Avengers ticket\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    Booking cancelHelper;
    cancelHelper.cancelBooking(b3.getBookingID());

    // ----------------------------------------------------------
    //  STEP 13: Operator Overloading Demo
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  ⚖️  OPERATOR OVERLOAD: Compare bookings by amount\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  b3 (Rs.300) > b1 (Rs.200) : " << (b3 > b1 ? "TRUE" : "FALSE") << "\n";
    cout << "  b5 (Rs.180) < b2 (Rs.250) : " << (b5 < b2 ? "TRUE" : "FALSE") << "\n";

    // ----------------------------------------------------------
    //  STEP 14: Admin Updates - Update/Delete Show & Movie
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  🔧 ADMIN: Updates & Deletions\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    admin.updateMovie(20010001, 9.0f);
    cout << "  Updated Inception rating to 9.0\n";
    admin.deleteShow(30020006);
    cout << "  Deleted Show 30020006 (KGF Chapter 2 - 22 May)\n";
    admin.deleteMovie(20010006);
    cout << "  Deleted Movie KGF Chapter 2\n";
    admin.printAllMovies();
    admin.printAllShows();

    // ----------------------------------------------------------
    //  STEP 15: Customer Info & Booking History
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  👤 CUSTOMER PROFILES & HISTORY\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    b1.printCustomerInfo(9400000001);
    b1.printAllTicketsOfCustomer(9400000001);
    b2.printCustomerInfo(9400000002);
    b2.printAllTicketsOfCustomer(9400000002);
    b3.printCustomerInfo(9400000003);
    b3.printAllTicketsOfCustomer(9400000003);

    // ----------------------------------------------------------
    //  STEP 16: Cancellation Stack & Waiting Queue
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  📋 CANCEL HISTORY (Stack) & WAITING LIST (Queue)\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    Booking::printCancelHistory();
    Booking::printWaitingList();

    // ----------------------------------------------------------
    //  STEP 17: Final Seat Map
    // ----------------------------------------------------------
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "  🗺️  FINAL SEAT MAP - Show 30020001 (Inception)\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    admin.printSeatMap(30020001);

    cout << "\n  ════════════════════════════════════════════\n";
    cout << "     Thank you for using Movie Ticket System!\n";
    cout << "  ════════════════════════════════════════════\n\n";

    return 0;
}

