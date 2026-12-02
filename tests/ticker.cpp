// допоміжний процес для тестів: друкує число кожні 50 мс
#include <chrono>
#include <cstdio>
#include <thread>

int main()
{
    for (long i = 0;; ++i) {
        std::printf("%ld\n", i);
        std::fflush(stdout);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}
