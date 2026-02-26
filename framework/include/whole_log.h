// @xujiaheng01

#ifndef _FEEDAS_BESAS_LOG_H_
#define _FEEDAS_BESAS_LOG_H_

#include <string>
#include <type_traits>
#include <vector>
#include <tuple>
#include <cstring>      // strlen
#include <cmath>        // fabs
// #include "feedas_bvar.h"
// #include "feedas_defines.h"

namespace feed {
namespace feedas {

// 避免某些情况的隐式类型转换
template<class _Tp> struct type_identity { using type = _Tp; };
template<class _Tp> using type_identity_t = typename type_identity<_Tp>::type;

// 提取自定义类型的内部类型，暂时没用
template<class _Tp, class = std::void_t<>> struct internal_type { using type = _Tp; };
template<class _TP> struct internal_type<_TP, std::void_t<typename _TP::value_type>> 
    { using type = typename _TP::value_type; };
template<class _Tp> using internal_type_t = typename internal_type<_Tp>::type;

// 检测是否存在成员函数，暂时没用
#define CHECK_IF_HAS_MEMBER(declare_name, func_name) \
    template<class _Tp, class = std::void_t<>> struct declare_name : std::false_type {}; \
    template<class _Tp> struct declare_name<_Tp, std::void_t<decltype(&_Tp::func_name)>> : std::true_type {}; \
    template<class _Tp> constexpr bool declare_name##_v = declare_name<_Tp>::value;

// 检测是否有operator()
CHECK_IF_HAS_MEMBER(has_operator, operator())
// 检测是否有clear()
CHECK_IF_HAS_MEMBER(has_clear, clear)
// 检测是否有enable()
CHECK_IF_HAS_MEMBER(has_switch_mode, switch_mode)
#undef CHECK_IF_HAS_MEMBER

// 计算返回值的辅助模板
template <class _Tx, class _Ty>
struct return_type { 
    using type = decltype(internal_type_t<std::decay_t<_Tx>>(0) + internal_type_t<std::decay_t<_Ty>>(0)); 
};
template <class _Tx, class _Ty>
using return_type_t = typename return_type<_Tx, _Ty>::type;

// 打点的辅助类
template <class T>
struct log_helper {
    template <class U = T, class = std::enable_if_t<std::is_same_v<T, U>>>
    log_helper(const U& o, const char* func = __builtin_FUNCTION(), uint32_t line = __builtin_LINE())
        : _value(o), func(func), line(line) {}
    T _value;
    const char* func;
    uint32_t line;
};

// struct WbmLogCheck {
// public:
//     static auto& instance() {
//         static FeedEmetric<bvar::Adder<uint64_t>> ins("wbm_log_check", {"id", "func", "line"});
//         return ins;
//     }
// };

// 打点类的具体实现
// __TYPE_ID 是为了禁止 adv->bid = adv->price 之类的操作
// 虽然修复后不再存在隐式的开销，但是会导致丢失打点信息，不建议使用，故从编译层面显示禁止，但潜在的问题是报错信息不明确
// __TO_FLOAT 是为了减少转浮点判断带来的开销，默认不开启
template <class T, 
    uint32_t __TYPE_ID = 0,
    bool __TO_FLOAT = false,
    class = std::enable_if_t<std::is_arithmetic_v<T>> // T must be arithmetic type
>
struct log_impl {
    using value_type = T;
    using new_value_type = double;
    static constexpr uint32_t __type_id = __TYPE_ID;
    static constexpr bool __to_float = __TO_FLOAT;
    static constexpr bool __is_float = std::is_floating_point_v<T>;

    static_assert(!(__to_float && __is_float), "if a log_impl is used as to_float, it shouldn't truly turn to float, "
            "otherwise all the comparison operations will go wrong");

    // 浮点计算判等的精度
    static constexpr float EPSILON = 1e-6;

    template <class _Tp>
    operator _Tp() const {
        if constexpr (__to_float) {
            return _switch_value_type ? _value_ex : _value;
        }
        return _value;
    }

    const T operator()() const {
        if constexpr (__to_float) {
            return _switch_value_type ? _value_ex : _value;
        }
        return _value;
    }

    log_impl() { clear(); }
    log_impl(const log_impl& o) = delete;
    log_impl(log_impl& o) = delete;

    // 这一改动是有diff的
    // 避免深拷贝时的数组copy开销，同时保留打点信息
    // 未定义该函数时，会进行默认的深拷贝，导致 adv->bid = adv->price 存在隐式的开销
    log_impl& operator=(const log_impl& o) {
        if constexpr (__to_float) {
            if (_switch_value_type) {
                _value_ex = static_cast<new_value_type>(o);
            } else {
                _value = static_cast<value_type>(o);
            }
        } else {
            _value = static_cast<value_type>(o);
        }
        return *this;
    }

    ~log_impl() { clear(); }

