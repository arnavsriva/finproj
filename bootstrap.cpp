#include "bootstrap.h"
#include <random>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <cstdio>   // for popen / pclose
#include <iostream>

using namespace std;

namespace fre
{
    // ====================== Sampling (3a) ======================

    vector<string> sampleStocks(const map<string, stock>& group, int M)
    {
        vector<string> tickers;
        tickers.reserve(group.size());

        for (const auto& kv : group)
            tickers.push_back(kv.first);

        if ((int)tickers.size() < M)
            throw runtime_error("Group does not contain enough stocks to sample "
                                + to_string(M) + " stocks.");

        random_device rd;
        mt19937 gen(rd());
        shuffle(tickers.begin(), tickers.end(), gen);

        return vector<string>(tickers.begin(), tickers.begin() + M);
    }

    // ====================== History Check (3b) =================

    bool hasEnoughHistory(const stock& s, int /*N*/)
    {
        // Simply require at least 2 prices so we can form at least 1 return
        return s.getAdjustedClose().size() >= 2;
    }

    // ====================== Returns (3c & 3d) ==================

    Vector computeReturns(const Vector& prices)
    {
        Vector R;
        if (prices.size() < 2) return R;

        R.reserve(prices.size() - 1);
        for (size_t i = 1; i < prices.size(); ++i)
        {
            double pt   = prices[i];
            double pt_1 = prices[i - 1];

            if (pt_1 <= 0.0)
                throw runtime_error("Non-positive price encountered in computeReturns.");

            R.push_back(log(pt / pt_1));
        }
        return R;
    }

    // ====================== Abnormal Returns (3e) ==============

    Vector computeAbnormal(const Vector& Ri, const Vector& Rm)
    {
        if (Ri.size() != Rm.size())
            throw runtime_error("Ri and Rm must have the same length in computeAbnormal.");

        Vector AR;
        AR.reserve(Ri.size());

        for (size_t i = 0; i < Ri.size(); ++i)
            AR.push_back(Ri[i] - Rm[i]);

        return AR;
    }

    // ====================== IWV Returns Per Stock ==============

    // For a given stock, compute IWV returns using the same dates
    // as the stock's price series (so event time aligns).
    static Vector computeBenchmarkReturnsForStock(const stock& s,
                                                  const map<string, double>& iwv_prices)
    {
        const String& dates = s.getDate();
        if (dates.size() < 2) return Vector();

        Vector iwvP;
        iwvP.reserve(dates.size());

        for (const auto& d : dates)
        {
            auto it = iwv_prices.find(d);
            if (it == iwv_prices.end())
                throw runtime_error("Missing IWV price for date " + d);

            iwvP.push_back(it->second);
        }

        return computeReturns(iwvP);
    }

    // ====================== Mean/Std Helper ====================

    static void computeMeanStd(const vector<Vector>& samples, Vector& mean, Vector& stddev)
    {
        if (samples.empty()) {
            mean.clear();
            stddev.clear();
            return;
        }

        // Use the minimum length across all samples
        size_t L = samples[0].size();
        for (const auto& v : samples) {
            if (v.size() < L)
                L = v.size();
        }

        if (L == 0) {
            mean.clear();
            stddev.clear();
            return;
        }

        mean.assign(L, 0.0);
        stddev.assign(L, 0.0);

        const size_t S = samples.size();

        // Mean
        for (const auto& v : samples) {
            for (size_t i = 0; i < L; ++i)
                mean[i] += v[i];
        }
        for (size_t i = 0; i < L; ++i)
            mean[i] /= static_cast<double>(S);

        // Variance / std
        for (const auto& v : samples) {
            for (size_t i = 0; i < L; ++i) {
                double diff = v[i] - mean[i];
                stddev[i] += diff * diff;
            }
        }

        if (S > 1) {
            for (size_t i = 0; i < L; ++i)
                stddev[i] = std::sqrt(stddev[i] / static_cast<double>(S - 1));
        } else {
            for (size_t i = 0; i < L; ++i)
                stddev[i] = 0.0;
        }
    }


    // ====================== Bootstrapping One Group ============

