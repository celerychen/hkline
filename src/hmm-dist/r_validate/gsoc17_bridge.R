# gsoc17_bridge.R — 与 gsoc17-hhmm-master 参考代码的桥接验证
#
# 参考仓库没有单元测试：hhmm/main.R 是 rstan MCMC 脚本，sim-fine1998.R
# 只做采样画图。唯一能直接对比的产物是它的采样器
# (hhmm/R/hhmm-sim.R，基于 ref 包引用语义的递归激活)。
#
# 本脚本：
#   1. 逐字复刻 hhmm/main.R 的 2x2 高斯混合 HHMM 树（严格两层：
#      每步都经 root 重新激活），用参考采样器原样采样；
#   2. 把 seed=9000 的 T=200 序列写入 gsoc17_bridge_data.txt；
#   3. 计算该树隐含的 i.i.d. 四分量高斯混合的闭式对数似然；
#   4. 大样本 (T=200k) 统计四分量频率。
#
# 文件格式（供 C++ tests/test_gsoc17_bridge.cpp 读取）：
#   # GSOC17_LOGL <closed-form logL>
#   # GSOC17_FREQ <f1> <f2> <f3> <f4>   (参考采样器的分量频率)
#   <200 个观测值，每行一个>
#
# C++ 侧把该树精确映射为 HHMM<GaussianEmission>：
#   ctx0 = q21 {mu=-50,-25}, pi_v=.5/.5, P(ctx)=.35
#   ctx1 = q22 {mu= 50, 25}, pi_v=.8/.2, P(ctx)=.65
#   eend=1, Ah=0 → A 的每行都等于 pi0（END 后回 root 重抽）

# ---- 定位仓库根目录（脚本位于 hmm/r_validate/）----
fa <- grep("^--file=", commandArgs(FALSE), value = TRUE)
script.path <- normalizePath(sub("^--file=", "", fa[1]))
script.dir  <- dirname(script.path)
hmm.root    <- dirname(script.dir)

library(ref)  # 参考采样器依赖（从 CRAN 归档修补 is.R() 后安装）
source(file.path(hmm.root, "gsoc17-hhmm-master", "hhmm", "R", "hhmm-sim.R"))
setwd(script.dir)

# ---- 2x2 高斯混合树，逐字取自 hhmm/main.R ----
r   <- root_node(
  pi_d = c(0.35, 0.65, 0),
  A_d  = matrix(c(0.0, 0.0, 1.0,
                  0.0, 0.0, 1.0,
                  0.0, 0.0, 1.0), nrow = 3, byrow = TRUE))

q21 <- internal_node(d = 2, i = 1,
  pi_d = c(0.5, 0.5, 0),
  A_d  = matrix(c(0.0, 0.0, 1.0,
                  0.0, 0.0, 1.0,
                  0.0, 0.0, 1.0), nrow = 3, byrow = TRUE))

q31 <- production_node(d = 3, i = 1,
  obs.mod = obsmodel_gaussian, obs.par = list(mu = -50, sigma = 1))
q32 <- production_node(d = 3, i = 2,
  obs.mod = obsmodel_gaussian, obs.par = list(mu = -25, sigma = 1))
q3e <- end_node(d = 3, i = 3)

q22 <- internal_node(d = 2, i = 2,
  pi_d = c(0.8, 0.2, 0),
  A_d  = matrix(c(0.0, 0.0, 1.0,
                  0.0, 0.0, 1.0,
                  0.0, 0.0, 1.0), nrow = 3, byrow = TRUE))

q41 <- production_node(d = 3, i = 1,
  obs.mod = obsmodel_gaussian, obs.par = list(mu = 50, sigma = 1))
q42 <- production_node(d = 3, i = 2,
  obs.mod = obsmodel_gaussian, obs.par = list(mu = 25, sigma = 1))
q4e <- end_node(d = 3, i = 3)

q2e <- end_node(d = 2, i = 3)

