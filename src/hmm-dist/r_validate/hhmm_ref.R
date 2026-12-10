# hhmm_ref.R — pure-R reference for the C++ HHMM library
#
# Builds a 2-level HHMM (Fine 1998), flattens it to the equivalent
# product-state HMM (exact likelihood equivalence), then computes
# forward / Viterbi / posterior with plain R loops.  The C++ test
# suite must reproduce every number below to ~1e-12.
#
# Run: Rscript.exe hhmm_ref.R

options(digits = 17)

# ---------------------------------------------------------------
# log-sum-exp helpers
# ---------------------------------------------------------------
lse <- function(x) {
  if (all(is.infinite(x) & x < 0)) return(-Inf)
  m <- max(x); m + log(sum(exp(x - m)))
}

# ---------------------------------------------------------------
# Test model: K=2 contexts, M={2,3}, N=5 sub-states, 4 symbols
# (identical to the model in tests/test_hhmm.cpp TEST 1)
# ---------------------------------------------------------------
K <- 2; M <- c(2, 3); N <- sum(M); Msym <- 4
offset <- c(0, M[1])

pi0 <- c(0.7, 0.3)
A   <- matrix(c(0.60, 0.40,
                0.25, 0.75), nrow = K, byrow = TRUE)

pi_v <- list(c(0.8, 0.2), c(0.5, 0.3, 0.2))
Ah <- list(matrix(c(0.5, 0.3,
                    0.1, 0.3), nrow = 2, byrow = TRUE),
           matrix(c(0.4, 0.1, 0.2,
                    0.2, 0.3, 0.2,
                    0.1, 0.1, 0.4), nrow = 3, byrow = TRUE))
eend <- list(c(0.2, 0.6), c(0.3, 0.3, 0.4))

B <- rbind(c(0.7, 0.1, 0.1, 0.1),   # (ctx0, j0)
           c(0.1, 0.7, 0.1, 0.1),   # (ctx0, j1)
           c(0.1, 0.1, 0.7, 0.1),   # (ctx1, j0)
           c(0.1, 0.1, 0.1, 0.7),   # (ctx1, j1)
           c(0.3, 0.3, 0.2, 0.2))   # (ctx1, j2)

# row-sum sanity (Fine constraint)
for (i in 1:K) {
  for (j in 1:M[i]) {
    s <- sum(Ah[[i]][j, ]) + eend[[i]][j]
    stopifnot(abs(s - 1) < 1e-12)
  }
}

y <- c(0, 0, 1, 3, 2, 2, 0, 3, 1, 1, 2, 3)   # symbols 0..3, 0-indexed
T <- length(y)

# ---------------------------------------------------------------
# Flatten:  flat_pi[n] = pi0[i] * pi_v[i][j]
#           flat_A[(i,j)->(i,j')] = Ah[i][j][j'] + eend[i][j]*A[i][i]*pi_v[i][j']
#           flat_A[(i,j)->(i2,j2)] = eend[i][j]*A[i][i2]*pi_v[i2][j2]  (i2 != i)
# ---------------------------------------------------------------
flat_pi <- numeric(N)
flat_A  <- matrix(0, N, N)
for (i in 1:K) for (j in 1:M[i]) {
  n <- offset[i] + j
  flat_pi[n] <- pi0[i] * pi_v[[i]][j]
  for (j2 in 1:M[i]) {
    n2 <- offset[i] + j2
    flat_A[n, n2] <- flat_A[n, n2] + Ah[[i]][j, j2] + eend[[i]][j] * A[i, i] * pi_v[[i]][j2]
  }
  for (i2 in 1:K) if (i2 != i) {
    for (j2 in 1:M[i2]) {
      n2 <- offset[i2] + j2
      flat_A[n, n2] <- flat_A[n, n2] + eend[[i]][j] * A[i, i2] * pi_v[[i2]][j2]
    }
  }
}
cat("FLAT row sums:", paste(round(rowSums(flat_A), 12), collapse = ","), "\n")

# ---------------------------------------------------------------
# Flat forward / Viterbi / gamma (pure R, log space)
# ---------------------------------------------------------------
log_flat_pi <- log(flat_pi)
log_flat_A  <- log(flat_A)
log_b <- t(log(B[, y + 1]))        # T x N

# forward
alpha <- matrix(0, T, N)
alpha[1, ] <- log_flat_pi + log_b[1, ]
for (t in 2:T) for (n in 1:N)
  alpha[t, n] <- lse(alpha[t-1, ] + log_flat_A[, n]) + log_b[t, n]
logL <- lse(alpha[T, ])

# backward
beta <- matrix(0, T, N)
for (t in (T-1):1) for (n in 1:N)
  beta[t, n] <- lse(log_flat_A[n, ] + log_b[t+1, ] + beta[t+1, ])

# gamma
gamma <- matrix(0, T, N)
for (t in 1:T) {
  g <- exp(alpha[t, ] + beta[t, ] - logL)
  gamma[t, ] <- g / sum(g)
}

# viterbi
delta <- matrix(0, T, N); psi <- matrix(0, T, N)
delta[1, ] <- log_flat_pi + log_b[1, ]
for (t in 2:T) for (n in 1:N) {
  v <- delta[t-1, ] + log_flat_A[, n]
  b <- which.max(v)
  delta[t, n] <- v[b] + log_b[t, n]; psi[t, n] <- b
}
vpath <- integer(T); vpath[T] <- which.max(delta[T, ])
for (t in (T-1):1) vpath[t] <- psi[t+1, vpath[t+1]]

# ---------------------------------------------------------------
# Output (1-indexed in R -> subtract 1 when comparing to C++)
# ---------------------------------------------------------------
cat(sprintf("REF_LOGL=%.15f\n", logL))
cat("REF_FLAT_PI=", paste(flat_pi, collapse = ","), "\n")
cat("REF_FLAT_A=\n"); print(flat_A)
cat("REF_ALPHA_T1=", paste(alpha[1, ], collapse = ","), "\n")
cat("REF_ALPHA_T2=", paste(alpha[2, ], collapse = ","), "\n")
cat("REF_ALPHA_LAST=", paste(alpha[T, ], collapse = ","), "\n")
cat("REF_GAMMA_T1=", paste(gamma[1, ], collapse = ","), "\n")
cat("REF_GAMMA_T2=", paste(gamma[2, ], collapse = ","), "\n")
cat("REF_GAMMA_LAST=", paste(gamma[T, ], collapse = ","), "\n")
cat("REF_VPATH_FLAT=", paste(vpath - 1, collapse = ","), "\n")   # 0-indexed
# context path: state n -> context i (n in offset[i]+1 .. offset[i]+M[i])
ctx_path <- vapply(vpath, function(n) {
  i <- 1; while (!(n > offset[i] && n <= offset[i] + M[i])) i <- i + 1; i - 1
}, numeric(1))
cat("REF_VPATH_CTX=", paste(ctx_path, collapse = ","), "\n")
cat("REF_VPATH_SUB=", paste(vpath - 1 - offset[ctx_path + 1], collapse = ","), "\n")
cat("REF_LOGP_VIT=", sprintf("%.15f", max(delta[T, ])), "\n")

cat("\nALL_DONE\n")
