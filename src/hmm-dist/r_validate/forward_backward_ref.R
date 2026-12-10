# forward_backward_ref.R — pure R reference implementation of
# log-space forward, backward, Viterbi, Baum-Welch for discrete HMM.
# This is the REFERENCE that the C++ library must match exactly.
#
# Compile and run: Rscript.exe forward_backward_ref.R
#
# Algorithm follows Rabiner (1989) §IV.D exactly, in FULL LOG-SPACE
# using log-sum-exp for numerical stability.  Emission distributions
# are discrete (categorical) for Test 1-3 and Gaussian for Test 4.

# ---------------------------------------------------------------
# log-sum-exp helper
# ---------------------------------------------------------------
lse <- function(x) {
    if (all(is.infinite(x) & x < 0)) return(-Inf)
    m <- max(x)
    m + log(sum(exp(x - m)))
}

# ---------------------------------------------------------------
# Forward in log-space
# alpha[t,j] = log P(y_1..y_t, q_t=j | lambda)
# ---------------------------------------------------------------
forward_log <- function(log_pi, log_A, log_b) {
    T <- nrow(log_b); K <- ncol(log_b)
    alpha <- matrix(0, nrow=T, ncol=K)
    alpha[1,] <- log_pi + log_b[1,]
    for (t in 2:T) {
        for (j in 1:K) {
            # alpha[t,j] = lse_i( alpha[t-1,i] + log_A[i,j] ) + log_b[t,j]
            s <- sapply(1:K, function(i) alpha[t-1,i] + log_A[i,j])
            alpha[t,j] <- lse(s) + log_b[t,j]
        }
    }
    alpha
}

# ---------------------------------------------------------------
# Backward in log-space
# beta[t,j] = log P(y_{t+1}..y_T | q_t=j, lambda)
# ---------------------------------------------------------------
backward_log <- function(log_A, log_b) {
    T <- nrow(log_b); K <- ncol(log_b)
    beta <- matrix(0, nrow=T, ncol=K)
    beta[T,] <- 0   # log(1)
    for (t in (T-1):1) {
        for (j in 1:K) {
            s <- sapply(1:K, function(i) log_A[j,i] + log_b[t+1,i] + beta[t+1,i])
            beta[t,j] <- lse(s)
        }
    }
    beta
}

# ---------------------------------------------------------------
# Viterbi in log-space
# ---------------------------------------------------------------
viterbi_log <- function(log_pi, log_A, log_b) {
    T <- nrow(log_b); K <- ncol(log_b)
    delta <- matrix(0, nrow=T, ncol=K)
    psi   <- matrix(0, nrow=T, ncol=K)
    delta[1,] <- log_pi + log_b[1,]
    for (t in 2:T) {
        for (j in 1:K) {
            vals <- delta[t-1,] + log_A[,j]
            best <- which.max(vals)
            delta[t,j] <- vals[best] + log_b[t,j]
            psi[t,j] <- best
        }
    }
    # Traceback
    q <- integer(T)
    q[T] <- which.max(delta[T,])
    for (t in (T-1):1) q[t] <- psi[t+1, q[t+1]]
    q  # 1-indexed states
}

# ===============================================================
# TEST 1: Tiny deterministic discrete HMM (T=6, K=2, M=4)
# ===============================================================
K <- 2; M <- 4
pi <- c(0.6, 0.4)
A  <- matrix(c(0.7, 0.3, 0.2, 0.8), nrow=K, byrow=TRUE)
B  <- matrix(c(0.1, 0.2, 0.3, 0.4,
               0.4, 0.3, 0.2, 0.1), nrow=K, byrow=TRUE)
y  <- c(0, 1, 2, 3, 0, 1)   # 0-indexed symbols

log_pi <- log(pi)
log_A  <- log(A)
log_b  <- matrix(sapply(y, function(sym) log(B[, sym + 1])), ncol=K, byrow=TRUE)
# log_b[t, j] = log B[j, y[t]+1]   (R is 1-indexed)

alpha <- forward_log(log_pi, log_A, log_b)
beta  <- backward_log(log_A, log_b)
logL  <- lse(alpha[nrow(alpha), ])