set_children(r,   list(as.ref(q21), as.ref(q22), as.ref(q2e)))
set_children(q21, list(as.ref(q31), as.ref(q32), as.ref(q3e)))
set_children(q22, list(as.ref(q41), as.ref(q42), as.ref(q4e)))

set_parent(q21, as.ref(r));  set_parent(q22, as.ref(r));  set_parent(q2e, as.ref(r))
set_parent(q31, as.ref(q21)); set_parent(q32, as.ref(q21)); set_parent(q3e, as.ref(q21))
set_parent(q41, as.ref(q22)); set_parent(q42, as.ref(q22)); set_parent(q4e, as.ref(q22))

# ---- seed=9000 的 T=200 序列（main.R 用 2x100 段限制递归深度）----
set.seed(9000)
x <- as.numeric(unlist(lapply(1:2, function(.) activate(r, T.length = 100))))
stopifnot(length(x) == 200, !anyNA(x))

# ---- 参考采样器实际语义（重要发现）----
# hhmm-sim.R 第 85 行 sample(get_siblings(n), 1, prob=get_parent(n)$A_d[, n$i])：
# get_parent(n) 返回 ref 包装对象，$A_d 取到 NULL → sample(prob=NULL) 均匀抽样，
# A_d 转移矩阵从未生效。对本树，其实际语义可精确推导：
#   发射后 sample(r 的孩子们, 均匀 1/3)：q21 → ctx0 发射；q22 → ctx1 发射；
#   q2e → root 重抽 pi_d(0.35/0.65)。与当前上下文无关，故
#   P(next=ctx0) = 1/3 + (1/3)(0.35) = 0.45，P(next=ctx1) = 0.55
# 等价两层 HHMM：pi0=[0.35,0.65]（首步），A=[[0.45,0.55],[0.45,0.55]]，
# eend=1，Ah=0，pi_v 同原树。大样本占用 0.45/0.55（实测 0.449/0.551 吻合）。
# flat 化：flat_pi = pi0 (x) pi_v = [.175 .175 .52 .13]（首步），
#           flat_A 每行 = A (x) pi_v = [.225 .225 .44 .11]（t>=1 独立同分布）

# ---- 该实际语义的闭式对数似然 ----
w0 <- c(0.35 * 0.5, 0.35 * 0.5, 0.65 * 0.8, 0.65 * 0.2)  # flat 初始
wr <- c(0.45 * 0.5, 0.45 * 0.5, 0.55 * 0.8, 0.55 * 0.2)  # flat 转移行
mu <- c(-50, -25, 50, 25)
dens <- function(v, w) sum(w * dnorm(v, mu, 1))
logl <- log(dens(x[1], w0)) +
  sum(vapply(x[-1], function(v) log(dens(v, wr)), numeric(1)))
cat(sprintf("closed-form logL of reference ACTUAL semantics (T=200) = %.15g\n", logl))

# ---- 大样本统计（参考采样器的分量频率）----
print_saved <- print
assign("print", function(...) invisible(NULL), envir = globalenv())  # 屏蔽逐点日志
set.seed(123)
big <- as.numeric(unlist(lapply(1:2000, function(.) activate(r, T.length = 100))))
assign("print", print_saved, envir = globalenv())

cls <- vapply(big, function(v) which.min(abs(v - mu)), integer(1))
f <- as.numeric(table(factor(cls, levels = 1:4))) / length(big)
cat(sprintf("gsoc17 sampler freq = %.6f %.6f %.6f %.6f  (theory .225 .225 .44 .11)\n",
            f[1], f[2], f[3], f[4]))

# ---- 导出 fixture ----
lines <- c(
  sprintf("# GSOC17_LOGL %.17g", logl),
  sprintf("# GSOC17_FREQ %.10f %.10f %.10f %.10f", f[1], f[2], f[3], f[4]),
  sprintf("%.17g", x))
writeLines(lines, "gsoc17_bridge_data.txt")
cat("wrote gsoc17_bridge_data.txt\n")
