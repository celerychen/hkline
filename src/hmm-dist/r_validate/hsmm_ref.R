# hsmm_ref.R — reference values for HSMM tests (pure R, no external deps)
#
# Model: K=2, D=4, T=12, Gaussian emissions, right-censored likelihood.
#
# Three independent computations are cross-checked before writing output:
#   1. BRUTE FORCE  — enumerate every segmentation of [1..T], weight each by
#      prior * prod dur * LB * (last segment: survival S).  This is the gold
#      reference, independent of any recursion.
#   2. SEGMENTED FORWARD — the recursion implemented in hsmm.h (re-derived
#      here from scratch).
#   3. FLAT HMM FORWARD — hazard expansion of dur into a K*D-state HMM and a
#      completely standard flat forward.
# Gamma and the Viterbi path also come from the brute-force enumeration.

set.seed(2024)

K <- 2; D <- 4; Tn <- 12
pi  <- c(0.6, 0.4)
A   <- matrix(c(0, 1,
                1, 0), nrow = K, byrow = TRUE)
dur <- matrix(c(0.5, 0.3, 0.2, 0.0,
                0.25, 0.25, 0.25, 0.25), nrow = K, byrow = TRUE)
mu  <- c(-1, 1); sigma2 <- c(0.5, 0.5)

slog <- function(x) ifelse(x > 0, log(x), -Inf)
lse2 <- function(a, b) {
  m <- max(a, b)
  if (!is.finite(m)) m else m + log(exp(a - m) + exp(b - m))
}
lse <- function(x) {
  m <- max(x)
  if (!is.finite(m)) m else m + log(sum(exp(x - m)))
}

# ---- observation sequence from the direct semi-Markov sampler -------------
y <- numeric(Tn); state <- integer(Tn)
i <- sample(K, 1, prob = pi); t <- 1
while (t <= Tn) {
  u <- sample(D, 1, prob = dur[i, ])
  for (k in seq_len(u)) {
    if (t > Tn) break
    state[t] <- i
    y[t] <- rnorm(1, mu[i], sqrt(sigma2[i]))
    t <- t + 1
  }
  if (t > Tn) break
  i <- sample(K, 1, prob = A[i, ])
}

logb <- matrix(0, Tn, K)
for (ii in 1:K) logb[, ii] <- dnorm(y, mu[ii], sqrt(sigma2[ii]), log = TRUE)
LB <- function(ii, s, e) {
  if (s > e) return(0)
  sum(logb[s:e, ii])
}
logdur <- slog(dur)
logS <- matrix(0, K, D)
for (ii in 1:K) {
  acc <- -Inf
  for (u in D:1) { acc <- lse2(acc, logdur[ii, u]); logS[ii, u] <- acc }
}
logA <- slog(A); logpi <- slog(pi)

# ---- 1. brute-force enumeration -------------------------------------------
bf_ll <- -Inf
bf_best <- -Inf
bf_best_seg <- NULL
bf_gamma <- matrix(0, Tn, K)
enum <- function(i, s, lp, segs) {
  umax <- min(D, Tn - s)            # complete segments end strictly before T
  if (umax >= 1) for (u in 1:umax) {
    lseg <- lp + logdur[i, u] + LB(i, s, s + u - 1)
    for (j in (1:K)[-i]) enum(j, s + u, lseg + logA[i, j], c(segs, list(c(i, u))))
  }
  if (Tn - s + 1 <= D) {            # censored final segment
    lS <- logS[i, Tn - s + 1]
    if (is.finite(lS)) {
      lw <- lp + LB(i, s, Tn) + lS
      w <- exp(lw)
      bf_ll <<- lse2(bf_ll, lw)
      if (lw > bf_best) {
        bf_best <<- lw
        bf_best_seg <<- c(segs, list(c(i, Tn - s + 1)))
      }
      # full-segmentation gamma contribution: every t is inside some segment
      pos <- 1
      for (seg in segs) {
        for (tt in pos:(pos + seg[2] - 1))
          bf_gamma[tt, seg[1]] <<- bf_gamma[tt, seg[1]] + w
        pos <- pos + seg[2]
      }
      for (tt in pos:Tn) bf_gamma[tt, i] <<- bf_gamma[tt, i] + w
    }
  }
}
for (i in 1:K) enum(i, 1, logpi[i], list())

# brute-force gamma accumulates raw joint weights — normalize by P(y)
bf_gamma <- bf_gamma / exp(bf_ll)

