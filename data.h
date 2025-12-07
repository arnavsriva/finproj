#pragma once

#include <stdio.h>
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
#include <limits>
#include "stock.h"

namespace fre
{
    struct MemoryStruct
    {
        char*  memory;
        size_t size;
    };

    // Load earnings and surprise percentages into stock_map
    void loadEarnings(std::map<std::string, stock>& stock_map);

    // Retrieve 2N+1 days of historical data around earnings date for all stocks.
    // Asks user for N (30–60) inside and returns N by reference.
    void fetchData(std::map<std::string, stock>& stock_map, int& N);

    // Load sector info into each stock in stock_map.
    void loadSectors(std::map<std::string, stock>& stock_map);

    // Fetch IWV benchmark adjusted close prices over the global date range
    // implied by earnings dates and N.
    void fetchBenchmarkData(std::map<std::string, double>& iwv_prices,
                            const std::map<std::string, stock>& stock_map,
                            int N);

    // Display info for a single stock (prices, cumulative returns, earnings, group)
    void oneStock(std::map<std::string, stock>& stock_map, std::string symbol);
}
