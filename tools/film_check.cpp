// film_check FILM [PICTURE OUT.ppm]...: reads a film to its end.
#include "app/film.hpp"

#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv) {
    auto film = enemy::FilmReader::open(argv[1]);
    if (!film) return std::puts("not a film"), 1;
    int count = 0;
    std::uint64_t sum = 14695981039346656037ULL;
    while (film->next()) {
        for (int a = 2; a + 1 < argc; a += 2) {
            if (std::atoi(argv[a]) == count) {
                std::FILE* f = std::fopen(argv[a + 1], "wb");
                std::fprintf(f, "P6\n%d %d\n255\n", film->width(), film->height());
                for (std::uint32_t p : film->pixels()) for (int s : {16, 8, 0}) std::fputc(p >> s & 255, f);
                std::fclose(f);
            }
        }
        for (std::uint32_t p : film->pixels()) sum = (sum ^ p) * 1099511628211ULL;
        ++count;
    }
    std::printf("%dx%d, %d of %d pictures, %016llx\n", film->width(), film->height(), count, film->pictures(), static_cast<unsigned long long>(sum));
    return count == film->pictures() ? 0 : 1;
}
