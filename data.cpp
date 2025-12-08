#include <stdio.h>
#include <stdlib.h>
#include <cstring>
#include <string>
#include <iostream>
#include <sstream>
#include <vector>
#include <locale>
#include <iomanip>
#include <fstream>
#include <curl/curl.h>
#include <map>
#include <stdexcept>
#include <limits>

#include "stock.h"
#include "data.h"

using namespace std;
using namespace fre;

const char* russell3000SymbolFile = "Russell3000EarningsAnnouncements.csv";
const char* sectorFile            = "iShares-Russell-3000-ETF_fund.csv";

namespace fre
{
    // ---------- CSV Earnings Loader ------------------------------------------------

    void loadEarnings(map<string, stock>& stock_map)
    {
        ifstream fin(russell3000SymbolFile, ios::in);
        if (!fin.is_open()) {
            cerr << "Failed to open earnings file: " << russell3000SymbolFile << endl;
            return;
        }

        string line;
        if (!getline(fin, line)) return;

        string ticker, earningsDate, periodEnding;
        string estimatedEarnings, reportedEarnings, surpriseEarnings, surprisePercent;

        while (getline(fin, line))
        {
            if (line.empty()) continue;
            stringstream ss(line);

            getline(ss, ticker, ',');
            getline(ss, earningsDate, ',');
            getline(ss, periodEnding, ',');
            getline(ss, estimatedEarnings, ',');
            getline(ss, reportedEarnings, ',');
            getline(ss, surpriseEarnings, ',');
            getline(ss, surprisePercent, ',');

            if (ticker.empty()) continue;

            stock temp_stock;
            temp_stock.setTicker(ticker);
            temp_stock.setEarningsDate(earningsDate);
            temp_stock.setPeriodEnding(periodEnding);

            try {
                temp_stock.setEstimatedEarnings(stod(estimatedEarnings));
                temp_stock.setReportedEarnings(stod(reportedEarnings));
                temp_stock.setSurpriseEarnings(stod(surpriseEarnings));
                temp_stock.setSurprisePercent(stod(surprisePercent));
            }
            catch (...) {
                // Skip malformed numeric lines
                continue;
            }

            stock_map[ticker] = temp_stock;
        }
    }

    // ---------- API Token Helper ---------------------------------------------------

    static string read_api_token(const string& filename)
    {
        ifstream fin(filename);
        string token;
        if (fin.is_open()) {
            getline(fin, token);
            fin.close();
        } else {
            throw runtime_error("Failed to open API token file: " + filename);
        }
        return token;
    }

    // ---------- CURL Memory Helpers ------------------------------------------------

    void* myrealloc(void* ptr, size_t size)
    {
        if (ptr)
            return realloc(ptr, size);
        else
            return malloc(size);
    }

    int write_data2(void* ptr, size_t size, size_t nmemb, void* data)
    {
        size_t realsize = size * nmemb;
        struct MemoryStruct* mem = (struct MemoryStruct*)data;
        mem->memory = (char*)myrealloc(mem->memory, mem->size + realsize + 1);
        if (mem->memory) {
            memcpy(&(mem->memory[mem->size]), ptr, realsize);
            mem->size += realsize;
            mem->memory[mem->size] = 0;
        }
        return (int)realsize;
    }

    // ---------- Date Helper --------------------------------------------------------

    static string add_days(const string& date, int days)
    {
        tm t = {};
        stringstream ss(date);
        ss >> get_time(&t, "%Y-%m-%d");
        time_t time_value = mktime(&t);

        time_value += days * 24 * 3600;

        tm* tm_ptr = localtime(&time_value);
        char buf[11];
        strftime(buf, sizeof(buf), "%Y-%m-%d", tm_ptr);
        return string(buf);
    }

    // ---------- Parse EOD CSV into stock object -----------------------------------

    static void write_stock_data(stringstream& sData, stock* ticker)
    {
        String Date;
        Vector adjustedClose;

        string sDate, sAdjClose;
        string line;

        while (getline(sData, line)) {
            unsigned long long dash = line.find('-');
            if (dash != std::string::npos)
            {
                stringstream ss(line);
                getline(ss, sDate, ',');          // date
                Date.push_back(sDate);

                // Skip Open, High, Low, Close
                ss.ignore(numeric_limits<streamsize>::max(), ',');
                ss.ignore(numeric_limits<streamsize>::max(), ',');
                ss.ignore(numeric_limits<streamsize>::max(), ',');
                ss.ignore(numeric_limits<streamsize>::max(), ',');

                // Adj Close
                getline(ss, sAdjClose, ',');
                try {
                    adjustedClose.push_back(stod(sAdjClose));
                }
                catch (...) {
                    // Skip malformed line
                }
            }
        }
        ticker->setDate(Date);
        ticker->setAdjustedClose(adjustedClose);
    }

