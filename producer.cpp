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