    // 赋值入口，所有赋值操作都会调用
    // 切换精度时，需要注意右表达式的精度符合预期，否则会用uint值覆盖float
#define LOG_IMPL_ASSIGN_OP_TYPE_HELPER(OP, TYPE) \
    log_impl& operator OP(const log_helper<type_identity_t<TYPE>>& o) { \
        if constexpr (__to_float) { \
            if (_switch_value_type) { \
                _value_ex OP o._value; \
            } else { \
                _value OP o._value; \
            } \
        } else { \
            _value OP o._value; \
        } \
        add_text(o); \
        return *this; \
    }

#define LOG_IMPL_ASSIGN_OP_HELPER(OP) \
    LOG_IMPL_ASSIGN_OP_TYPE_HELPER(OP, uint32_t) \
    LOG_IMPL_ASSIGN_OP_TYPE_HELPER(OP, int32_t) \
    LOG_IMPL_ASSIGN_OP_TYPE_HELPER(OP, uint64_t) \
    LOG_IMPL_ASSIGN_OP_TYPE_HELPER(OP, int64_t) \
    LOG_IMPL_ASSIGN_OP_TYPE_HELPER(OP, float) \
    LOG_IMPL_ASSIGN_OP_TYPE_HELPER(OP, double) \
    LOG_IMPL_ASSIGN_OP_TYPE_HELPER(OP, bool)

    LOG_IMPL_ASSIGN_OP_HELPER(=)
    LOG_IMPL_ASSIGN_OP_HELPER(-=)
    LOG_IMPL_ASSIGN_OP_HELPER(+=)
    LOG_IMPL_ASSIGN_OP_HELPER(*=)

    // 四则运算，使用return_type保证计算精度和基础类型一致
#define LOG_IMPL_COMPUTE_OP_HELPER(OP) \
    template <class _Tp> \
    return_type_t<T, _Tp> operator OP(const _Tp& o) const { \
        if constexpr (__to_float) { \
            return (_switch_value_type ? _value_ex : _value) OP o; \
        } \
        return _value OP o; \
    } \
    template <class _Tp> \
    friend return_type_t<T, _Tp> operator OP(const _Tp& lhs, const log_impl& rhs) { \
        if constexpr (__to_float) { \
            return lhs OP (rhs._switch_value_type ? rhs._value_ex : rhs._value); \
        } \
        return lhs OP rhs._value; \
    } \
    template <class _Tp> \
    return_type_t<T, _Tp> operator OP(const log_impl<_Tp> &o) const { \
        if constexpr (__to_float || o.__to_float) { \
            return (_switch_value_type ? _value_ex : _value) OP (o._switch_value_type ? o._value_ex : o._value); \
        } \
        return _value OP o._value; \
    }

    LOG_IMPL_COMPUTE_OP_HELPER(+)
    LOG_IMPL_COMPUTE_OP_HELPER(-)
    LOG_IMPL_COMPUTE_OP_HELPER(*)
    LOG_IMPL_COMPUTE_OP_HELPER(/)

    // 对比较预算符，因为有浮点数的特殊情况，不能简单的调用宏生成
    // 友元函数直接调用对应的operator，其中operator==需要显式声明
    // https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2019/p1185r2.html
#define LOG_IMPL_COMPARE_OP_HELPER_V1(OP, CO_OP) \
    template <class _Tp> \
    inline friend bool operator OP(const _Tp& lhs, const log_impl& rhs) { \
        return rhs.operator CO_OP(lhs); \
    } \
    template <class _Tp> \
    bool operator OP(const _Tp& o) const 

    LOG_IMPL_COMPARE_OP_HELPER_V1(==, ==) {
        if constexpr (__is_float) {
            return fabs(_value - o) <= EPSILON;
        } else if constexpr (__to_float) {
            return (_switch_value_type ? static_cast<value_type>(_value_ex) : _value) ==  o;
        } else {
            return _value == o;
        }
    }

    LOG_IMPL_COMPARE_OP_HELPER_V1(!=, !=) {
        return !this->operator==(o);
    }

    // 非相等比较运算符的生成式
#define LOG_IMPL_COMPARE_OP_HELPER_V2(OP, CO_OP, COMPARE_VALUE) \
    LOG_IMPL_COMPARE_OP_HELPER_V1(OP, CO_OP) { \
        if constexpr (__is_float) { \
            return (_value - o) OP COMPARE_VALUE; \
        } else if constexpr (__to_float) { \
            return (_switch_value_type ? static_cast<value_type>(_value_ex) : _value) OP o; \
        } else { \
            return _value OP o; \
        } \
    }

    LOG_IMPL_COMPARE_OP_HELPER_V2(<, >=, -EPSILON)
    LOG_IMPL_COMPARE_OP_HELPER_V2(<=, >, EPSILON)
    LOG_IMPL_COMPARE_OP_HELPER_V2(>, <=, EPSILON)
    LOG_IMPL_COMPARE_OP_HELPER_V2(>=, <, -EPSILON)

#undef LOG_IMPL_ASSIGN_OP_HELPER
#undef LOG_IMPL_COMPUTE_OP_HELPER
#undef LOG_IMPL_COMPARE_OP_HELPER_V1
#undef LOG_IMPL_COMPARE_OP_HELPER_V2

