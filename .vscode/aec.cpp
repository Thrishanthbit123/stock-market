#include <iostream>
#include <iomanip>
#include <map>
#include <cstdlib>
#include <ctime>
#include <string>
#include <thread>
#include <chrono>
#include <limits>
#ifdef _WIN32
#include <conio.h>
#define kbhit _kbhit   // use Windows _kbhit
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
bool kbhit() {
    struct termios oldt, newt;
    int ch;
    int oldf;

    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

    ch = getchar();

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);

    if (ch != EOF) {
        ungetc(ch, stdin);
        return true;
    }
    return false;
}
#endif

using namespace std;

class StockMarket {
public:
    map<string, double> stocks;

    StockMarket() {
        stocks["TATA"] = 150.50;
        stocks["RELIANCE"] = 200.75;
        stocks["HDFC"] = 300.00;
        stocks["INFY"] = 250.25;
        stocks["WIPRO"] = 180.10;
        srand(time(0));
    }

    void displayStocks() {
        cout << "\n----- Available Stocks -----\n";
        cout << setw(12) << "Company" << setw(15) << "Price (Rs)\n";
        cout << "--------------------------------\n";
        for (auto &s : stocks)
            cout << setw(12) << s.first << setw(15)
                 << fixed << setprecision(2) << s.second << endl;
    }

    bool exists(string name) { return stocks.find(name) != stocks.end(); }

    void updatePrices() {
        for (auto &s : stocks) {
            double change = ((rand() % 2001) - 1000) / 100.0; // -10.00 to +10.00
            s.second += change;
            if (s.second < 1) s.second = 1;
        }
    }

    void addCompany() {
        string name;
        double price;

        cout << "Enter company name: ";
        cin >> name;
        if (exists(name)) {
            cout << "Company already exists!\n";
            return;
        }

        cout << "Enter initial price: ";
        cin >> price;
        if (price <= 0) {
            cout << "Invalid price!\n";
            return;
        }

        stocks[name] = price;
        cout << "New company added successfully!\n";
    }
};

class Portfolio {
private:
    map<string, int> holdings;
    map<string, double> avgPrice;
    double balance;

public:
    Portfolio() { balance = 10000.00; }

    void buyStock(StockMarket &market) {
        string company;
        int qty;

        market.displayStocks();
        cout << "\nEnter company to buy: ";
        cin >> company;

        if (!market.exists(company)) {
            cout << "Invalid company!\n";
            return;
        }

        cout << "Enter quantity: ";
        cin >> qty;
        if (qty <= 0) {
            
            cout << "Invalid quantity!\n";
            return;
        }

        double cost = market.stocks[company] * qty;
        if (cost > balance) {
            cout << "Not enough balance!\n";
            return;
        }

        double previousQty = holdings[company];
        double previousValue = avgPrice[company] * previousQty;
        double newValue = previousValue + cost;
        holdings[company] += qty;
        avgPrice[company] = newValue / holdings[company];
        balance -= cost;

        cout << "Stock purchased successfully!\n";
    }

    void sellStock(StockMarket &market) {
        string company;
        int qty;

        displayPortfolio(market);
        cout << "\nEnter company to sell: ";
        cin >> company;

        if (!holdings.count(company)) {
            cout << "You don't own this stock!\n";
            return;
        }

        cout << "Enter quantity: ";
        cin >> qty;
        if (qty <= 0 || qty > holdings[company]) {
            cout << "Invalid quantity!\n";
            return;
        }

        double saleValue = qty * market.stocks[company];
        balance += saleValue;
        holdings[company] -= qty;

        if (holdings[company] == 0) {
            holdings.erase(company);
            avgPrice.erase(company);
        }

        cout << "Stock sold successfully!\n";
    }

