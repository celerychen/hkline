# validate.R — R reference for C++ HMM library
# Uses EXACT known parameters, no random simulation, so output is reproducible.

suppressPackageStartupMessages(library(HiddenMarkov))

# ============================================================
# TEST 1: Tiny 2-state × 4-symbol discrete HMM
# Hand-chosen tiny sequence of length 6 for exact decimal comparison.
# ============================================================
K <- 2; M <- 4; T <- 6
Pi <- c(0.6, 0.4)
A  <- matrix(c(0.7, 0.3, 0.2, 0.8), nrow=2, byrow=TRUE)   # row-stochastic
B  <- matrix(c(0.1, 0.2, 0.3, 0.4,
               0.4, 0.3, 0.2, 0.1), nrow=2, byrow=TRUE)   # row-stochastic
B_arr <- array(B, dim=c(K, M, 1))

# Deterministic observation sequence (0-indexed symbols 0..3)
y <- c(0, 1, 2, 3, 0, 1)
# We don't need hidden states; compute forward/backward directly.

# forwardback returns list with $logL, $alpha, $beta, $gamma
fb <- forwardback(y, Pi, A, "discrete", B_arr, pn=M)
cat("TEST1_TINY_LOGL=", format(fb$logL, digits=17), "\n")
cat("TEST1_TINY_ALPHA=\n")
print(fb$alpha)
cat("TEST1_TINY_BETA=\n")
print(fb$beta)
cat("TEST1_TINY_GAMMA=\n")
print(fb$gamma)

# Viterbi
mod <- dthmm(NULL, Pi, A, "discrete", B_arr, pn=M)
vit <- Viterbi(mod, x=y)
cat("TEST1_TINY_VIT=", paste(vit, collapse=","), "\n")

# ============================================================
# TEST 2: Longer deterministic sequence, same model
# Compute log-likelihood under true model.
# ============================================================
y2 <- c(0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3)
T2 <- length(y2)

fb2 <- forwardback(y2, Pi, A, "discrete", B_arr, pn=M)
cat("TEST2_LOGL=", format(fb2$logL, digits=17), "\n")
cat("TEST2_ALPHA_T1=", paste(fb2$alpha[1,], collapse=","), "\n")
cat("TEST2_ALPHA_T2=", paste(fb2$alpha[2,], collapse=","), "\n")
cat("TEST2_ALPHA_LAST=", paste(fb2$alpha[T2,], collapse=","), "\n")
cat("TEST2_GAMMA_T1=", paste(fb2$gamma[1,], collapse=","), "\n")
cat("TEST2_GAMMA_T2=", paste(fb2$gamma[2,], collapse=","), "\n")
cat("TEST2_GAMMA_LAST=", paste(fb2$gamma[T2,], collapse=","), "\n")
vit2 <- Viterbi(mod, x=y2)
cat("TEST2_VIT=", paste(vit2, collapse=","), "\n")

# ============================================================
# TEST 3: Baum-Welch fit — initialize from different params
# ============================================================
# Use a longer data sequence; generate deterministically by sampling with seed
set.seed(7)
T3 <- 200
q3 <- integer(T3); y3 <- integer(T3)
q3[1] <- sample(1:K, 1, prob=Pi)
y3[1] <- sample(0:(M-1), 1, prob=B[q3[1],])
for (t in 2:T3) {
    q3[t] <- sample(1:K, 1, prob=A[q3[t-1],])
    y3[t] <- sample(0:(M-1), 1, prob=B[q3[t],])
}
cat("# TEST3 y3[1..20]:", paste(y3[1:20], collapse=","), "\n")
cat("# TEST3 q3[1..20]:", paste(q3[1:20], collapse=","), "\n")

# Fit from uniform-ish initialization
init_Pi <- c(0.5, 0.5)
init_A  <- matrix(c(0.6, 0.4, 0.3, 0.7), nrow=2, byrow=TRUE)
init_B  <- array(c(rep(1/4, 8)), dim=c(K, M, 1))
mod_init <- dthmm(x=y3, Pi=init_Pi, delta=init_A, distn="discrete", pm=init_B, pn=M)
fit <- BaumWelch(mod_init, control=bwcontrol(maxiter=300, tol=1e-10, prt=FALSE))