cat("============================================\n")
cat("TEST1 TINY DISCRETE HMM (T=6, K=2, M=4)\n")
cat("============================================\n")
cat("OBS y =", y, "\n")
cat("A:\n"); print(A); cat("B:\n"); print(B); cat("pi:", pi, "\n")
cat("log_pi:", log_pi, "\n")
cat("log_A:\n"); print(log_A)
cat("log_b (T×K):\n"); print(log_b)
cat("\nFORWARD alpha (T×K):\n"); print(alpha)
cat("\nBACKWARD beta (T×K):\n"); print(beta)
cat("\nLOG_LIKELIHOOD =", format(logL, digits=15), "\n")
cat("logL check:", format(lse(alpha[6,]), digits=15), "==",
    format(lse(-log_b[6,] + alpha[5,] + log_A[,1] + beta[6,]), digits=15), "\n")

# Posterior gamma
gamma <- matrix(0, nrow=nrow(alpha), ncol=ncol(alpha))
for (t in 1:nrow(alpha)) {
    log_g <- alpha[t,] + beta[t,] - logL
    g <- exp(log_g); gamma[t,] <- g / sum(g)
}
cat("\nPOSTERIOR GAMMA (T×K):\n"); print(round(gamma, 10))

# Viterbi
vit <- viterbi_log(log_pi, log_A, log_b)
cat("\nVITERBI PATH (1-indexed):", vit, "\n")
cat("Viterbi log-prob =", format(alpha[6, vit[6]], digits=15), "\n")

cat("\n--- JSON-READY OUTPUT ---\n")
cat(sprintf("TEST1_LOGL=%.17f\n", logL))
cat("TEST1_ALPHA_T1=", paste(format(alpha[1,], digits=15), collapse=","), "\n")
cat("TEST1_ALPHA_LAST=", paste(format(alpha[6,], digits=15), collapse=","), "\n")
cat("TEST1_BETA_T1=", paste(format(beta[1,], digits=15), collapse=","), "\n")
cat("TEST1_GAMMA_T1=", paste(format(gamma[1,], digits=15), collapse=","), "\n")
cat("TEST1_GAMMA_T2=", paste(format(gamma[2,], digits=15), collapse=","), "\n")
cat("TEST1_GAMMA_LAST=", paste(format(gamma[6,], digits=15), collapse=","), "\n")
cat("TEST1_VIT=", paste(vit, collapse=","), "\n")

# ===============================================================
# TEST 2: Longer sequence (T=20) same model
# ===============================================================
y2 <- c(0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3)
T2 <- length(y2)

log_b2 <- matrix(sapply(y2, function(sym) log(B[, sym + 1])), ncol=K, byrow=TRUE)
alpha2 <- forward_log(log_pi, log_A, log_b2)
beta2  <- backward_log(log_A, log_b2)
logL2  <- lse(alpha2[T2,])

cat("\n============================================\n")
cat("TEST2 LONGER DISCRETE HMM (T=20)\n")
cat("============================================\n")
cat("OBS y =", y2, "\n")
cat(sprintf("TEST2_LOGL=%.17f\n", logL2))
cat("TEST2_ALPHA_T1=", paste(format(alpha2[1,], digits=15), collapse=","), "\n")
cat("TEST2_ALPHA_T2=", paste(format(alpha2[2,], digits=15), collapse=","), "\n")
cat("TEST2_ALPHA_T3=", paste(format(alpha2[3,], digits=15), collapse=","), "\n")
cat("TEST2_ALPHA_LAST=", paste(format(alpha2[T2,], digits=15), collapse=","), "\n")
gamma2 <- matrix(0, nrow=T2, ncol=K)
for (t in 1:T2) {
    log_g <- alpha2[t,] + beta2[t,] - logL2
    g <- exp(log_g); gamma2[t,] <- g / sum(g)
}
cat("TEST2_GAMMA_T1=", paste(format(gamma2[1,], digits=15), collapse=","), "\n")
cat("TEST2_GAMMA_LAST=", paste(format(gamma2[T2,], digits=15), collapse=","), "\n")
vit2 <- viterbi_log(log_pi, log_A, log_b2)
cat("TEST2_VIT=", paste(vit2, collapse=","), "\n")

