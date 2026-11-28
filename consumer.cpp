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
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <csignal>
#include <string>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <semaphore.h>

using namespace std;

// SAME AS PRODUCER --------------------------------------------------
constexpr const int MAX_COMMODITY_NAME_LENGTH = 10;
constexpr const int MAX_PRODUCERS_COUNT = 20;
constexpr const char *SHM_NAME = "/LAB4_SHM";
constexpr const char *SEM_MUTEX_NAME = "/LAB4_MUTEX"; // protects the buffer + indices
constexpr const char *SEM_EMPTY_NAME = "/LAB4_EMPTY"; // counts free slots (initial = N)
constexpr const char *SEM_FULL_NAME = "/LAB4_FULL";   // counts filled slots (initial = 0)

sem_t *mutex;
sem_t *emptySlots;
sem_t *fullSlots;
void *mem;
size_t sharedMemorySize;

struct Commodity
{
    char name[MAX_COMMODITY_NAME_LENGTH + 1]; // +1 for null terminator
    double value;
};
struct SharedMemory
{
    int in_index = 0;
    int out_index = 0;
    int N;
};
// ----------------------------------------------------------------------------

constexpr const int COMMODITIES_COUNT = 11;
constexpr const char *upArrow = "\u2191";       // unicode for up arrow
constexpr const char *downArrow = "\u2193";     // unicode for down arrow
constexpr const char *greenColour = "\033[32m"; // ANSI escape code for green
constexpr const char *redColour = "\033[31m";   // ANSI escape code for red
constexpr const char *blueColour = "\033[34m";  // ANSI escape code for blue
constexpr const char *resetColour = "\033[0m";  // ANSI escape code for reset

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

struct History
{
    double prices[4] = {0.0, 0.0, 0.0, 0.0};
    int fistInIndex = 0;
    int count = 0;
};

struct CommodityState
{
    double currentPrice = 0.0;
    double avgPrice = 0.0;
    double prevPrice = 0.0;
    double prevAvgPrice = 0.0;
    bool hasReading = false;
    History history;
};

CommodityState commodityStates[COMMODITIES_COUNT];

double getAverageThenUpdatePrice(History &commodityHistory, double currentPrice)
{
    double sum = currentPrice;
    for (int i = 0; i < commodityHistory.count; ++i)
    {
        sum += commodityHistory.prices[i];
    }
    double averagePrice = sum / (commodityHistory.count + 1);

    commodityHistory.prices[commodityHistory.fistInIndex] = currentPrice;
    commodityHistory.fistInIndex = (commodityHistory.fistInIndex + 1) % 4; // like a queue

    if (commodityHistory.count < 4)
    {
        commodityHistory.count++;
    }

    return averagePrice;
}

void updateCommodityPrice(int commodityIndex, double newPrice)
{
    CommodityState &state = commodityStates[commodityIndex];

    if (state.hasReading)
    {
        state.prevPrice = state.currentPrice;
        state.prevAvgPrice = state.avgPrice;
    }
    else
    {
        state.prevPrice = 0.0;
        state.prevAvgPrice = 0.0;
    }

    state.currentPrice = newPrice;
    state.avgPrice = getAverageThenUpdatePrice(commodityStates[commodityIndex].history, newPrice);
    state.hasReading = true;
}