    // ---------- Fetch 2N+1 prices for each stock ----------------------------------

    void fetchData(map<string, stock>& stock_map, int& N)
    {
        cout << "Enter N (must be between 30 and 60): ";
        while (true)
        {
            cin >> N;

            if (cin.fail() || N < 30 || N > 60)
            {
                cin.clear();
                cin.ignore(100, '\n');
                cout << "Invalid input. Please enter N between 30 and 60: ";
                continue;
            }
            break;
        }

        cout << "\nRetrieving " << (2 * N + 1)
             << " days of historical data around earnings date...\n";

        CURL*  handle;
        CURLcode status;
        curl_global_init(CURL_GLOBAL_ALL);
        handle = curl_easy_init();

        const string api_token_file = "api_token.txt";
        string api_token = read_api_token(api_token_file);

        if (!handle) {
            throw runtime_error("Curl initialization failed.");
        }

        string base_url = "https://eodhistoricaldata.com/api/eod/";

        int total  = (int)stock_map.size();
        int count  = 0;

        auto showProgress = [&](int current, int total) {
            int barWidth = 40;
            float progress = float(current) / total;
            int pos = int(barWidth * progress);

            cout << "\r[";
            for (int i = 0; i < barWidth; ++i) {
                if (i < pos) cout << "#";
                else         cout << "-";
            }
            cout << "]" << setw(3) << int(progress * 100.0)
                 << "% (" << current << "/" << total << ")";
            cout.flush();
        };

        for (auto& entry : stock_map)
        {
            count++;
            showProgress(count, total);

            string symbol = entry.first;
            stock* ticker = &entry.second;

            if (ticker->getEarningsDate().empty())
                continue;

            struct MemoryStruct data;
            data.memory = NULL;
            data.size   = 0;

            string start_date = add_days(ticker->getEarningsDate(), -N);
            string end_date   = add_days(ticker->getEarningsDate(),  N);

            string url_request = base_url + symbol + ".US?" +
                                 "from=" + start_date +
                                 "&to="   + end_date +
                                 "&api_token=" + api_token +
                                 "&period=d";

            curl_easy_setopt(handle, CURLOPT_URL, url_request.c_str());
            curl_easy_setopt(handle, CURLOPT_USERAGENT, "Mozilla/5.0");
            curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 0);
            curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 0);
            curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, write_data2);
            curl_easy_setopt(handle, CURLOPT_WRITEDATA, (void*)&data);

            status = curl_easy_perform(handle);

            if (status != CURLE_OK) {
                free(data.memory);
                cerr << "\nWarning: curl_easy_perform() failed for " << symbol
                     << ": " << curl_easy_strerror(status) << "\n";
                continue;
            }

            stringstream sData;
            sData.str(data.memory ? data.memory : "");
            write_stock_data(sData, ticker);

            free(data.memory);
        }

        cout << "\n\nLoading complete!\n";
        curl_easy_cleanup(handle);
        curl_global_cleanup();
    }

    // ---------- Load Sectors -------------------------------------------------------

    void loadSectors(map<string, stock>& stock_map)
    {
        ifstream fin(sectorFile, ios::in);
        if (!fin.is_open()) {
            cerr << "Failed to open sector file: " << sectorFile << endl;
            return;
        }

        string line;
        if (!getline(fin, line)) {
            return;
        }

        while (getline(fin, line)) {
            if (line.empty()) continue;

            stringstream ss(line);
            string ticker, name, sector;

            if (!getline(ss, ticker, ',')) continue;
            if (!getline(ss, name,   ',')) continue;
            if (!getline(ss, sector, ',')) continue;

            if (ticker.empty()) continue;

            auto it = stock_map.find(ticker);
            if (it != stock_map.end()) {
                it->second.setSector(sector);
            }
        }
    }

    // ---------- Fetch IWV Benchmark Once ------------------------------------------

    void fetchBenchmarkData(map<string, double>& iwv_prices,
                            const map<string, stock>& stock_map,
                            int N)
    {
        iwv_prices.clear();

        // Find earliest and latest earnings dates (lexicographical comparison works for YYYY-MM-DD)
        bool first = true;
        string minDate, maxDate;

        for (const auto& kv : stock_map)
        {
            const stock& s = kv.second;
            string ed = s.getEarningsDate();
            if (ed.empty()) continue;

            if (first) {
                minDate = maxDate = ed;
                first   = false;
            } else {
                if (ed < minDate) minDate = ed;
                if (ed > maxDate) maxDate = ed;
            }
        }

        if (first) {
            cerr << "No earnings dates found for benchmark range.\n";
            return;
        }

        string start_date = add_days(minDate, -N);
        string end_date   = add_days(maxDate,  N);

        cout << "\nFetching IWV benchmark from " << start_date
             << " to " << end_date << "...\n";

        CURL* handle;
        CURLcode status;
        curl_global_init(CURL_GLOBAL_ALL);
        handle = curl_easy_init();

        const string api_token_file = "api_token.txt";
        string api_token = read_api_token(api_token_file);

        if (!handle) {
            throw runtime_error("Curl initialization failed for IWV.");
        }

        string base_url = "https://eodhistoricaldata.com/api/eod/";
        string url_request = base_url + "IWV.US?" +
                             "from=" + start_date +
                             "&to="   + end_date +
                             "&api_token=" + api_token +
                             "&period=d";

        struct MemoryStruct data;
        data.memory = NULL;
        data.size   = 0;

        curl_easy_setopt(handle, CURLOPT_URL, url_request.c_str());
        curl_easy_setopt(handle, CURLOPT_USERAGENT, "Mozilla/5.0");
        curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 0);
        curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 0);
        curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, write_data2);
        curl_easy_setopt(handle, CURLOPT_WRITEDATA, (void*)&data);

        status = curl_easy_perform(handle);

        if (status != CURLE_OK) {
            free(data.memory);
            cerr << "curl_easy_perform() failed for IWV: "
                 << curl_easy_strerror(status) << endl;
            curl_easy_cleanup(handle);
            curl_global_cleanup();
            return;
        }

        string line;
        stringstream sData;
        sData.str(data.memory ? data.memory : "");

        while (getline(sData, line)) {
            unsigned long long dash = line.find('-');
            if (dash == std::string::npos) continue;

            string sDate, sAdjClose;
            stringstream ss(line);

            getline(ss, sDate, ',');  // date

            // Skip Open, High, Low, Close
            ss.ignore(numeric_limits<streamsize>::max(), ',');
            ss.ignore(numeric_limits<streamsize>::max(), ',');
            ss.ignore(numeric_limits<streamsize>::max(), ',');
            ss.ignore(numeric_limits<streamsize>::max(), ',');

            getline(ss, sAdjClose, ',');

            try {
                double adj = stod(sAdjClose);
                iwv_prices[sDate] = adj;
            }
            catch (...) {
                continue;
            }
        }

        free(data.memory);
        curl_easy_cleanup(handle);
        curl_global_cleanup();

        cout << "IWV benchmark prices loaded: " << iwv_prices.size() << " days.\n";
    }

    // ---------- Display One Stock --------------------------------------------------

    void oneStock(map<string, stock>& stock_map, string symbol)
    {
        auto it = stock_map.find(symbol);
        if (it == stock_map.end())
        {
            cout << "Error: " << symbol << " not found in stock_map.\n";
            return;
        }

        stock& ticker = it->second;

        auto dates = ticker.getDate();
        auto adj   = ticker.getAdjustedClose();

        cout << "------ Daily Adjusted Closing Prices -----\n";
        for (size_t i = 0; i < dates.size(); ++i)
            cout << dates[i] << " : " << adj[i] << "\n";
        cout << "\n";

        cout << "------ Cumulative Daily Returns -----\n";
        if (!adj.empty()) {
            double P0 = adj[0];
            for (size_t i = 0; i < adj.size(); ++i)
            {
                double ret = P0 > 0.0 ? (adj[i] / P0 - 1.0) : 0.0;
                cout << dates[i] << " : " << ret << "\n";
            }
        }
        cout << "\n";

        cout << "Group: " << ticker.getGroup() << "\n";

        cout << "Earnings Announcement Date: " << ticker.getEarningsDate() << "\n";
        cout << "Period Ending: " << ticker.getPeriodEnding() << "\n";
        cout << "Estimated Earnings: " << ticker.getEstimatedEarnings() << "\n";
        cout << "Reported Earnings: " << ticker.getReportedEarnings() << "\n";
        cout << "Surprise Earnings: " << ticker.getSurpriseEarnings() << "\n";
        cout << "Surprise Percent: " << ticker.getSurprisePercent() << "\n";
    }
}
