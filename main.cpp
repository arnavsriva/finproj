#include <iostream>
#include <map>
#include <limits>

#include "stock.h"
#include "data.h"
#include "group.h"
#include "bootstrap.h"

using namespace std;
using namespace fre;

void printMenu()
{
    cout << "\n==================== MENU ====================\n";
    cout << "1. Enter N and retrieve 2N+1 days of historical prices\n";
    cout << "2. Pull information for one stock\n";
    cout << "3. Show expected AAR, AAR-STD, expected CAAR, CAAR-STD for one group\n";
    cout << "4. Display expected CAAR chart for all three groups (gnuplot X11)\n";
    cout << "5. Exit\n";
    cout << "==============================================\n";
    cout << "Enter choice: ";
}

int main()
{
    try {
        map<string, stock> stock_map;
        map<string, stock> beat;
        map<string, stock> meet;
        map<string, stock> miss;

        // Step 1: Load earnings and sectors (no network)
        cout << "Loading earnings data...\n";
        loadEarnings(stock_map);
        cout << "Loaded earnings for " << stock_map.size() << " tickers.\n";

        cout << "Loading sectors...\n";
        loadSectors(stock_map);
        cout << "Sectors loaded.\n";

        // Build Beat / Meet / Miss groups (sector-neutral)
        cout << "Building sector-neutral groups...\n";
        buildSectorNeutralGroups(stock_map, beat, meet, miss);
        cout << "Beat group size: " << beat.size() << "\n";
        cout << "Meet group size: " << meet.size() << "\n";
        cout << "Miss group size: " << miss.size() << "\n";

        bool dataFetched        = false;
        bool benchmarkFetched   = false;
        bool bootstrapComputed  = false;

        int N = 0;

        map<string, double> iwv_prices;
        GroupResult beatRes, meetRes, missRes;
        Matrix statsMatrix;

        while (true)
        {
            printMenu();

            int choice;
            cin >> choice;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid input. Try again.\n";
                continue;
            }

            if (choice == 1)
            {
                // Retrieve 2N+1 days for all stocks
                fetchData(stock_map, N);
                dataFetched = true;

                // Fetch IWV benchmark
                fetchBenchmarkData(iwv_prices, stock_map, N);
                benchmarkFetched = true;

                // 🔥 REBUILD GROUPS HERE so Beat/Meet/Miss stocks have price history
                buildSectorNeutralGroups(stock_map, beat, meet, miss);

                bootstrapComputed = false; // N changed => recompute
            }
            else if (choice == 2)
            {
                if (!dataFetched) {
                    cout << "Please first choose option 1 to fetch historical data.\n";
                    continue;
                }

                cout << "Enter stock ticker symbol (e.g., AAPL): ";
                string symbol;
                cin >> symbol;

                oneStock(stock_map, symbol);

                cout << "Beat size: " << beat.size() << endl;
                cout << "Meet size: " << meet.size() << endl;
                cout << "Miss size: " << miss.size() << endl;
            }

            else if (choice == 3)
            {
                if (!dataFetched || !benchmarkFetched) {
                    cout << "Please first choose option 1 to fetch historical & benchmark data.\n";
                    continue;
                }

                if (!bootstrapComputed) {
                    cout << "Running bootstrap (this may take a while)...\n";
                    int numSamples = 40;
                    bootstrapGroup(beat, iwv_prices, N, numSamples, beatRes);
                    bootstrapGroup(meet, iwv_prices, N, numSamples, meetRes);
                    bootstrapGroup(miss, iwv_prices, N, numSamples, missRes);
                    buildStatsMatrix(beatRes, meetRes, missRes, N, statsMatrix);
                    bootstrapComputed = true;
                    cout << "Bootstrap completed.\n";
                }

                cout << "Select group: 1 = Beat, 2 = Meet, 3 = Miss: ";
                int g;
                cin >> g;
                if (cin.fail() || g < 1 || g > 3) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Invalid group.\n";
                    continue;
                }

                int row = g - 1;
                cout << "\nGroup " << g << " statistics (around event center):\n";
                cout << "Expected AAR     : " << statsMatrix[row][0] << "\n";
                cout << "AAR-STD          : " << statsMatrix[row][1] << "\n";
                cout << "Expected CAAR    : " << statsMatrix[row][2] << "\n";
                cout << "CAAR-STD         : " << statsMatrix[row][3] << "\n";
            }
            else if (choice == 4)
            {
                if (!dataFetched || !benchmarkFetched) {
                    cout << "Please first choose option 1 to fetch historical & benchmark data.\n";
                    continue;
                }

                if (!bootstrapComputed) {
                    cout << "Running bootstrap (this may take a while)...\n";
                    int numSamples = 40;
                    bootstrapGroup(beat, iwv_prices, N, numSamples, beatRes);
                    bootstrapGroup(meet, iwv_prices, N, numSamples, meetRes);
                    bootstrapGroup(miss, iwv_prices, N, numSamples, missRes);
                    buildStatsMatrix(beatRes, meetRes, missRes, N, statsMatrix);
                    bootstrapComputed = true;
                    cout << "Bootstrap completed.\n";
                }

                cout << "Launching gnuplot CAAR chart (Beat / Meet / Miss)...\n";
                plotCAAR(beatRes, meetRes, missRes, N);
            }
            else if (choice == 5)
            {
                cout << "Exiting program.\n";
                break;
            }
            else
            {
                cout << "Invalid choice. Try again.\n";
            }
        }
    }
    catch (const exception& ex) {
        cerr << "Exception: " << ex.what() << endl;
        return -1;
    }

    return 0;
}