void printPriceRow(int i)
{
    const char *priceArrow;
    const char *priceColour;
    const char *avgPriceArrow;
    const char *avgPriceColour;

    if (commodityStates[i].hasReading && commodityStates[i].currentPrice > commodityStates[i].prevPrice)
    {
        priceArrow = upArrow;
        priceColour = greenColour;
    }
    else if (commodityStates[i].hasReading && commodityStates[i].currentPrice < commodityStates[i].prevPrice)
    {
        priceArrow = downArrow;
        priceColour = redColour;
    }
    else
    {
        priceArrow = " ";
        priceColour = blueColour;
    }

    if (commodityStates[i].hasReading && commodityStates[i].avgPrice > commodityStates[i].prevAvgPrice)
    {
        avgPriceArrow = upArrow;
        avgPriceColour = greenColour;
    }
    else if (commodityStates[i].hasReading && commodityStates[i].avgPrice < commodityStates[i].prevAvgPrice)
    {
        avgPriceArrow = downArrow;
        avgPriceColour = redColour;
    }
    else
    {
        avgPriceArrow = " ";
        avgPriceColour = blueColour;
    }

    printf("| %-10s | %s%7.2f%s%s | %s%7.2f%s%s |\n",
           commodityNames[i],
           priceColour, commodityStates[i].currentPrice, priceArrow, resetColour,
           avgPriceColour, commodityStates[i].avgPrice, avgPriceArrow, resetColour);
}

void printTable()
{
    printf("\e[1;1H\e[2J");

    const char *border = "+----------------------------------+";

    printf("%s\n", border);
    printf("| %-10s | %-8s | %-8s |\n", "Commodity", "Price", "AvgPrice");
    printf("%s\n", border);

    for (int i = 0; i < COMMODITIES_COUNT; i++)
    {
        printPriceRow(i);
    }

    printf("%s\n", border);
}

static int getCommodityIndex(const char *name)
{
    for (int i = 0; i < COMMODITIES_COUNT; ++i)
    {
        if (strcmp(commodityNames[i], name) == 0)
        {
            return i;
        }
    }
    return -1;
}

static void onSignal(int)
{
    sem_close(mutex);
    sem_close(emptySlots);
    sem_close(fullSlots);
    sem_unlink(SEM_MUTEX_NAME);
    sem_unlink(SEM_EMPTY_NAME);
    sem_unlink(SEM_FULL_NAME);
    munmap(mem, sharedMemorySize);
    shm_unlink(SHM_NAME);
    printf("\nconsumer stopped & shared resources removed\n");
    exit(0);
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("wrong number of arguments\n");
        printf("Usage: %s <bufferSize>\n", argv[0]);
        return 1;
    }

    int bufferSize = stoi(argv[1]);
    // int bufferSize = 40;

    // SAME AS PRODUCER --------------------------------------------------
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666); // read & write
    sharedMemorySize = sizeof(SharedMemory) + sizeof(Commodity) * bufferSize;
    if (shm_fd == -1)
    {
        perror("shm_open");
        return 1;
    }
    if (ftruncate(shm_fd, sharedMemorySize) == -1)
    {
        perror("ftruncate");
        return 1;
    }
    mem = mmap(nullptr, sharedMemorySize, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (mem == MAP_FAILED)
    {
        perror("mmap");
        return 1;
    }
    close(shm_fd);

    SharedMemory *shared = (SharedMemory *)mem;
    shared->N = bufferSize;
    Commodity *buffer = (Commodity *)(shared + 1);

    mutex = sem_open(SEM_MUTEX_NAME, O_CREAT, 0666, 1);
    emptySlots = sem_open(SEM_EMPTY_NAME, O_CREAT, 0666, (unsigned int)bufferSize);
    fullSlots = sem_open(SEM_FULL_NAME, O_CREAT, 0666, 0);
    if (mutex == SEM_FAILED || emptySlots == SEM_FAILED || fullSlots == SEM_FAILED)
    {
        perror("sem_open");
        return 1;
    }
    //----------------------------------------------------------------------------

    // Ctrl+C
    signal(SIGINT, onSignal);

    printTable(); // all 0.00 until the first prices arrive

    while (true)
    {
        sem_wait(fullSlots);
        sem_wait(mutex);

        Commodity e = buffer[shared->out_index];
        shared->out_index = (shared->out_index + 1) % shared->N;

        sem_post(mutex);
        sem_post(emptySlots);

        e.name[MAX_COMMODITY_NAME_LENGTH] = '\0';
        int idx = getCommodityIndex(e.name);
        if (idx >= 0)
        {
            updateCommodityPrice(idx, e.value);
            printTable();
        }
    }
}