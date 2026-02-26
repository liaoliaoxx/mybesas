#ifndef APP_ECOM_FEED_FEEDAS_TOOLS_INCLUDE_SELECT_TOOL_H
#define APP_ECOM_FEED_FEEDAS_TOOLS_INCLUDE_SELECT_TOOL_H

#include <vector>
#include <iterator>
#include <base/rand_util.h>
#include "mt_random.h"

namespace feed {
namespace feedas {

// 默认权重，当T是数值类型时，可以不指定权重模板
template<typename T>
class SelectorWeight {
public:
    T operator()(const T &t1) const {
        return t1;
    }
};

// 默认排序，当T是数值类型时，可以不指定排序模板
template<typename T>
class SelectorComparator {
public:
    bool operator()(const T &t1, const T &t2) const {
        return std::greater<T>()(t1, t2);
    }
};

/*
 * @brief 本地选择器基类
 *
 * InputIterator为RandomAccessIterator迭代器（vector::iterator、指针等）
 * 本地选择，直接swap输入迭代器
 */
template<typename InputIterator>
class BaseSelector {
public:
    /**
     * @brief 本地选择，函数返回后最终选中的项即begin开始的n个
     * @param begin         RandomAccessIterator
     * @param end           RandomAccessIterator
     * @param expect_num    期望选择的数量
     *
     * @return 选中项数量，使用方需要进行判断
     */
    virtual int select(InputIterator begin, InputIterator end, int expect_num) = 0;
};

/*
 * @brief 随机选择器
 *
 * 蓄水池算法
 */
template<typename InputIterator>
class RandomSelector : public BaseSelector<InputIterator> {
public:
    int select(InputIterator begin, InputIterator end, int expect_num);
};

/*
 * @brief 权重随机选择器
 *
 * Weight为InputIterator::value_type的权重计算仿函数
 */
template<typename InputIterator, typename Weight>
class WeightRandomSelector : public BaseSelector<InputIterator> {
public:
    WeightRandomSelector(Weight weight)
        :_weight(weight) {}
    int select(InputIterator begin, InputIterator end, int expect_num);
private:
    Weight& _weight;
};

/*
 * @brief 排序截断选择器1
 *
 * Weight为权重计算仿函数，不需要提供排序仿函数
 * Weight对每一项都只调用一次，保证重入性
 */
template<typename InputIterator, typename Weight>
class WeightTruncateSelector : public BaseSelector<InputIterator> {
public:
    WeightTruncateSelector(Weight weight)
        :_weight(weight) {}
    int select(InputIterator begin, InputIterator end, int expect_num);
private:
    Weight& _weight;
};

/*
 * @brief 排序截断选择器2
 *
 * Comparator为InputIterator::value_type排序仿函数
 */
template<typename InputIterator, typename Comparator>
class CompareTruncateSelector : public BaseSelector<InputIterator> {
public:
    CompareTruncateSelector(Comparator comp)
        : _comp(comp) {}
    int select(InputIterator begin, InputIterator end, int expect_num);
private:
    Comparator& _comp;
};

/*
 * @brief 分层选择器
 *
 * 指定预选序列分级方式、以及每个分级使用的选择方式
 */
template<typename InputIterator>
class MultiLayerSelector {
    /*
     * @brief 分层选择
     * @param begin         RandomAccessIterator
     * @param end           RandomAccessIterator
     * @param layer_sizes   std::vector<int>，分层数量以及每层项数量
     * @param selectors     std::vector<BaseSelector<InputIterator>*>，选择器
     * @param expect_num    期望选择的数量
     */
    virtual int select(
            InputIterator begin, InputIterator end,
            const std::vector<int> &layer_sizes,
            std::vector<BaseSelector<InputIterator>*> selectors,
            int expect_num);
};

template<typename InputIterator>
int RandomSelector<InputIterator>::select(InputIterator begin, InputIterator end, int expect_num) {
    int size = end - begin;

    if (expect_num >= size) {
        return size;
    }

    InputIterator iter = begin;
    InputIterator expect_iter = begin + expect_num;
    for (int i = 0; iter < expect_iter; ++iter, ++i) {
        int rand = FastRandomGenerator<int>::random(i, size - 1);
        std::iter_swap(iter, begin + rand);
    }

    return expect_num;
}

template<typename InputIterator, typename Weight>
int WeightRandomSelector<InputIterator, Weight>::select(
        InputIterator begin, InputIterator end, int expect_num) {
    int size = end - begin;

    if (expect_num >= size) {
        return size;
    }

    std::vector<uint64_t> weight_vec(size, 0l);
    uint64_t total_weight = 0;
    InputIterator iter = begin;
    for (int i = 0;iter != end; ++iter, ++i) {
        weight_vec[i] = static_cast<uint64_t>(_weight(*iter) * 1000000.0);
        total_weight += weight_vec[i];
    }
    for (int i = 0; i < expect_num; ++i) {
        if (total_weight == 0l) {
            int rand = FastRandomGenerator<int>::random(i, size - 1);
            std::iter_swap(begin + i, begin + rand);
            continue;
        }
        uint64_t rand = base::RandUint64() % total_weight;
        for (int j = i; j < size; ++j) {
            if (rand < weight_vec[j]) {
                total_weight -= weight_vec[j];
                std::iter_swap(begin + i, begin + j);
                std::swap(weight_vec[i], weight_vec[j]);
                break;
            } else {
                rand -= weight_vec[j];
            }
        }
    }

    return expect_num;
}

template<typename InputIterator, typename Weight>
int WeightTruncateSelector<InputIterator, Weight>::select(
        InputIterator begin, InputIterator end, int expect_num) {
    int size = end - begin;

    if (expect_num >= size) {
        return size;
    }

    std::vector<uint64_t> weight_vec(size, 0l);
    InputIterator iter = begin;
    for (int i = 0; iter != end; ++iter, ++i) {
        weight_vec[i] = static_cast<uint64_t>(_weight(*iter) * 1000000.0);
    }

    for (int swap_index = 0; swap_index < size; ++swap_index) {
        int max_index = swap_index, index = swap_index;
        for (; index < size; ++index) {
            if (weight_vec[max_index] < weight_vec[index]) {
                max_index = index;
            }
        }
        std::swap(weight_vec[max_index], weight_vec[swap_index]);
        std::iter_swap(begin + swap_index, begin + max_index);
    }

    return expect_num;
}

template<typename InputIterator, typename Comparator>
int CompareTruncateSelector<InputIterator, Comparator>::select(
        InputIterator begin, InputIterator end, int expect_num) {
    int size = end - begin;

    if (expect_num >= size) {
        return size;
    }

    // 暂时不根据expect_num和size关系选择排序还是冒泡
    // std::sort(begin, end, Comparator());

    for (InputIterator swap_iter = begin; swap_iter != begin + expect_num; ++swap_iter) {
        InputIterator max_iter = swap_iter;
        for (InputIterator iter = swap_iter; iter != end; ++iter) {
            if (_comp(*iter, *max_iter)) {
                max_iter = iter;
            }
        }
        std::iter_swap(swap_iter, max_iter);
    }

    return expect_num;
}

template<typename InputIterator>
int MultiLayerSelector<InputIterator>::select(
            InputIterator begin, InputIterator end,
            const std::vector<int> &layer_sizes,
            std::vector<BaseSelector<InputIterator>*> selectors,
            int expect_num) {
    int layer_size = layer_sizes.size();
    if (layer_size != selectors.size()) {
        return 0;
    }

    int selected_num = 0;
    InputIterator start_iter = begin;
    for (int layer_index = 0; layer_index < layer_size; ++layer_index) {
        InputIterator end_iter = start_iter + layer_sizes[layer_index];

        BaseSelector<InputIterator> &layer_selector = *selectors[layer_index];
        int cur_select_num = layer_selector.select(start_iter, end_iter, expect_num - selected_num);
        selected_num += cur_select_num;
        if (selected_num >= expect_num) {
            selected_num = expect_num;
            break;
        }
        start_iter = end_iter;
    }

    return selected_num;
}

class SelectUtil {
public:
    template<typename InputIterator>
    static int random_select(InputIterator begin, InputIterator end, int expect_num) {
        return RandomSelector<InputIterator>().select(begin, end, expect_num);
    }
    template<typename InputIterator>
    static int weight_random_select(InputIterator begin, InputIterator end, int expect_num) {
        // typename关键字告诉c++编译器value_type是一个模板类型
        // 否则编译器会把value_type当做一个静态类型处理，报编译错误
        typedef std::iterator_traits<InputIterator> traits;
        typedef SelectorWeight<typename traits::value_type> Weight;
        Weight weight;
        return WeightRandomSelector<InputIterator, Weight>(weight).select(begin, end, expect_num);
    }
    template<typename InputIterator, typename Weight>
    static int weight_random_select(InputIterator begin, InputIterator end, int expect_num, Weight weight) {
        return WeightRandomSelector<InputIterator, Weight>(weight).select(begin, end, expect_num);
    }
    template<typename InputIterator>
    static int compare_truncate_select(InputIterator begin, InputIterator end, int expect_num) {
        typedef std::iterator_traits<InputIterator> traits;
        typedef SelectorComparator<typename traits::value_type> Comparator;
        Comparator comp;
        return CompareTruncateSelector<InputIterator, Comparator>(comp).select(begin, end, expect_num);
    }
    template<typename InputIterator, typename Comparator>
    static int compare_truncate_select(InputIterator begin, InputIterator end, int expect_num, Comparator comp) {
        return CompareTruncateSelector<InputIterator, Comparator>(comp).select(begin, end, expect_num);
    }
    template<typename InputIterator>
    static int weight_truncate_select(InputIterator begin, InputIterator end, int expect_num) {
        typedef std::iterator_traits<InputIterator> traits;
        typedef SelectorWeight<typename traits::value_type> Weight;
        Weight weight;
        return WeightTruncateSelector<InputIterator, Weight>(weight).select(begin, end, expect_num);
    }
    template<typename InputIterator, typename Weight>
    static int weight_truncate_select(InputIterator begin, InputIterator end, int expect_num, Weight weight) {
        return WeightTruncateSelector<InputIterator, Weight>(weight).select(begin, end, expect_num);
    }
    template<typename InputIterator>
    static int multi_layer_select(
            InputIterator begin, InputIterator end,
            const std::vector<int> &layer_sizes,
            std::vector<BaseSelector<InputIterator>*> selectors,
            int expect_num) {
        return MultiLayerSelector<InputIterator>().select(
                begin, end, layer_sizes, selectors, expect_num);
    }
};

} // namespace feedas
} // namespace feed

#endif