    void bootstrapGroup(const map<string, stock>& group,
                        const map<string, double>& iwv_prices,
                        int N,
                        int numSamples,
                        GroupResult& outResult)
    {
        if (group.empty())
            throw runtime_error("Group is empty in bootstrapGroup.");

        vector<Vector> AAR_samples;
        vector<Vector> CAAR_samples;
        AAR_samples.reserve(numSamples);
        CAAR_samples.reserve(numSamples);

        for (int sIdx = 0; sIdx < numSamples; ++sIdx)
        {
            // 3(a): sample 30 stocks
            auto tickers = sampleStocks(group, 30);

            Vector AAR;          // we will size this after we know windowLen
            int windowLen = -1;  // length of AR series we will use
            int validStocks = 0;

            for (const auto& ticker : tickers)
            {
                auto it = group.find(ticker);
                if (it == group.end()) continue;

                const stock& st = it->second;

                if (!hasEnoughHistory(st, N)) continue;

                const Vector& prices = st.getAdjustedClose();
                if (prices.size() < 2) continue;

                // Stock returns
                Vector Ri;
                try {
                    Ri = computeReturns(prices);
                } catch (...) {
                    continue;
                }
                if (Ri.size() < 2) continue;

                // Benchmark returns aligned to the same dates
                Vector Rm;
                try {
                    Rm = computeBenchmarkReturnsForStock(st, iwv_prices);
                } catch (...) {
                    continue;
                }
                if (Rm.empty()) continue;

                // Use minimum length so both series align
                size_t L = min(Ri.size(), Rm.size());
                if (L < 2) continue;

                // Fix windowLen for this bootstrap run based on first valid stock
                if (windowLen == -1) {
                    windowLen = static_cast<int>(L);
                    AAR.assign(windowLen, 0.0);
                } else if (static_cast<int>(L) < windowLen) {
                    // If this stock has shorter history than our current window,
                    // skip it to keep all AR series same length
                    continue;
                }

                // Abnormal returns for this stock
                Vector AR(windowLen);
                for (int t = 0; t < windowLen; ++t)
                    AR[t] = Ri[t] - Rm[t];

                // Add to AAR accumulator
                for (int t = 0; t < windowLen; ++t)
                    AAR[t] += AR[t];

                ++validStocks;
            }

            if (validStocks == 0 || windowLen <= 0) {
                cerr << "\nWarning: no valid stocks in one bootstrap sample – skipping.\n";
                continue;
            }

            // Average across stocks → AAR_t
            for (int t = 0; t < windowLen; ++t)
                AAR[t] /= static_cast<double>(validStocks);

            // Cumulative abnormal returns → CAAR_t
            Vector CAAR(windowLen, 0.0);
            double cum = 0.0;
            for (int t = 0; t < windowLen; ++t) {
                cum += AAR[t];
                CAAR[t] = cum;
            }

            AAR_samples.push_back(AAR);
            CAAR_samples.push_back(CAAR);
        }

        if (AAR_samples.empty()) {
            throw runtime_error("No valid bootstrap runs produced AAR in bootstrapGroup.");
        }

        // Aggregate into mean and std
        computeMeanStd(AAR_samples,  outResult.AAR_mean,  outResult.AAR_std);
        computeMeanStd(CAAR_samples, outResult.CAAR_mean, outResult.CAAR_std);
    }

    // ====================== Stats Matrix (3 x 4) ================

    void buildStatsMatrix(const GroupResult& beatRes,
                          const GroupResult& meetRes,
                          const GroupResult& missRes,
                          int N,
                          Matrix& statsMatrix)
    {
        statsMatrix = Matrix(3, Vector(4, 0.0));

        // Take event "center" index (roughly around t = 0)
        int centerIndex = N - 1;
        auto fillRow = [&](int row, const GroupResult& gr) {
            if ((int)gr.AAR_mean.size() <= centerIndex ||
                (int)gr.CAAR_mean.size() <= centerIndex)
                return;

            statsMatrix[row][0] = gr.AAR_mean[centerIndex];
            statsMatrix[row][1] = gr.AAR_std[centerIndex];
            statsMatrix[row][2] = gr.CAAR_mean[centerIndex];
            statsMatrix[row][3] = gr.CAAR_std[centerIndex];
        };

        fillRow(0, beatRes);
        fillRow(1, meetRes);
        fillRow(2, missRes);
    }

    // ====================== Gnuplot CAAR Plot ===================

    void plotCAAR(const GroupResult& beatRes,
                  const GroupResult& meetRes,
                  const GroupResult& missRes,
                  int N)
    {
        if (beatRes.CAAR_mean.empty() ||
            meetRes.CAAR_mean.empty() ||
            missRes.CAAR_mean.empty())
        {
            cerr << "CAAR results are empty. Run bootstrapping first.\n";
            return;
        }

        int windowLen = (int)beatRes.CAAR_mean.size();

        FILE* gp = popen("gnuplot -persist", "w");
        if (!gp) {
            cerr << "Failed to open gnuplot.\n";
            return;
        }

        fprintf(gp, "set title 'Expected CAAR for Beat / Meet / Miss'\n");
        fprintf(gp, "set xlabel 'Event Time (t)'\n");
        fprintf(gp, "set ylabel 'CAAR'\n");
        fprintf(gp, "set key left top\n");
        fprintf(gp, "plot '-' with lines title 'Beat', "
                    "'-' with lines title 'Meet', "
                    "'-' with lines title 'Miss'\n");

        // Beat
        for (int i = 0; i < windowLen; ++i) {
            int t = -N + 1 + i;
            fprintf(gp, "%d %f\n", t, beatRes.CAAR_mean[i]);
        }
        fprintf(gp, "e\n");

        // Meet
        for (int i = 0; i < windowLen; ++i) {
            int t = -N + 1 + i;
            fprintf(gp, "%d %f\n", t, meetRes.CAAR_mean[i]);
        }
        fprintf(gp, "e\n");

        // Miss
        for (int i = 0; i < windowLen; ++i) {
            int t = -N + 1 + i;
            fprintf(gp, "%d %f\n", t, missRes.CAAR_mean[i]);
        }
        fprintf(gp, "e\n");

        fflush(gp);
        pclose(gp);
    }
}
