# hmm — 轻量级头文件 HMM / HSMM / HHMM 库

纯 C++17、零依赖、头文件式（header-only）的隐马尔可夫模型库，支持
**float 与 double 双精度**，全量 log-space 数值稳定实现。

## 功能

| 类别 | 内容 |
|---|---|
| 模型 | 标准 HMM、显式半马尔可夫 HSMM（持续时间分布）、两级层次 HHMM |
| 推断 | forward / backward / Viterbi / posterior gamma & xi / posterior decoding |
| 训练 | Baum-Welch EM（支持收敛判定与 logL 历史记录） |
| 发射分布 | 8 种内置分布，均支持 `<float>` / `<double>`，部分支持向量观测，可自定义扩展 |
| 采样 | 内置各分布的 sampler，可从已拟合模型生成序列 |

## 内置发射分布

| 名称 | 观测类型 | 关键参数 | 说明 |
|---|---|---|---|
| `DiscreteEmission` | `int`（0..M-1） | `prob[K][M]` | 离散/类别分布 |
| `GaussianEmission` | `Scalar` | `mu`、`sigma2` | 一维高斯 |
| `PoissonEmission` | `int` | `lambda` | 计数型观测 |
| `IndependentGaussianEmission` | `std::vector<Scalar>` | `mu[K][D]`、`sigma2[K][D]` | 对角协方差多元高斯（运行期 D） |
| `MultivariateGaussianEmission` | `std::vector<Scalar>` | `mu[K][D]`、`Sigma[K][D][D]` | 全协方差多元高斯（运行期 D） |
| `StudentTEmission<Scalar, D=1>` | `Scalar` / `std::vector<Scalar>` | `mu[K][D]`、`sigma2[K][D]`、`nu` | 学生 t；D=1 标量，D>1 椭圆多元 t |
| `HuberEmission<Scalar, D=1>` | `Scalar` / `std::vector<Scalar>` | `mu[K][D]`、`sigma2[K][D]`、`tau` | 稳健 Huber；D>1 为各维乘积 |
| `LaplaceEmission<Scalar, D=1>` | `Scalar` / `std::vector<Scalar>` | `mu[K][D]`、`b[K][D]` | 拉普拉斯；D>1 为各维乘积 |

- 前 5 种为标量/离散/运行期维度；后 3 种用编译期维度 `D`（默认 1，保持向后兼容）。
- 所有分布都能直接进 `make_hmm` / `HmmImpl` / `HSMMImpl` / `HHMMImpl`。

## 目录结构

```
hmm/
├── include/hmm/
│   ├── hmm.hpp            # 统一入口（推荐 include 这一个）
│   ├── hmm.h              # HmmImpl<Scalar, Emission>
│   ├── hsmm.h             # HSMMImpl<Scalar, Emission>
│   ├── hhmm.h             # HHMMImpl<Scalar, Emission>
│   ├── emissions.h        # 8 种发射分布 + Traits / Sampler
│   ├── inference.h        # forward / backward / viterbi / posterior
│   └── logspace_utils.h   # log-sum-exp 等数值工具
├── tests/                 # 7 个测试程序
├── r_validate/            # R 参考实现（用于数值对拍）
└── CMakeLists.txt
```

## 环境要求

- C++17 编译器（GCC ≥ 9 / Clang ≥ 10 / MSVC 2019+）
- 无第三方依赖，仅标准库

## 安装

无需安装。把 `include/` 目录加入编译器头文件搜索路径即可：

```bash
g++ -std=c++17 -O3 -I path/to/hmm/include your_app.cpp -o your_app
```

或用 CMake 链接 INTERFACE 目标：

```cmake
add_subdirectory(hmm)
target_link_libraries(your_app PRIVATE hmm)
```

## 编译测试

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release     # 可加 -G Ninja
cmake --build . --config Release

# 运行全部测试
./test_hmm              # 标准 HMM（R 对拍，116 项断言）
./test_hsmm             # HSMM（R 暴力枚举对拍，13 项）
./test_hhmm             # 两级 HHMM（R 对拍，28 项）
./test_fit              # Baum-Welch EM + 性能基准
./test_custom_emission  # 自定义发射分布扩展示例
./test_laplace          # LaplaceEmission 标量/向量观测测试
./test_gsoc17_bridge    # 与 gsoc17 参考实现一致性
```

只想要库、不编译测试：`cmake .. -DHMM_BUILD_TESTS=OFF`。

> Windows MinGW 提示：若运行时出现 0xC0000139（DLL 冲突），给测试程序加
> `-static` 静态链接即可，与库代码无关。

## 调用方式

### 1. 工厂函数（推荐，精度自动推断）

```cpp
#include "hmm/hmm.hpp"
using namespace hmm;

// float 精度 —— 由发射类型自动推断，无需写模板参数
auto model = make_hmm(GaussianEmission<float>(2));
model.pi = {0.6f, 0.4f};
model.A  = {{0.7f, 0.3f}, {0.2f, 0.8f}};

