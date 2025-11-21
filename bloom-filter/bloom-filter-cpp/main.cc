// main resource: https://onatm.dev/2020/08/10/let-s-implement-a-bloom-filter/

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iostream>
#include <print>
#include <ranges>
#include <vector>

using u64 = uint64_t;
using u32 = uint32_t;
using f64 = double;

template <class T>
concept hashable = requires(T v) { std::hash<T>{}(v); };
template <hashable T> struct BloomFilter {
    using hash_fn = std::function<u32(const T &)>;

    u64 optimal_m;
    u32 optimal_k;

    std::vector<bool> bitmap;

    std::pair<hash_fn, hash_fn>
        hash_pair; // just 2 hash functions per Kirsch and Mitzenmacher

    BloomFilter(size_t size, f64 false_positive_rate)
        : hash_pair{ std::hash<T>{}, std::hash<T>{} },
          bitmap(optimal_m, false),
          optimal_m{ bitmap_size(size, false_positive_rate) },
          optimal_k{ static_cast<u32>(std::ceil(
              (-1.0 * std::log(false_positive_rate)) / std::numbers::ln2)) }
    {
    }

    void
    push(const T &item)
    {
        auto h1 = hash_pair.first(item);
        auto h2 = hash_pair.second(item);

        for(auto k_i : std::views::iota(u32{ 0 }, optimal_k)) {
            auto idx = (h1 + (k_i * h2)) % optimal_m;
            bitmap[idx] = 1;
        }
    };

    bool
    contains(const T &item)
    {
        auto h1 = hash_pair.first(item);
        auto h2 = hash_pair.second(item);

        return std::ranges::all_of(std::views::iota(u32{ 0 }, optimal_k),
                                   [&](auto k_i) {
                                       auto idx = (h1 + k_i * h2) % optimal_m;
                                       return bitmap[idx];
                                   }); // if any of the hashes land in a empty
                                       // slot --> not in the bloom filter
    }

  private:
    size_t
    bitmap_size(size_t size, f64 false_positive_rate)
    {
        f64 ln2_sq = std::numbers::ln2 * std::numbers::ln2;
        return std::ceil(
            (-1.0 * static_cast<double>(size) * std::log(false_positive_rate))
            / ln2_sq);
    }
};

int
main()
{
    auto blum = BloomFilter<std::string>(100, 0.01);

    std::println("inserting phase, 'q' to stop");
    std::string line{};
    for(;;) {
        std::print("> ");
        if(line == "q" or !std::getline(std::cin, line)) {
            break;
        }
        blum.push(line);
    }

    std::println("testing phase, 'EOF' to quit");
    for(;;) {
        std::print("? ");
        if(!std::getline(std::cin, line)) {
            break;
        }
        auto contains = blum.contains(line);
        if(contains) {
            std::println("maybe");
        } else {
            std::println("no");
        }
    }
}
