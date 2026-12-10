// hmm.hpp — 统一入口头文件（umbrella header）
//
// 外部使用者只需一行：
//     #include "hmm/hmm.hpp"
// 即可获得本库的全部公开接口：
//
//   数值工具  lse / lse2 / safe_log / log_matrix / log_pi / neg_inf / pos_inf
//   推断算法  log_forward / log_backward / viterbi / posterior_gamma
//             posterior_xi / posterior_decoding / log_likelihood
//   发射分布  DiscreteEmission / GaussianEmission / PoissonEmission
//             IndependentGaussianEmission / MultivariateGaussianEmission
//             StudentTEmission / HuberEmission / LaplaceEmission
//             （均支持 <float> / <double>；StudentT / Huber / Laplace 另支持
//               <Scalar, D> 的 D 维向量观测，D=1 为默认的标量观测）
//   模型      HmmImpl / HSMMImpl / HHMMImpl             （float 与 double 两套）
//
// ---------------------------------------------------------------------------
// 三种调用写法，任选其一（三者完全等价）
// ---------------------------------------------------------------------------
//
// 1) 由发射类型的精度自动推断 —— 最省事，推荐
//
//        #include "hmm/hmm.hpp"
//        using namespace hmm;
//
//        auto model = make_hmm(GaussianEmission<float>(K));      // -> HmmImpl<float, ...>
//        auto sem   = make_hsmm(GaussianEmission<float>(K), 8);  // -> HSMMImpl<float, ...>
//        auto hier  = make_hhmm({2, 3}, DiscreteEmission<float>(5, 4));
//                                                                 // -> HHMMImpl<float, ...>
//
// 2) 显式模板，精度只写一次
//
//        HmmFor<float,  GaussianEmission> m(GaussianEmission<float>(K));
//        HmmFor<double, GaussianEmission> d(GaussianEmission<double>(K));
//        HSMMFor<float, GaussianEmission> h(GaussianEmission<float>(K), 8);
//        HHMMFor<float, DiscreteEmission> g;
//
// 3) 完全显式
//
//        HmmImpl<float, GaussianEmission<float>> m(GaussianEmission<float>(K));
//
// ---------------------------------------------------------------------------
// 向后兼容
// ---------------------------------------------------------------------------
// 旧的单参数写法仍然有效，等价于 double 精度：
//        Hmm<GaussianEmission<double>>   == HmmImpl<double, GaussianEmission<double>>
//        HSMM<...> / HHMM<...>           同上
//
// ---------------------------------------------------------------------------
// 自定义发射分布接入步骤
// ---------------------------------------------------------------------------
//   1. 写一个结构体：参数 + log_prob(j, y) + m_step(Y, w)
//   2. 特化 hmm::EmissionTraits<YourEmission>：
//          using ScalarType = ...;   // 可选，缺省按 double 处理
//          using ObsType    = ...;
//          static Scalar logp(...);
//          static void   mstep(...);
//   3. 需要采样时再特化 hmm::EmissionSampler<YourEmission>::draw
//   之后即可直接 make_hmm(your_emission) 使用。

#pragma once

#include "logspace_utils.h"
#include "inference.h"
#include "emissions.h"
#include "hmm.h"
#include "hsmm.h"
#include "hhmm.h"

#include <type_traits>
#include <vector>

namespace hmm {

// ===========================================================================
// 精度推断：从发射类型中取出 Scalar
//   内置发射都提供 EmissionTraits<E>::ScalarType；
//   自定义发射若未提供，则退化为 double。
// ===========================================================================
namespace detail {

template <typename Emission, typename = void>
struct emission_scalar {
    using type = double;
};

template <typename Emission>
struct emission_scalar<Emission,
                       std::void_t<typename EmissionTraits<Emission>::ScalarType>> {
    using type = typename EmissionTraits<Emission>::ScalarType;
};

} // namespace detail

template <typename Emission>
using emission_scalar_t = typename detail::emission_scalar<Emission>::type;

// ===========================================================================
// 模型工厂：精度由发射类型自动推断，调用方无需书写模板参数
// ===========================================================================

// 标准 HMM
template <typename Emission>
inline HmmImpl<emission_scalar_t<Emission>, Emission>
make_hmm(const Emission& em) {
    return HmmImpl<emission_scalar_t<Emission>, Emission>(em);
}

// 显式半马尔可夫 HMM（带持续时间分布，最大时长 max_dur）
template <typename Emission>
inline HSMMImpl<emission_scalar_t<Emission>, Emission>
make_hsmm(const Emission& em, int max_dur = 1) {
    return HSMMImpl<emission_scalar_t<Emission>, Emission>(em, max_dur);
}

// 两级层次 HMM（substate_counts 为每个上下文状态包含的子状态数）
template <typename Emission>
inline HHMMImpl<emission_scalar_t<Emission>, Emission>
make_hhmm(const std::vector<int>& substate_counts, const Emission& em) {
    HHMMImpl<emission_scalar_t<Emission>, Emission> model;
    model.init(substate_counts, em);
    return model;
}

} // namespace hmm
