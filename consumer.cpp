/*
The consumer is to print the current price of each commodity, along with the average of the current and
past 4 readings. An Up/Down arrow to show whether the current Price (AvgPrice) got increased or
decreased from the prior one. Until you receive current prices, use 0.00 for the current price of any
commodity.
For simplicity, let’s limit the commodities to GOLD, SILVER, CRUDEOIL, NATURALGAS, ALUMINIUM,
COPPER, NICKEL, LEAD, ZINC, MENTHAOIL, and COTTON. Show the commodities in alphabetical
order. While running the consumer, you will specify the following command line argument:
• Bounded-Buffer Size (number of entries); N – an integer.

<look at the image in the pdf for the output format>
*/

#include <cstdio>
#include <cstring>
#include <string>

using namespace std;

constexpr const int MAX_COMMODITY_NAME_LENGTH = 10;
constexpr const int COMMODITIES_COUNT = 11;
constexpr const char *upArrow = "\u2191"; // unicode for up arrow
constexpr const char *downArrow = "\u2193"; // unicode for down arrow

enum Commodity
{
    ALUMINIUM = 0,
    COPPER = 1,
    COTTON = 2,
    CRUDEOIL = 3,
    GOLD = 4,
    LEAD = 5,
    MENTHAOIL = 6,
    NATURALGAS = 7,
    NICKEL = 8,
    SILVER = 9,
    ZINC = 10,
};

struct History
{
    double prices[4];
    int fistInIndex = 0;
    bool firstFill = false;
};

History pricesHistory[COMMODITIES_COUNT]; // save 4 prices for each commodity

double getAverageThenUpdatePrice(History commodityHistory, double currentPrice)
{
    double averagePrice = (commodityHistory.prices[0] + commodityHistory.prices[1] + commodityHistory.prices[2] + commodityHistory.prices[3] + currentPrice) / 5;

    if (!commodityHistory.firstFill)
    {
        commodityHistory.prices[commodityHistory.fistInIndex] = currentPrice;
        commodityHistory.fistInIndex = (commodityHistory.fistInIndex + 1) % 4;
        if (commodityHistory.fistInIndex == 0)
        {
            commodityHistory.firstFill = true;
        } // first index is correctly pointing to the first entery
    }
    else
    {
        commodityHistory.prices[commodityHistory.fistInIndex] = currentPrice;
        commodityHistory.fistInIndex = (commodityHistory.fistInIndex + 1) % 4;
    }

    return averagePrice;
}

constexpr const char *commodityNames[COMMODITIES_COUNT] = {
    "ALUMINIUM",
    "COPPER",
    "COTTON",
    "CRUDEOIL",
    "GOLD",
    "LEAD",
    "MENTHAOIL",
    "NATURALGAS",
    "NICKEL",
    "SILVER",
    "ZINC"};

double getCurrentPrice(Commodity commodity)
{
    // pass, yet to be implemented
    return 0.0;
}

static int max_int(int a, int b)
{
    return (a > b) ? a : b;
}

static void print_chars(char ch, int count)
{
    for (int i = 0; i < count; ++i)
    {
        std::putchar(ch);
    }
}

void printTableFormat(int maxPriceLength, int maxAvgPriceLength)
{
    const char *commHeader = "Commodity";
    const char *priceHeader = "Price";
    const char *avgHeader = "AvgPrice";

    int commInner = MAX_COMMODITY_NAME_LENGTH + 2;                               // +2 for padding
    int priceInner = max_int(maxPriceLength, (int)std::strlen(priceHeader)) + 4; // +4 for padding
    int avgInner = max_int(maxAvgPriceLength, (int)std::strlen(avgHeader)) + 4;  // +4 for padding

    int borderWidth = commInner + 1 + priceInner + 1 + avgInner; // counted them

    // border line
    std::putchar('+');
    print_chars('-', borderWidth);
    std::printf("+\n");

    // headers
    std::printf("| %-*s |  %-*s  |  %-*s  |\n",
                commInner - 2, commHeader,
                priceInner - 4, priceHeader,
                avgInner - 4, avgHeader);

    // border line
    std::putchar('+');
    print_chars('-', borderWidth);
    std::printf("+\n");

    // rows with placeholder 0.00 values
    for (int i = 0; i < COMMODITIES_COUNT; i++)
    {
        std::printf("| %-*s |  %-*s |  %-*s |\n",
                    commInner - 2, commodityNames[i],
                    priceInner - 3, "0.00",
                    avgInner - 3, "0.00");
    }

    // border line
    std::putchar('+');
    print_chars('-', borderWidth);
    std::printf("+\n");
}

void updateCommodityPrice(int commodityIndex, double newPrice)
{

}

int main(int argc, char *argv[])
{
    // if (argc != 2)
    // {
    //     printf("wrong number of arguments\n");
    //     printf("Usage: %s <bufferSize>\n", argv[0]);
    //     return 1;
    // }

    // int bufferSize = stoi(argv[1]);

    // Print the table header with placeholder values
    printTableFormat(3, 3); // Assuming max price length is 5 and max avg price length is 8 for formatting

    // Main loop to read prices and update the table would go here
    // For now, we just print the header and exit

    return 0;
}