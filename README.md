Telemetry Multi-threading Project

So this is basically my first real dive into C++ multi-threading. I built this telemetry simulation to figure out how concurrent programming actually works under the hood. It is definitely a learning project and just an initial start for me, but I wanted to make sure I actually understood the concepts instead of just copying code from a tutorial.

The whole thing is set up like an industrial sensor network. We have a producer thread that acts like a sensor generating random temperature data. Then we have a consumer thread that acts as an analyzer, waiting to process these readings in batches. The main thread just sits there acting as a supervisor, tweaking settings while the other two are running.

How it works and proving it is multi-threaded

If you look at the code, you can see three distinct parts running. The ingestion track runs on its own thread, sleeping for 400ms to simulate sensor delays, then pushing a packet to a shared vector. The analyzer track is on a second thread. It doesn't just spin in a while loop checking the vector size because that would burn the CPU. It actually goes to sleep. The main thread is the third part, it waits a few seconds and then changes the global temperature limit.

You can tell this is actually running concurrently because if you run it, the console output interleaves. Also, the analyzer thread prints out its specific thread ID when it starts, which is different from the main thread ID. The producer is generating data at the exact same time the main thread is sleeping, and the analyzer is processing it at the same time the producer is generating more. 

Why I used specific resources

When I was writing this, I had to use a few specific tools to keep things from crashing or deadlocking.

First up is the shared vector. Since both threads touch the data buffer, I had to use a std::mutex. If I didn't lock it, the producer might push data while the consumer is clearing it, which causes a segfault. The lock guard makes sure only one thread touches the vector at a time.

Then you have the std::condition_variable. I could have just put a sleep in the analyzer loop, but that is a terrible way to code. The condition variable lets the analyzer thread do a deep sleep and only wake up when the producer signals it. It waits until the buffer has 5 items or the shutdown flag is triggered.

When it came to the settings, like the max temperature and the emergency shutdown flag, I used std::atomic. I didn't want to lock the mutex just to read a boolean or an integer. Atomics make sure the threads see the updated values immediately without needing a lock, which is perfect for simple flags.

Finally, I passed the configuration around using std::shared_ptr. Since the threads need to access the same control deck, and I wanted to avoid manual memory management or worrying about who deletes the object when a thread finishes, the shared pointer handles the memory safely across the thread boundaries.

What I implemented

Just to keep track of what I actually got working in here:

- Random data generation with a simulated delay to mimic real sensors
- Thread safe vector pushing and clearing using a mutex
- Condition variable so the analyzer sleeps until a batch is ready
- Atomic variables to change the max temp limit on the fly without locking
- Clean shutdown logic so the threads actually join and exit without hanging
- Dynamic configuration changes from the main thread while workers are running

It was a good project to get the basics down. Dealing with race conditions and figuring out when to use a mutex versus an atomic variable was the hardest part, but seeing it run cleanly at the end made it worth it.
