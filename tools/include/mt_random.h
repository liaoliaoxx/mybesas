#ifndef APP_ECOM_FEED_FEEDAS_TOOLS_INCLUDE_RANDOM_H
#define APP_ECOM_FEED_FEEDAS_TOOLS_INCLUDE_RANDOM_H

#include <limits>
#include <random>
#include <boost/math/distributions/beta.hpp>
#include <boost/random/beta_distribution.hpp>

namespace feed {
namespace feedas {

template<typename T = int>
class FastRandomGenerator {
public:
    FastRandomGenerator() : _generator(_device()) {
    }

    T gen(T min, T max) {
        if (min > max) {
            return min;
        }
        uint64_t range = max - min + 1;
        uint64_t data = _distribution(_generator);
        if (range == 0) {
            return min;
        } 
        return static_cast<T>(data % range) + min;
    }
    static T random(T min, T max) {
        static FastRandomGenerator<T> random;
        return random.gen(min, max);
    }
private:
    std::random_device _device;
    std::mt19937 _generator;
    std::uniform_int_distribution<T> _distribution;
};

// Beta分布随机数
template<typename T = double>
class BetaRandomGenerator {
public:
    BetaRandomGenerator() : _generator(_device()) {
    }

    T gen(T alpha, T beta) {
        // step1: random number uniformly from the range (0,1)
        double uniform_rand_num = _distribution(_generator);

        // step2: generate beta random number by quantile func
        boost::math::beta_distribution<T> beta_dist(alpha, beta);
        double beta_rand_num = boost::math::quantile(beta_dist, uniform_rand_num);

        // boost::random::beta_distribution<T> beta_dist_2(alpha, beta);
        // double beta_rand_num_2 = beta_dist_2(_generator);

        return beta_rand_num;
    }

    static T random(T alpha, T beta) {
        static BetaRandomGenerator<T> random;
        return random.gen(alpha, beta);
    }
private:
    std::random_device _device;
    std::mt19937 _generator;
    std::uniform_real_distribution<T> _distribution;
};

}
}

#endif