fb3 <- forwardback(y3, fit$Pi, fit$delta, "discrete", fit$pm, pn=M)
cat("TEST3_FIT_LOGL=", format(fb3$logL, digits=17), "\n")
cat("TEST3_FIT_ITER=", fit$iterations, "\n")
cat("TEST3_FIT_PI=", paste(round(fit$Pi, 10), collapse=","), "\n")
cat("TEST3_FIT_A=", paste(round(fit$delta[1,1],10), ",", round(fit$delta[1,2],10), ",",
                    round(fit$delta[2,1],10), ",", round(fit$delta[2,2],10)), "\n")
cat("TEST3_FIT_B=", paste(round(fit$pm[1,,1], 10), collapse=","), "|",
    paste(round(fit$pm[2,,1], 10), collapse=","), "\n")

vit3 <- Viterbi(fit, x=y3)
cat("TEST3_VIT_ACC=", mean(vit3 == q3), "\n")

# ============================================================
# TEST 4: 2-state Gaussian HMM — logL under known model
# ============================================================
K4 <- 2
Pi4 <- c(0.5, 0.5)
A4  <- matrix(c(0.9, 0.1, 0.1, 0.9), nrow=2, byrow=TRUE)
mu4 <- c(0.0, 3.0)
sd4 <- c(1.0, 0.5)
pm4 <- matrix(c(mu4, sd4), nrow=2, ncol=2)  # col1=mu, col2=sd

set.seed(123)
T4 <- 100
q4 <- integer(T4); y4 <- numeric(T4)
q4[1] <- sample(1:K4, 1, prob=Pi4)
y4[1] <- rnorm(1, mu4[q4[1]], sd4[q4[1]])
for (t in 2:T4) {
    q4[t] <- sample(1:K4, 1, prob=A4[q4[t-1],])
    y4[t] <- rnorm(1, mu4[q4[t]], sd4[q4[t]])
}

fb4 <- forwardback(y4, Pi4, A4, "norm", pm4)
cat("TEST4_LOGL=", format(fb4$logL, digits=17), "\n")
cat("# TEST4 y4[1..5]:", paste(round(y4[1:5], 6), collapse=","), "\n")

# Fit Gaussian
init_Pi4 <- c(0.5, 0.5)
init_A4  <- matrix(c(0.8, 0.2, 0.2, 0.8), nrow=2, byrow=TRUE)
init_mu4 <- c(-1.0, 2.0)
init_sd4 <- c(1.0, 1.0)
init_pm4 <- matrix(c(init_mu4, init_sd4), nrow=2, ncol=2)
mod_init4 <- dthmm(x=y4, Pi=init_Pi4, delta=init_A4, distn="norm", pm=init_pm4)
fit4 <- BaumWelch(mod_init4, control=bwcontrol(maxiter=300, tol=1e-10, prt=FALSE))

fb4f <- forwardback(y4, fit4$Pi, fit4$delta, "norm", fit4$pm)
cat("TEST4_FIT_LOGL=", format(fb4f$logL, digits=17), "\n")
cat("TEST4_FIT_PI=", paste(round(fit4$Pi, 10), collapse=","), "\n")
cat("TEST4_FIT_A=", paste(round(fit4$delta[1,1],10), ",", round(fit4$delta[1,2],10), ",",
                    round(fit4$delta[2,1],10), ",", round(fit4$delta[2,2],10)), "\n")
cat("TEST4_FIT_MU=", paste(round(fit4$pm[,1], 10), collapse=","), "\n")
cat("TEST4_FIT_SD=", paste(round(fit4$pm[,2], 10), collapse=","), "\n")

vit4 <- Viterbi(fit4, x=y4)
cat("TEST4_VIT_ACC=", mean(vit4 == q4), "\n")

cat("\nALL_DONE\n")
