/*
Each producer is supposed to continuously declare the price of one commodity. For simplicity, we assume
that each commodity price follows a normal distribution with parameters (μ, σ2). Therefore, producers will
generate a new random price, share it with the consumer, and then sleep for an interval before producing
the next price.
All producers are processes running the same codebase. Producers are to be run concurrently, either in
separate terminals, or in the background. While running a producer, you will specify the following
command line arguments:
• Commodity name (e.g., GOLD – Assume no more than 10 characters.)
• Commodity Price Mean; μ – a double value.
• Commodity Price Standard Deviation; σ – a double value.
• Length of the sleep interval in milliseconds; T – an integer.
• Bounded-Buffer Size (number of entries); N – an integer.
Therefore, the command “./producer NATURALGAS 7.1 0.5 200 40” would run a producer that
declares the current price of Natural Gas every 200ms according to a normal distribution with parameters
(mean=0.5 and variance=0.25). The size of the shared bounded buffer is 40 entries.

Let the producer log what he does by writing to stderr. For instance, a producer may write:
```
[12/31/2022 21:45:20.356] GOLD: generating a new value 1820
[12/31/2022 21:45:20.822] GOLD: trying to get mutex on shared buffer
[12/31/2022 21:45:21.128] GOLD: placing 1820 on shared buffer
[12/31/2022 21:45:22.596] GOLD: sleeping for 200 ms
[12/31/2022 21:45:22.635] GOLD: generating a new value 1830
[12/31/2022 21:45:22.984] GOLD: trying to get mutex on shared buffer
[12/31/2022 21:45:25.353] GOLD: placing 1830 on shared buffer
```
*/

#include <cstdio>
#include <cstring>
#include <cerrno>
#include <string>
#include <time.h>
#include <stdexcept>
#include <chrono>
#include <random>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <semaphore.h>

using namespace std;

// struct timespec
// {
//     time_t tv_sec; /* seconds */
//     long tv_nsec;  /* nanoseconds */
// };

constexpr const int MAX_COMMODITY_NAME_LENGTH = 10;
constexpr const int MAX_PRODUCERS_COUNT = 20;
constexpr const char *SHM_NAME = "/LAB4_SHM";
constexpr const char *SEM_MUTEX_NAME = "/LAB4_MUTEX"; // protects the buffer + indices
constexpr const char *SEM_EMPTY_NAME = "/LAB4_EMPTY"; // counts free slots (initial = N)
constexpr const char *SEM_FULL_NAME = "/LAB4_FULL";   // counts filled slots (initial = 0)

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

constexpr const char *priceLogFormat = "%s: generating a new value %.2f\n";
constexpr const char *mutexLogFormat = "%s: trying to get mutex on shared buffer\n";
constexpr const char *bufferLogFormat = "%s: placing %.2f on shared buffer\n";
constexpr const char *sleepLogFormat = "%s: sleeping for %d ms\n";

timespec ts;
tm tm_info;
void printTime()
{
    if (clock_gettime(CLOCK_REALTIME, &ts) == -1)
    {
        throw runtime_error("clock_gettime failed");
    }

    localtime_r(&ts.tv_sec, &tm_info);

    int year = tm_info.tm_year + 1900; // tm_year is years since 1900
    int month = tm_info.tm_mon + 1;    // tm_mon is from 0 to 11
    int day = tm_info.tm_mday;
    int hour = tm_info.tm_hour;
    int minute = tm_info.tm_min;
    int second = tm_info.tm_sec;
    int millis = (int)(ts.tv_nsec / 1000000L); // nanoseconds to milliseconds

    fprintf(stderr, "[%02d/%02d/%04d %02d:%02d:%02d.%03d] ", month, day, year, hour, minute, second, millis);
}

int main(int argc, char *argv[])
{
    if (argc != 6)
    {
        printf("wrong number of arguments\n");
        printf("Usage: %s <name> <mean> <standardDeviation> <sleepInterval> <bufferSize>\n", argv[0]);
        return 1;
    }

    const char *name = argv[1];
    double mean = stod(argv[2]);
    double standardDeviation = stod(argv[3]);
    int sleepInterval = stoi(argv[4]);
    int bufferSize = stoi(argv[5]);

    // const char *name = "ALUMINIUM";
    // double mean = 50.0;
    // double standardDeviation = 2.0;
    // int sleepInterval = 1;
    // int bufferSize = 40;

    // SAME AS CONSUMER --------------------------------------------------
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666); // read & write
    size_t sharedMemorySize = sizeof(SharedMemory) + sizeof(Commodity) * bufferSize;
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
    void *mem = mmap(nullptr, sharedMemorySize, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (mem == MAP_FAILED)
    {
        perror("mmap");
        return 1;
    }
    close(shm_fd);

    SharedMemory *shared = (SharedMemory *)mem;
    shared->N = bufferSize;
    Commodity *buffer = (Commodity *)(shared + 1);

    sem_t *mutex = sem_open(SEM_MUTEX_NAME, O_CREAT, 0666, 1);
    sem_t *emptySlots = sem_open(SEM_EMPTY_NAME, O_CREAT, 0666, (unsigned int)bufferSize);
    sem_t *fullSlots = sem_open(SEM_FULL_NAME, O_CREAT, 0666, 0);
    if (mutex == SEM_FAILED || emptySlots == SEM_FAILED || fullSlots == SEM_FAILED)
    {
        perror("sem_open");
        return 1;
    }
    //----------------------------------------------------------------------------

    normal_distribution<double> valueGenerator(mean, standardDeviation);
    default_random_engine generator(chrono::system_clock::now().time_since_epoch().count()); // from example in the docs

    while (true) // Run for the specified sleep interval
    {
        double value = valueGenerator(generator);
        printTime();
        fprintf(stderr, priceLogFormat, name, value);

        // wait for a free slot first, so we never hold the mutex while blocked on a full buffer
        sem_wait(emptySlots);

        printTime();
        fprintf(stderr, mutexLogFormat, name);

        sem_wait(mutex);

        // ---- critical section ----
        Commodity &slot = buffer[shared->in_index];
        strncpy(slot.name, name, MAX_COMMODITY_NAME_LENGTH);
        slot.name[MAX_COMMODITY_NAME_LENGTH] = '\0';
        slot.value = value;
        shared->in_index = (shared->in_index + 1) % shared->N;
        // ---------------------------

        printTime();
        fprintf(stderr, bufferLogFormat, name, value);

        sem_post(mutex);
        sem_post(fullSlots);

        printTime();
        fprintf(stderr, sleepLogFormat, name, sleepInterval);
        usleep(sleepInterval * 1000); // sleepInterval is in milliseconds, usleep takes microseconds
    }

    return 0;
}