cat("brute logL   =", format(bf_ll, digits = 17), "\n")
cat("gamma rowsums:", format(rowSums(bf_gamma), digits = 10), "\n")
stopifnot(max(abs(rowSums(bf_gamma) - 1)) < 1e-8)

# Viterbi path from the best segmentation
vit_state <- integer(Tn); pos <- 1
for (seg in bf_best_seg) {
  vit_state[pos:(pos + seg[2] - 1)] <- seg[1]
  pos <- pos + seg[2]
}
stopifnot(pos == Tn + 1)

# ---- 2. segmented forward (independent re-derivation) ----------------------
alpha <- matrix(-Inf, Tn, K)
for (t in 1:Tn) for (i in 1:K) {
  v <- -Inf
  if (t <= D) v <- logpi[i] + logdur[i, t] + LB(i, 1, t)
  dmax <- min(D, t - 1)
  if (dmax >= 1) for (d in 1:dmax) {
    js <- (1:K)[-i]
    cc <- lse(alpha[t - d, js] + logA[js, i])
    v <- lse2(v, cc + logdur[i, d] + LB(i, t - d + 1, t))
  }
  alpha[t, i] <- v
}
ll_fwd <- -Inf
for (i in 1:K) for (tp in 0:(Tn - 1)) {
  prior <- if (tp == 0) logpi[i] else lse(alpha[tp, (1:K)[-i]] + logA[(1:K)[-i], i])
  surv <- if (Tn - tp <= D) logS[i, Tn - tp] else -Inf
  ll_fwd <- lse2(ll_fwd, prior + LB(i, tp + 1, Tn) + surv)
}
cat("fwd   logL   =", format(ll_fwd, digits = 17), "\n")
stopifnot(abs(ll_fwd - bf_ll) < 1e-8)

# ---- 3. flat HMM forward (hazard expansion) --------------------------------
N <- K * D
fpi <- numeric(N)
fA <- matrix(0, N, N)
for (i in 1:K) {
  fpi[(i - 1) * D + 1] <- pi[i]
  Srev <- numeric(D); acc <- 0
  for (u in D:1) { acc <- acc + dur[i, u]; Srev[u] <- acc }
  for (u in 1:D) {
    h <- if (u == D) 1 else dur[i, u] / Srev[u]
    src <- (i - 1) * D + u
    if (u < D) fA[src, (i - 1) * D + u + 1] <- 1 - h
    for (j in (1:K)[-i]) fA[src, (j - 1) * D + 1] <- h * A[i, j]
  }
}
flogb <- matrix(0, Tn, N)
for (i in 1:K) for (u in 1:D) flogb[, (i - 1) * D + u] <- logb[, i]
fa <- matrix(-Inf, Tn, N)
fa[1, ] <- slog(fpi) + flogb[1, ]
for (t in 2:Tn) for (n in 1:N)
  fa[t, n] <- lse(fa[t - 1, ] + slog(fA[, n])) + flogb[t, n]
ll_flat <- lse(fa[Tn, ])
cat("flat  logL   =", format(ll_flat, digits = 17), "\n")
stopifnot(abs(ll_flat - bf_ll) < 1e-8)

# ---- write fixture ---------------------------------------------------------
out <- file("r_validate/hsmm_ref_data.txt", "w")
writeLines(c(
  "# HSMM reference values — generated by hsmm_ref.R (pure R)",
  sprintf("# model: K=%d, D=%d, T=%d, Gaussian emissions, right-censored", K, D, Tn),
  "# REF_LOGL / REF_VITLOGP / REF_GAMMA are BRUTE-FORCE enumeration values;",
  "# the segmented forward and flat-HMM forward agreed to < 1e-8.",
  sprintf("T %d", Tn), sprintf("K %d", K), sprintf("D %d", D),
  paste0("Y ", paste(sprintf("%.17g", y), collapse = " ")),
  paste0("REF_LOGL ", sprintf("%.17g", bf_ll)),
  paste0("REF_VITLOGP ", sprintf("%.17g", bf_best)),
  paste0("REF_VITSTATE ", paste(vit_state - 1, collapse = " ")),
  "REF_GAMMA",
  apply(bf_gamma, 1, function(r) paste(sprintf("%.17g", r), collapse = " "))
), out)
close(out)
cat("fixture written: r_validate/hsmm_ref_data.txt\n")
