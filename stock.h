#pragma once

#include <iostream>
#include <vector>
#include <map>
#include <string>

using namespace std;

namespace fre
{
    typedef vector<string> String;
    typedef vector<double>  Vector;
    typedef vector<Vector>  Matrix;

    class stock
    {
      protected:
        String Date;
        Vector adjusted_close;

        double reported_earnings  = 0.0;
        double estimated_earnings = 0.0;
        double surprise_earnings  = 0.0;
        double surprise_percent   = 0.0;

        string earnings_date;
        string period_ending;
        string ticker;

        string sector;
        string group;

      public:
        stock() {}

        stock(const String& date,
              const Vector& adjustedClose);

        String getDate()          const;
        Vector getAdjustedClose() const;

        void setDate(const String& date);
        void setAdjustedClose(const Vector& adjustedClose);

        void setReportedEarnings(double reportedEarnings);
        void setEstimatedEarnings(double estimatedEarnings);
        void setSurpriseEarnings(double surpriseEarnings);
        void setSurprisePercent(double surprisePercent);
        void setEarningsDate(const string& earningsDate);
        void setPeriodEnding(const string& periodEnding);
        void setTicker(const string& tick);

        void setSector(const string& sector_);
        void setGroup(const string& group_);

        double getReportedEarnings()  const;
        double getEstimatedEarnings() const;
        double getSurpriseEarnings()  const;
        double getSurprisePercent()   const;
        string getEarningsDate()      const;
        string getPeriodEnding()      const;
        string getTicker()            const;

        string getSector() const;
        string getGroup()  const;
    };
}
