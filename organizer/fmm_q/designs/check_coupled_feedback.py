"""Verify the response-driven deformation rule on a small two-band medium."""

import numpy as np

from check_online_updates import BETA, GAMMA, SIGMA, TAU, TOL, as_input, full_kernels, kernel_entries, solve


def feedback_data(medium, axis, drive, channel_mix, dispersion, base, *, sigma=SIGMA, tau=TAU):
    position, _, _, length = medium
    projection = position @ axis
    mode = (projection - projection.mean())[:, None] * (drive @ dispersion)
    mode_norm = np.linalg.norm(mode)
    if mode_norm:
        mode /= mode_norm
    scale = max(1.0, np.linalg.norm(drive))

    nodes = np.arange(len(position))
    envelope = kernel_entries(medium, nodes, nodes, axis=axis, stretch=base)[0]
    degree = BETA + envelope.sum(axis=1)
    directional_exponents = (projection[:, None] - projection[None, :]) ** 2
    directional_exponents /= length[:, None] ** 2 + length[None, :] ** 2
    eta = max((degree - BETA) / degree)
    kernel_lipschitz = (1 + eta) * max((directional_exponents * envelope).sum(axis=1) / degree)
    row_drives = np.sum(drive**2, axis=1)
    couplings = GAMMA * (0.25 + 0.75 * row_drives / (drive.shape[1] + row_drives))
    coherent_gain = max(couplings) * np.linalg.norm(channel_mix, ord=2)
    dispersion_gain = sigma * np.linalg.norm(dispersion, ord=2)
    mu = 1 - coherent_gain * eta
    drive_norm = np.linalg.norm(drive)
    # The small reference medium has B=0.
    size_bound = min(drive_norm + tau * np.sqrt(drive.shape[1]) * np.linalg.norm(couplings), drive_norm / mu)
    solution_lipschitz = kernel_lipschitz * size_bound * (coherent_gain + dispersion_gain) / mu
    return mode, scale, mu, solution_lipschitz


def fixed_solution(medium, axis, drive, channel_mix, dispersion, stretch, *, sigma=SIGMA, tau=TAU, residual_tol=1e-12):
    kernels = full_kernels(medium, axis=axis, stretch=stretch)[1]
    return solve(kernels, drive, channel_mix, dispersion, sigma=sigma, tau=tau, residual_tol=residual_tol)


def residual_norm(medium, axis, drive, channel_mix, dispersion, stretch, solution, *, sigma=SIGMA, tau=TAU):
    coherent, dispersive = full_kernels(medium, axis=axis, stretch=stretch)[1]
    row_drives = np.sum(drive**2, axis=1)
    couplings = GAMMA * (0.25 + 0.75 * row_drives / (drive.shape[1] + row_drives))
    source = drive + couplings[:, None] * tau * np.tanh(coherent @ solution @ channel_mix.T / tau)
    return np.linalg.norm(solution + sigma * dispersive @ solution @ dispersion - source)


def feedback_stretch(solution, drive, base, gain, mode, scale):
    response = abs(np.sum(mode * (solution - drive))) / scale
    return min(1.0, base + gain * response)