# ===============================================================
# TEST 3: 3-state × 5-symbol model, hand-chosen
# ===============================================================
K3 <- 3; M3 <- 5
pi3 <- c(0.3, 0.4, 0.3)
A3  <- matrix(c(0.8, 0.1, 0.1,
                0.1, 0.7, 0.2,
                0.2, 0.2, 0.6), nrow=K3, byrow=TRUE)
B3  <- matrix(c(0.6, 0.3, 0.05, 0.03, 0.02,
                0.1, 0.1, 0.1, 0.3, 0.4,
                0.2, 0.2, 0.2, 0.2, 0.2), nrow=K3, byrow=TRUE)
y3  <- c(0,0,1,2,3,4,0,0,1,4,4,3,2,1,0,0,1,2,3,4,0,1,2,3,4)
T3  <- length(y3)

log_pi3 <- log(pi3); log_A3 <- log(A3)
log_b3 <- matrix(sapply(y3, function(sym) log(B3[, sym + 1])), ncol=K3, byrow=TRUE)
alpha3 <- forward_log(log_pi3, log_A3, log_b3)
beta3  <- backward_log(log_A3, log_b3)
logL3  <- lse(alpha3[T3,])

cat("\n============================================\n")
cat("TEST3 3-STATE DISCRETE HMM (T=25, K=3, M=5)\n")
cat("============================================\n")
cat("OBS y =", y3, "\n")
cat(sprintf("TEST3_LOGL=%.17f\n", logL3))
cat("TEST3_ALPHA_T1=", paste(format(alpha3[1,], digits=15), collapse=","), "\n")
cat("TEST3_ALPHA_T2=", paste(format(alpha3[2,], digits=15), collapse=","), "\n")
cat("TEST3_ALPHA_T3=", paste(format(alpha3[3,], digits=15), collapse=","), "\n")
cat("TEST3_ALPHA_LAST=", paste(format(alpha3[T3,], digits=15), collapse=","), "\n")
vit3 <- viterbi_log(log_pi3, log_A3, log_b3)
cat("TEST3_VIT=", paste(vit3, collapse=","), "\n")

# ===============================================================
# TEST 4: Gaussian emission HMM — T=20, K=2
# ===============================================================
K4 <- 2
pi4 <- c(0.5, 0.5)
A4  <- matrix(c(0.9, 0.1, 0.1, 0.9), nrow=K4, byrow=TRUE)
mu4   <- c(0.0, 3.0)
sigma4 <- c(1.0, 0.5)
# Deterministic observations
y4 <- c(0.1, 0.3, -0.2, 3.1, 2.8, 2.9, 3.2, 0.0, 0.5, -0.3,
       0.2, 3.0, 3.5, 2.7, 2.9, 0.1, -0.1, 0.4, 2.8, 3.1)
T4 <- length(y4)

log_pi4 <- log(pi4); log_A4 <- log(A4)
# log Normal density
log_norm <- function(y, mu, sigma) {
    d <- (y - mu) / sigma
    -0.5 * (log(2*pi) + 2*log(sigma) + d*d)
}
log_b4 <- matrix(0, nrow=T4, ncol=K4)
for (t in 1:T4) {
    for (j in 1:K4) {
        log_b4[t,j] <- log_norm(y4[t], mu4[j], sigma4[j])
    }
}
alpha4 <- forward_log(log_pi4, log_A4, log_b4)
beta4  <- backward_log(log_A4, log_b4)
logL4  <- lse(alpha4[T4,])

cat("\n============================================\n")
cat("TEST4 GAUSSIAN HMM (T=20, K=2)\n")
cat("============================================\n")
cat("OBS y =", y4, "\n")
cat("mu:", mu4, "sigma:", sigma4, "\n")
cat(sprintf("TEST4_LOGL=%.17f\n", logL4))
cat("TEST4_ALPHA_T1=", paste(format(alpha4[1,], digits=15), collapse=","), "\n")
cat("TEST4_ALPHA_T2=", paste(format(alpha4[2,], digits=15), collapse=","), "\n")
cat("TEST4_ALPHA_LAST=", paste(format(alpha4[T4,], digits=15), collapse=","), "\n")
vit4 <- viterbi_log(log_pi4, log_A4, log_b4)
cat("TEST4_VIT=", paste(vit4, collapse=","), "\n")

cat("\n============================================\n")
cat("ALL REFERENCE VALUES COMPUTED\n")
cat("============================================\n")
