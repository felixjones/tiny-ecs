#pragma once

#include <type_traits>

namespace tiny_ecs {

    template<typename T>
    struct is_sparse_vector : std::false_type {};

    template<typename T>
    inline constexpr bool is_sparse_vector_v = is_sparse_vector<T>::value;

    template<typename T>
    concept SparseVector = is_sparse_vector_v<std::remove_cv_t<T>>;

}