std::vector<float> y = /* 观测序列 */;
auto fb  = model.forward_backward(y);   // logL + alpha/beta/gamma
auto fit = model.fit(y, 100, 1e-6f);    // Baum-Welch EM
auto vit = model.viterbi(y);            // 最可能状态序列
```

三种模型都有工厂函数：

```cpp
auto hmm  = make_hmm(GaussianEmission<float>(K));
auto hsmm = make_hsmm(GaussianEmission<float>(K), /*max_dur=*/8);
auto hhmm = make_hhmm(/*substate_counts=*/{2, 3}, DiscreteEmission<float>(5, 4));
```

### 2. 显式模板（精度只写一次）

```cpp
HmmFor<float,  GaussianEmission> m(GaussianEmission<float>(K));
HSMMFor<double, GaussianEmission> h(GaussianEmission<double>(K), 8);
HHMMFor<float, DiscreteEmission> g;
```

> `HmmFor` 的第二个参数是单参模板，无法携带维度 `D`；向量发射请用
> `make_hmm(emission)` 或直接写 `HmmImpl<double, StudentTEmission<double, 3>>`。

### 3. 完全显式 / 旧代码兼容

```cpp
HmmImpl<float, GaussianEmission<float>> m(GaussianEmission<float>(K));

// 旧的单参数写法等价于 double，仍然有效：
Hmm<GaussianEmission<double>> legacy(GaussianEmission<double>(K));
```

### HSMM 示例

```cpp
auto sem = make_hsmm(GaussianEmission<double>(2), /*max_dur=*/10);
auto res = sem.fit(y, 100);
auto vit = sem.viterbi(y);              // vit.state / vit.logp
auto smp = sem.sample(1000, /*seed=*/42);
```

### HHMM 示例

```cpp
auto hier = make_hhmm({2, 3}, DiscreteEmission<double>(5, 4));
auto res  = hier.fit(y, 100);
auto post = hier.posterior(y);          // ctx_post / sub_post
```

### 向量观测（StudentT / Huber / Laplace）

这三个分布额外带一个编译期维度参数 `D`（默认 1 = 标量观测，向后兼容）：

```cpp
// D = 1：标量观测，与旧代码完全一致
StudentTEmission<double> s1(2);

// D = 3：3 维向量观测，mu / sigma2 形状为 [K][3]
StudentTEmission<double, 3> s3(2);
s3.mu     = {{-2.0, 0.0, 2.0}, {2.0, 0.0, -2.0}};
s3.sigma2 = {{1.0, 0.5, 1.5}, {1.0, 1.0, 1.0}};
s3.nu     = 8.0;

auto model = make_hmm(s3);                  // ObsType = std::vector<double>
std::vector<std::vector<double>> y = ...;   // T × 3
auto fit = model.fit(y, 60);                // EM（椭圆多元 t，nu 共享）

// Huber 同理：各维独立 Huber 密度的乘积
HuberEmission<float, 4> h4(2);
auto hm = make_hmm(h4);                     // ObsType = std::vector<float>

// Laplace 同理：各维独立 Laplace 密度的乘积（位置用加权中位数更新）
LaplaceEmission<double, 3> lap3(2);
lap3.mu = {{-2.0, 0.0, 2.0}, {2.0, 0.0, -2.0}};
lap3.b  = {{0.5, 0.5, 0.5}, {0.5, 0.5, 0.5}};
auto lm = make_hmm(lap3);                   // ObsType = std::vector<double>
```

- `StudentTEmission<Scalar, D>`（D>1）：椭圆多元 t，共享自由度 `nu`、对角尺度矩阵
- `HuberEmission<Scalar, D>`（D>1）：各维独立 Huber 密度的乘积，逐维 IRLS
- `LaplaceEmission<Scalar, D>`（D>1）：各维独立 Laplace 密度的乘积，位置用加权中位数、尺度用加权平均绝对偏差

## float 还是 double？

- **float**：内存减半、吞吐约 1.5–2×，适合大规模序列；EM 偶发极微小非单调属正常（float 精度所限）
- **double**：默认选择，精度与 R 实现对拍到 1e-10

两种精度共用同一套模板代码，只在实例化时不同。

## 自定义发射分布

无需继承，三步接入（注意：内置已有 `LaplaceEmission`，自定义类型请换个名字）：

```cpp
struct MyEmission {
    int K; std::vector<double> mu, b;
    double log_prob(int j, double y) const;
    void   m_step(const std::vector<double>& Y,
                  const std::vector<std::vector<double>>& w);
};

namespace hmm {
template <> struct EmissionTraits<MyEmission> {
    using ScalarType = double;                       // 可选，缺省按 double
    using ObsType    = double;                       // 观测类型
    static double logp(const MyEmission& e, int j, double y) { return e.log_prob(j, y); }
    static void mstep(MyEmission& e, const std::vector<double>& Y,
                      const std::vector<std::vector<double>>& w) { e.m_step(Y, w); }
};
// 需要采样时再特化 EmissionSampler<MyEmission>::draw
}

auto m = make_hmm(MyEmission(2));   // 自动得到 HmmImpl<double, MyEmission>
```

完整示例见 [tests/test_custom_emission.cpp](tests/test_custom_emission.cpp)。
