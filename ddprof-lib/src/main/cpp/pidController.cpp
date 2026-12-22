/*
 * Copyright 2023, 2026, Datadog, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "pidController.h"

double PidController::compute(u64 input, double time_delta_coefficient) {
  return computeInternal(input, time_delta_coefficient, false, 0.0, 0.0, 0.0);
}

double PidController::computeBounded(u64 input, double time_delta_coefficient, double current_value,
                                     double min_value, double max_value) {
  return computeInternal(input, time_delta_coefficient, true, current_value, min_value, max_value);
}

double PidController::computeInternal(u64 input, double time_delta_coefficient, bool bounded,
                                      double current_value, double min_value, double max_value) {
  // time_delta_coefficient allows variable sampling window
  // the values are linearly scaled using that coefficient to reinterpret the
  // given value within the expected sampling window
  double absolute_error =
      static_cast<double>(_target) - input * time_delta_coefficient;

  double avg_error = (_alpha * absolute_error) + ((1 - _alpha) * _avg_error);
  double derivative = avg_error - _avg_error;

  // PID formula:
  // u[k] = Kp e[k] + Ki e_i[k] + Kd e_d[k], control signal
  double signal = _proportional_gain * absolute_error +
                  _integral_gain * _integral_value +
                  _derivative_gain * derivative;

  // Conditional integration (anti-windup): while the actuator is clamped and the
  // error pushes further into the clamp, integrating only builds debt a later
  // opposite-phase burst must unwind. The error filter still tracks, keeping the
  // derivative term valid when integration resumes.
  bool integrate = true;
  if (bounded) {
    double actuator = current_value - signal;
    integrate = !((actuator < min_value && absolute_error > 0) ||
                  (actuator > max_value && absolute_error < 0));
  }
  if (integrate) {
    _integral_value += absolute_error;
  }
  _avg_error = avg_error;

  return signal;
}