    void displayPortfolio(StockMarket &market) {
        cout << fixed << setprecision(2);
        cout << "\n========== YOUR PORTFOLIO ==========\n";
        cout << "Balance: Rs" << balance << "\n\n";

        double totalInvested = 0, totalCurrent = 0, totalPL = 0;

        if (holdings.empty()) {
            cout << "No stocks owned yet.\n";
            return;
        }

        cout << setw(12) << "Company" << setw(10) << "Qty"
             << setw(12) << "Avg Price"
             << setw(12) << "Cur Price"
             << setw(12) << "P/L (Rs)" << endl;
        cout << "--------------------------------------------------\n";

        for (auto &h : holdings) {
            string company = h.first;
            int qty = h.second;
            double avg = avgPrice[company];
            double curPrice = market.stocks[company];

            double invested = avg * qty;
            double current = curPrice * qty;
            double pl = current - invested;

            totalInvested += invested;
            totalCurrent += current;
            totalPL += pl;

            cout << setw(12) << company
                 << setw(10) << qty
                 << setw(12) << avg
                 << setw(12) << curPrice
                 << setw(12) << pl << endl;
        }

        cout << "\nTotal Invested: Rs" << totalInvested;
        cout << "\nCurrent Value : Rs" << totalCurrent;
        cout << "\nTotal Profit/Loss: Rs" << totalPL << "\n";
    }

    void displayPLGraph(StockMarket &market) {
        if (holdings.empty()) {
            cout << "\nNo stocks to graph!\n";
            return;
        }

        double maxAbs = 0;
        map<string, double> plMap;

        for (auto &h : holdings) {
            string c = h.first;
            int qty = h.second;
            double pl = (market.stocks[c] * qty) - (avgPrice[c] * qty);
            plMap[c] = pl;
            maxAbs = max(maxAbs, abs(pl));
        }

        const int maxWidth = 25;

        cout << "\n========== PROFIT / LOSS GRAPH ==========\n";
        cout << "Legend: Profit (#) | Loss (-)\n\n";
        cout << "                Profit (#)          Loss (-)\n";
        cout << "                        |0\n";

        for (auto &p : plMap) {
            string c = p.first;
            double pl = p.second;
            int barLen = (maxAbs == 0) ? 0 : (abs(pl) / maxAbs) * maxWidth;

            cout << setw(10) << c << " | ";

            if (pl > 0) {
                cout << string(barLen, '#')
                     << " +" << fixed << setprecision(2) << pl << "\n";
            } else if (pl < 0) {
                cout << string(maxWidth, ' ')
                     << string(barLen, '-')
                     << " " << fixed << setprecision(2) << pl << "\n";
            } else {
                cout << "| 0.00\n";
            }
        }

        cout << "==========================================\n";
    }

    void liveUpdate(StockMarket &market, int seconds) {
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); // flush input
        cout << "\nStarting live market ticker. Press any key to stop...\n";
        while (true) {
#ifdef _WIN32
            system("cls");
#else
            system("clear");
#endif
            market.updatePrices();
            displayPortfolio(market);
            displayPLGraph(market);

            for (int i = 0; i < seconds * 10; i++) {
                this_thread::sleep_for(chrono::milliseconds(100));
                if (kbhit()) return;
            }
        }
    }
};

int main() {
    StockMarket sm;
    Portfolio pf;
    int choice;

    cout << "\nWelcome to Stock Market Simulator!\n";

    while (true) {
        cout << "\n---- MENU ----\n";
        cout << "1. View Stocks\n";
        cout << "2. Buy Stock\n";
        cout << "3. Sell Stock\n";
        cout << "4. View Portfolio\n";
        cout << "5. Update Prices\n";
        cout << "6. Add Company\n";
        cout << "7. Profit/Loss Graph\n";
        cout << "8. Live Market Ticker\n";
        cout << "9. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        switch (choice) {
            case 1: sm.displayStocks(); break;
            case 2: pf.buyStock(sm); break;
            case 3: pf.sellStock(sm); break;
            case 4: pf.displayPortfolio(sm); break;
            case 5: sm.updatePrices(); break;
            case 6: sm.addCompany(); break;
            case 7: pf.displayPLGraph(sm); break;
            case 8: pf.liveUpdate(sm, 2); break;
            case 9: cout << "Thank you for trading!\n"; return 0;
            default: cout << "Invalid choice! Try again.\n";
        }
    }
}