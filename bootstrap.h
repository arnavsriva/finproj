#pragma once

#include <map>
#include <vector>
#include <string>
#include "stock.h"

namespace fre
{
    // ========== Helper structs ==========

    struct GroupResult
    {
        Vector AAR_mean;
        Vector AAR_std;
        Vector CAAR_mean;
        Vector CAAR_std;
    };

    // ========== Part 3(a): Random Sampling ==========

    // Randomly sample M tickers from a group (Beat / Meet / Miss).
    std::vector<std::string> sampleStocks(const std::map<std::string, stock>& group,
                                          int M = 30);

    // ========== Part 3(b): History Check ==========

    // Check if a stock has exactly 2N+1 adjusted close prices loaded.
    bool hasEnoughHistory(const stock& s, int N);

    // ========== Part 3(c) & 3(d): Returns ==========

    // Compute daily log returns R_t = log(P_t / P_{t-1}).
    // Used for both Rit (per stock) and Rmt (benchmark).
    Vector computeReturns(const Vector& prices);

    // ========== Part 3(e): Abnormal Returns ==========

    // AR_it = R_it - R_mt
    Vector computeAbnormal(const Vector& Ri, const Vector& Rm);

    // ========== Bootstrapping for a single group ==========

    // Perform bootstrapping for one group:
    // - Randomly selects 30 stocks per run
    // - Computes AAR_t and CAAR_t for each run
    // - Aggregates over numSamples runs into mean & std time series
    void bootstrapGroup(const std::map<std::string, stock>& group,
                        const std::map<std::string, double>& iwv_prices,
                        int N,
                        int numSamples,
                        GroupResult& outResult);

    // ========== Stats Matrix (3 x 4) ==========

    // Build a 3x4 matrix of summary stats:
    // row 0: Beat, row 1: Meet, row 2: Miss
    // col 0: expected AAR (at event center)
    // col 1: AAR-STD
    // col 2: expected CAAR
    // col 3: CAAR-STD
    void buildStatsMatrix(const GroupResult& beatRes,
                          const GroupResult& meetRes,
                          const GroupResult& missRes,
                          int N,
                          Matrix& statsMatrix);

    // ========== Gnuplot Visualization ==========

    // Plot expected CAAR for all three groups in one X11 window.
    void plotCAAR(const GroupResult& beatRes,
                  const GroupResult& meetRes,
                  const GroupResult& missRes,
                  int N);
}
