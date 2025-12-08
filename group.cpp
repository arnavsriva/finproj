#include "group.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>

using namespace std;

namespace fre
{
    void buildSectorNeutralGroups(map<string, stock>& stock_map,
                                  map<string, stock>& beat,
                                  map<string, stock>& meet,
                                  map<string, stock>& miss)
    {
        map<string, vector<stock*>> sector_to_stocks;

        for (auto& ticker_stock_pair : stock_map) {
            const string& ticker   = ticker_stock_pair.first;
            stock&        stockRef = ticker_stock_pair.second;

            if (ticker == "IWV") continue;
            if (stockRef.getSector().empty()) continue;

            sector_to_stocks[stockRef.getSector()].push_back(&stockRef);
        }

        beat.clear();
        meet.clear();
        miss.clear();

        for (auto& sector_entry : sector_to_stocks) {
            vector<stock*>& sector_stocks = sector_entry.second;
            int num_stocks = static_cast<int>(sector_stocks.size());
            if (num_stocks == 0) continue;

            sort(sector_stocks.begin(), sector_stocks.end(),
                 [](stock* left, stock* right) {
                     return left->getSurprisePercent() > right->getSurprisePercent();
                 });

            int outlier_count = static_cast<int>(num_stocks * 0.02);
            int start_index   = outlier_count;
            int end_index     = num_stocks - outlier_count;

            if (start_index >= end_index) {
                start_index = 0;
                end_index   = num_stocks;
            }

            int usable_count = end_index - start_index;
            if (usable_count <= 0) continue;

            int base_count = usable_count / 3;
            int remainder  = usable_count % 3;

            int beat_count = base_count + (remainder > 0 ? 1 : 0);
            int meet_count = base_count + (remainder > 1 ? 1 : 0);
            int miss_count = usable_count - beat_count - meet_count;

            int current_index = start_index;

            for (int i = 0; i < beat_count && current_index < end_index; ++i, ++current_index) {
                stock* s = sector_stocks[current_index];
                s->setGroup("Beat");
                beat[s->getTicker()] = *s;
            }

            for (int i = 0; i < meet_count && current_index < end_index; ++i, ++current_index) {
                stock* s = sector_stocks[current_index];
                s->setGroup("Meet");
                meet[s->getTicker()] = *s;
            }

            for (int i = 0; i < miss_count && current_index < end_index; ++i, ++current_index) {
                stock* s = sector_stocks[current_index];
                s->setGroup("Miss");
                miss[s->getTicker()] = *s;
            }
        }
    }
}