def solve_closed(medium, axis, drive, channel_mix, dispersion, base, gain, data, *, sigma=SIGMA, tau=TAU, anchor_tol=None):
    mode, scale, mu, solution_lipschitz = data
    contraction = gain * solution_lipschitz / scale
    assert contraction <= 0.95

    outer_evaluations = 0

    def evaluate(stretch):
        nonlocal outer_evaluations
        outer_evaluations += 1
        for residual_tol in (1e-12, 1e-13, 1e-14):
            solution = fixed_solution(
                medium, axis, drive, channel_mix, dispersion, stretch,
                sigma=sigma, tau=tau, residual_tol=residual_tol,
            )
            if anchor_tol is not None:
                solution = as_input(solution)
            residual = residual_norm(
                medium, axis, drive, channel_mix, dispersion, stretch, solution, sigma=sigma, tau=tau,
            )
            height = stretch - feedback_stretch(solution, drive, base, gain, mode, scale)
            height_error = gain * residual / (scale * mu)
            stretch_error = (abs(height) + height_error) / (1 - contraction)
            solution_error = residual / mu + solution_lipschitz * stretch_error
            response_lower_bound = np.linalg.norm(solution - drive) - solution_error
            if anchor_tol is None:
                certified = (
                    solution_error <= 1e-10 * response_lower_bound
                    and residual <= 1e-11 * response_lower_bound
                )
            else:
                certified = solution_error <= 0.25 * anchor_tol * response_lower_bound
            if certified or abs(height) > height_error:
                return height, solution, solution_error, certified
        raise RuntimeError('The inner residual could not certify a sign or the solution')

    lower, upper = base, 1.0
    low_value, opened, bound, certified = evaluate(lower)
    if certified:
        return lower, opened, opened, bound, outer_evaluations
    high_value, solution, bound, certified = evaluate(upper)
    if certified:
        return upper, solution, opened, bound, outer_evaluations
    assert low_value < 0 < high_value
    previous_side = 0
    slow_steps = 0
    for _ in range(60):
        width = upper - lower
        stretch = lower - low_value * width / (high_value - low_value)
        if slow_steps >= 3 or not lower < stretch < upper:
            stretch = lower + 0.5 * width
            slow_steps = 0
        height, solution, bound, certified = evaluate(stretch)
        if certified:
            return stretch, solution, opened, bound, outer_evaluations
        if height < 0:
            lower, low_value = stretch, height
            if previous_side == -1:
                high_value *= 0.5
            previous_side = -1
        else:
            upper, high_value = stretch, height
            if previous_side == 1:
                low_value *= 0.5
            previous_side = 1
        slow_steps = slow_steps + 1 if upper - lower > 0.75 * width else 0
    raise RuntimeError('Bracketed solve did not reach the joint certificate')


