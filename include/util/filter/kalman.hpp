#pragma once

#include <array>
#include <cstddef>

// linear Kalman filter with N states, sized at compile time so it doesn't allocate
//
// measurements are applied one scalar at a time, which avoids inverting a matrix. to fuse several
// sensors, call update() once for each, assuming their noise is independent of one another.
template <std::size_t N, typename T = float>
class KalmanFilter {
 public:
  using Vector = std::array<T, N>;
  using Matrix = std::array<Vector, N>;

  // covariance is how unsure we are of the initial state, zero means it is trusted completely
  void reset(const Vector& state, const Matrix& covariance = {}) {
    x = state;
    P = covariance;
  }

  const Vector& state() const { return x; }

  // for constraining the estimate, such as wrapping an angle. does not change the covariance.
  void set_state(std::size_t index, T value) { x[index] = value; }

  // x = F*x + control, P = FPF' + Q
  // control is the input already mapped into state space (B u)
  void predict(const Matrix& F, const Matrix& Q, const Vector& control = {}) {
    Vector nextX = control;
    Matrix FP{};

    for (std::size_t i = 0; i < N; i++) {
      for (std::size_t k = 0; k < N; k++) {
        nextX[i] += F[i][k] * x[k];

        for (std::size_t j = 0; j < N; j++) {
          FP[i][j] += F[i][k] * P[k][j];
        }
      }
    }

    for (std::size_t i = 0; i < N; i++) {
      for (std::size_t j = 0; j < N; j++) {
        P[i][j] = Q[i][j];

        for (std::size_t k = 0; k < N; k++) {
          P[i][j] += FP[i][k] * F[j][k];
        }
      }
    }

    x = nextX;
  }

  // innovation is measurement - H x. the caller works it out so that it can be wrapped or gated.
  // H maps the state to the measurement and R is the measurement noise variance, which must be > 0.
  void update(T innovation, const Vector& H, T R) {
    Vector PHt{};
    Vector HP{};

    for (std::size_t i = 0; i < N; i++) {
      for (std::size_t k = 0; k < N; k++) {
        PHt[i] += P[i][k] * H[k];
        HP[i] += H[k] * P[k][i];
      }
    }

    T S = R;

    for (std::size_t i = 0; i < N; i++) {
      S += H[i] * PHt[i];
    }

    for (std::size_t i = 0; i < N; i++) {
      const T gain = PHt[i] / S;
      x[i] += gain * innovation;

      for (std::size_t j = 0; j < N; j++) {
        P[i][j] -= gain * HP[j];
      }
    }
  }

 private:
  Vector x{};
  Matrix P{};
};
