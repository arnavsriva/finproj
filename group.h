#pragma once

#include <map>
#include <vector>
#include <string>
#include "stock.h"

using namespace std;

namespace fre
{
    // Build sector-neutral Beat / Meet / Miss groups from stock_map
    void buildSectorNeutralGroups(map<string, stock>& stock_map,
                                  map<string, stock>& beat,
                                  map<string, stock>& meet,
                                  map<string, stock>& miss);
}