def check(seed):
    rng = np.random.default_rng(seed)
    count, channels = 128, 4
    position = rng.normal(scale=0.045, size=(count, 3))
    position[:count // 2, 0] -= 0.9
    position[count // 2:, 0] += 0.9
    phase = rng.normal(scale=0.04, size=count)
    phase[:count // 2] += np.pi / 2
    before = tuple(map(as_input, (position, np.zeros_like(position), phase, np.ones(count))))
    after = tuple(field.copy() for field in before)
    after[0][15] = as_input([2.1, -0.35, 0.08])
    after[1][15] = as_input([1.0, 0.3, -0.1])
    after[2][15] = as_input(-0.9)
    after[3][15] = as_input(3.8)
    axis = np.array([1.0, 0.0, 0.0])
    dispersion = as_input(np.diag([-0.9, -0.4, 0.3, 0.9]))
    channel_mix = as_input(0.95 * np.roll(np.eye(channels), 1, axis=0))
    for base_value in (0.04, 0.12, 0.24):
        base = float(as_input(base_value))
        drive = as_input(rng.normal(scale=0.05, size=(count, channels)) + [1.0, 0.6, -0.5, 0.2])
        before_data = feedback_data(before, axis, drive, channel_mix, dispersion, base)
        after_data = feedback_data(after, axis, drive, channel_mix, dispersion, base)
        gain = float(as_input(0.94 * after_data[1] / max(before_data[3], after_data[3])))
        _, z01, z00, _, evaluations_before = solve_closed(before, axis, drive, channel_mix, dispersion, base, gain, before_data)
        stretch, z11, z10, solution_bound, evaluations_after = solve_closed(
            after, axis, drive, channel_mix, dispersion, base, gain, after_data,
        )
        assert base < stretch < 1.0
        response = np.linalg.norm(z11 - drive)
        assert response / np.linalg.norm(z11) >= 0.2
        frozen_error = np.linalg.norm(z11 - z10) / (response * TOL)
        once_stretch = feedback_stretch(z10, drive, base, gain, *after_data[:2])
        applied_once = fixed_solution(after, axis, drive, channel_mix, dispersion, once_stretch)
        once_error = np.linalg.norm(z11 - applied_once) / (response * TOL)
        interaction = np.linalg.norm(z11 - z10 - z01 + z00) / (response * TOL)
        assert frozen_error >= 4.0
        assert once_error > 1.0
        assert interaction >= 1.0
        assert solution_bound / response <= 1e-10
        _, anchor, _, anchor_bound, anchor_evaluations = solve_closed(
            after, axis, drive, channel_mix, dispersion, base, gain, after_data, anchor_tol=TOL,
        )
        anchor_error = np.linalg.norm(anchor - z11, axis=1)
        assert np.all(np.isfinite(anchor))
        assert np.linalg.norm(anchor_error) <= anchor_bound + solution_bound
        assert np.linalg.norm(anchor_error) / (response + 1e-12) <= 0.25 * TOL + 1e-10
        row_error = anchor_error / (response / np.sqrt(count) + 1e-12)
        index_99 = int(0.99 * (count - 1))
        assert np.sort(row_error)[index_99] <= 3.5 * TOL
        assert max(row_error) <= 10.0 * TOL
        print(
            f'{seed:3d}  {base:.2f}  {stretch:.4f}   {frozen_error:8.2f}   '
            f'{once_error:7.2f}   {interaction:11.2f}   '
            f'{evaluations_before:2d}/{evaluations_after:2d}            {anchor_evaluations:2d}'
        )

    fixed_base = 1.0
    fixed_data = feedback_data(after, axis, drive, channel_mix, dispersion, fixed_base)
    fixed_gain = 0.5 * fixed_data[1] / fixed_data[3]
    endpoint, _, _, _, evaluations = solve_closed(
        after, axis, drive, channel_mix, dispersion, fixed_base, fixed_gain, fixed_data,
    )
    assert endpoint == 1.0 and evaluations == 1
    endpoint, _, _, _, evaluations = solve_closed(after, axis, drive, channel_mix, dispersion, base, 0.0, after_data)
    assert endpoint == base and evaluations == 1


def check_r7_window(seed):
    rng = np.random.default_rng(seed)
    count, channels = 256, 24
    position = rng.normal(scale=0.045, size=(count, 3))
    position[:count // 2, 0] -= 0.9
    position[count // 2:, 0] += 0.9
    phase = rng.normal(scale=0.04, size=count)
    phase[:count // 2] += np.pi / 2
    lengths = np.ones(count)
    lengths[np.arange(0, count, 51)] = 2.2
    frequency = rng.normal(scale=0.04, size=position.shape)
    medium = tuple(map(as_input, (position, frequency, phase, lengths)))
    axis = np.array([1.0, 0.0, 0.0])
    rotation, _ = np.linalg.qr(rng.normal(size=(channels, channels)))
    spectrum = np.resize([-0.9, -0.4, 0.3, 0.9], channels)
    dispersion = as_input((rotation * spectrum) @ rotation.T)
    channel_mix = as_input(rotation @ (0.95 * np.roll(np.eye(channels), 1, axis=0)) @ rotation.T)
    drive_mean = np.resize([1.0, 0.6, -0.5, 0.2], channels)
    drive = as_input((rng.normal(scale=0.05, size=(count, channels)) + drive_mean) @ rotation.T)
    base = float(as_input(0.04))

    for sigma, tol in ((2.2, 1e-3), (2.8, 1e-3), (3.2, 1e-3), (5.5, 2e-3), (6.0, 2e-3)):
        data = feedback_data(medium, axis, drive, channel_mix, dispersion, base, sigma=sigma)
        gain = float(as_input(0.94 * data[1] / data[3]))
        _, truth, opened, _, evaluations = solve_closed(
            medium, axis, drive, channel_mix, dispersion, base, gain, data, sigma=sigma,
        )
        once_stretch = feedback_stretch(opened, drive, base, gain, *data[:2])
        once = fixed_solution(medium, axis, drive, channel_mix, dispersion, once_stretch, sigma=sigma)
        response = np.linalg.norm(truth - drive)
        frozen_error = np.linalg.norm(truth - opened) / (response + 1e-12)
        once_error = np.linalg.norm(truth - once) / (response + 1e-12)
        assert frozen_error >= 4 * tol
        assert (once_error > tol) == (sigma <= 3.2)
        print(f'{seed:3d}  {sigma:4.1f}  {tol:.0e}  {frozen_error / tol:8.2f}  {once_error / tol:8.3f}  {evaluations:2d}')


if __name__ == '__main__':
    print('seed  base  closed   frozen/tol  once/tol  interaction/tol  oracle evals (before/after)  anchor evals')
    for seed in (123, 456, 789):
        check(seed)
    print('R7-like sample, N=256, C=24, c <= 0.95:')
    print('seed  sigma  tol     frozen/tol  once/tol  outer evals')
    for seed in (123, 456):
        check_r7_window(seed)