    void clear(uint32_t default_value = 0) {
        _value = default_value;
        _value_ex = default_value;
        _enable = false;
        _switch_value_type = false;
        // _is_last_integer = true;
        texts.clear();
    }

    void enable(bool o) {
        _enable = o;
    }

    void set_switch_value_type(bool o) {
        _switch_value_type = o;
    }

    std::string get_text() const {
        constexpr static uint32_t MAX_BUFFER = 1024;
        if (_enable) {
            char tmp_buf[MAX_BUFFER];
            uint32_t offset = 0;
            value_type last_value = 0;
            for (auto &text: texts) {
                if constexpr (std::is_integral_v<T>) {
                    // 针对值不变的情况，不予打点
                    if (g_switches_on(whole_log_v5_enable_simplify_text)) {
                        if (last_value == std::get<2>(text)) {
                            continue;
                        } else {
                            last_value = std::get<2>(text);
                        }
                    }
                    snprintf(tmp_buf + offset, MAX_BUFFER - offset, "%s:%u:%d ", 
                        std::get<0>(text), std::get<1>(text), std::get<2>(text));
                } else if (__is_float) {
                    if (g_switches_on(whole_log_v5_enable_simplify_text)) {
                        if (fabs(last_value - std::get<2>(text)) < 0.01) {
                            continue;
                        } else {
                            last_value = std::get<2>(text);
                        }
                    }
                    snprintf(tmp_buf + offset, MAX_BUFFER - offset, "%s:%u:%.2f ", 
                        std::get<0>(text), std::get<1>(text), std::get<2>(text));
                }
                offset += strlen(tmp_buf + offset);
            }
            return tmp_buf;
        } else {
            return "";
        }
    }

private:
    template<class _Tp>
    void add_text(const log_helper<_Tp>& o) {
        // static constexpr char* int_map[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
        if (_enable) {
            if constexpr (__to_float) {
                // 这里是用来判断是否存在强转的代码，暂保留

                // if (_switch_value_type) {
                //     bool _is_cur_integer = fabs(_value_ex - int(_value_ex)) < EPSILON;
                //     if (_is_last_integer ^ _is_cur_integer) {
                //         _is_last_integer = _is_cur_integer;
                //         CWARNING_LOG("check bid|%u|%s-%d", _is_last_integer, o.func, o.line);
                //         if (_is_last_integer) {
                //             auto metric = WbmLogCheck::instance().get_stats({ int_map[__type_id], o.func, std::to_string(o.line) });
                //             if (metric) {
                //                 *metric << 1;
                //             }
                //         }
                //     }
                // }
                texts.emplace_back(std::make_tuple(o.func, o.line, 
                        _switch_value_type ? _value_ex : _value));
            } else {
                texts.emplace_back(std::make_tuple(o.func, o.line, _value));
            }
            
        }
    }

    // 存储
    value_type _value;
    // 存储额外数据
    new_value_type _value_ex;
    // 控制是否打点
    bool _enable;
    // 控制是否切换精度
    bool _switch_value_type;
    // 打点信息
    std::vector<std::tuple<const char*, uint32_t, T>> texts;
    // 友元
    template <class, uint32_t, bool, class> friend class log_impl;

    // bool _is_last_integer;
};

// min
template<class T>
inline const T& min(const T& a, const type_identity_t<T>& b) {
    return std::min(a, b);
}
template <class T, uint32_t _ID, bool _B>
inline const internal_type_t<T> min(const internal_type_t<T>& a, const log_impl<T, _ID, _B>& b) {
    return std::min(a, b());
}
template <class T, uint32_t _ID, bool _B>
inline const internal_type_t<T> min(const log_impl<T, _ID, _B>& a, const internal_type_t<T>& b) {
    return std::min(a(), b);
}
template <class T, uint32_t _IDa, bool _Ba, uint32_t _IDb, bool _Bb>
inline const internal_type_t<T> min(const log_impl<T, _IDa, _Ba>& a, const log_impl<T, _IDb, _Bb>& b) {
    return std::min(a(), b());
}

// max
template<class T>
inline const T& max(const T& a, const type_identity_t<T>& b) {
    return std::max(a, b);
}
template <class T, uint32_t _ID, bool _B>
inline const internal_type_t<T> max(const internal_type_t<T>& a, const log_impl<T, _ID, _B>& b) {
    return std::max(a, b());
}
template <class T, uint32_t _ID, bool _B>
inline const internal_type_t<T> max(const log_impl<T, _ID, _B>& a, const internal_type_t<T>& b) {
    return std::max(a(), b);
}
template <class T, uint32_t _IDa, bool _Ba, uint32_t _IDb, bool _Bb>
inline const internal_type_t<T> max(const log_impl<T, _IDa, _Ba>& a, const log_impl<T, _IDb, _Bb>& b) {
    return std::max(a(), b());
}

using bid_t = log_impl<uint32_t, __COUNTER__, true>;
using crowd_tag_t = log_impl<uint32_t, __COUNTER__>;
using adcpm_ratio_t = log_impl<float, __COUNTER__>;
using price_t = log_impl<uint32_t, __COUNTER__>;

} // feedas
} // feed

#endif // _FEEDAS_BESAS_LOG_H_
