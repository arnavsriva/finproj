#include "stock.h"

using namespace std;

namespace fre
{
    stock::stock(const String& date,
                 const Vector& adjustedClose)
        : Date(date),
          adjusted_close(adjustedClose)
    {}

    String stock::getDate() const
    {
        return Date;
    }

    Vector stock::getAdjustedClose() const
    {
        return adjusted_close;
    }

    void stock::setDate(const String& date)
    {
        Date = date;
    }

    void stock::setAdjustedClose(const Vector& adjustedClose)
    {
        adjusted_close = adjustedClose;
    }

    void stock::setReportedEarnings(double reportedEarnings)
    {
        reported_earnings = reportedEarnings;
    }

    void stock::setEstimatedEarnings(double estimatedEings)
    {
        estimated_earnings = estimatedEings;
    }

    void stock::setSurpriseEarnings(double surpriseEings)
    {
        surprise_earnings = surpriseEings;
    }

    void stock::setSurprisePercent(double surprisePercent)
    {
        surprise_percent = surprisePercent;
    }

    void stock::setEarningsDate(const string& earningsDate)
    {
        earnings_date = earningsDate;
    }

    void stock::setPeriodEnding(const string& periodEnding)
    {
        period_ending = periodEnding;
    }

    void stock::setTicker(const string& tick)
    {
        ticker = tick;
    }

    void stock::setSector(const string& sector_)
    {
        sector = sector_;
    }

    void stock::setGroup(const string& group_)
    {
        group = group_;
    }

    double stock::getReportedEarnings() const
    {
        return reported_earnings;
    }

    double stock::getEstimatedEarnings() const
    {
        return estimated_earnings;
    }

    double stock::getSurpriseEarnings() const
    {
        return surprise_earnings;
    }

    double stock::getSurprisePercent() const
    {
        return surprise_percent;
    }

    string stock::getEarningsDate() const
    {
        return earnings_date;
    }

    string stock::getPeriodEnding() const
    {
        return period_ending;
    }

    string stock::getTicker() const
    {
        return ticker;
    }

    string stock::getSector() const
    {
        return sector;
    }

    string stock::getGroup() const
    {
        return group;
    }
}
