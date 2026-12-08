"""Exercise global envelope deformation and its parameter expansion on small media."""

from math import factorial

import numpy as np

from check_online_updates import (
    BETA, TOL, as_input, full_kernels, incremental_kernels, kernel_entries, solve,
)


STRETCHES = (0.0, 0.32, 0.78, 0.19, 0.91, 0.46)
ORDER = 8


def check_full_rank_witness():
    pair_origins = np.arange(8) * 20.0
    positions = (pair_origins[:, None] + [0.0, 1.0]).reshape(-1, 1)
    count = len(positions)
    medium = (positions, np.zeros_like(positions), np.zeros(count), np.ones(count))
    axis = np.array([1.0])
    before_degrees, (before, _) = full_kernels(medium, axis=axis, stretch=0.0)
    after_degrees, (after, _) = full_kernels(medium, axis=axis, stretch=1.0)
    rescale = np.sqrt(before_degrees / after_degrees)
    correction = after - rescale[:, None] * before * rescale[None, :]
    assert np.linalg.matrix_rank(correction) == count
    return count


def check_series(medium, axis, stretch):
    position, _, _, length = medium
    nodes = np.arange(len(position))
    exact, _, _ = kernel_entries(medium, nodes, nodes, axis=axis, stretch=stretch)
    approximate, _, _ = kernel_entries(
        medium, nodes, nodes, axis=axis, stretch=stretch, order=ORDER,
    )
    projected = position @ axis
    directional_exponent = (projected[:, None] - projected[None, :]) ** 2
    directional_exponent /= length[:, None] ** 2 + length[None, :] ** 2
    argument = (1.0 - stretch) * directional_exponent
    assert np.all(approximate >= 0)
    np.testing.assert_allclose(approximate, approximate.T, rtol=0, atol=4e-16)
    rounding_slack = 8 * np.finfo(float).eps
    assert np.all(approximate <= exact + rounding_slack)
    remainder_bound = exact * argument ** (ORDER + 1) / factorial(ORDER + 1)
    assert np.all(exact - approximate <= remainder_bound + rounding_slack)


def check(seed):
    rng = np.random.default_rng(seed)
    count, dimensions, channels = 128, 3, 4
    medium = tuple(map(as_input, (
        rng.normal(size=(count, dimensions)),
        rng.normal(scale=0.45, size=(count, dimensions)),
        rng.uniform(-0.2, 0.2, count),
        rng.uniform(1.0, 2.5, count),
    )))
    axis = as_input(rng.normal(size=dimensions))
    axis /= np.linalg.norm(axis)
    dispersion = as_input(np.diag([-0.9, -0.4, 0.3, 0.9]))
    channel_mix = as_input(0.95 * np.roll(np.eye(channels), 1, axis=0))
    zeros_degrees, zeros_kernels = full_kernels(medium, axis=axis, stretch=0.0)
    plain_degrees, plain_kernels = full_kernels(medium)
    np.testing.assert_array_equal(zeros_degrees, plain_degrees)
    np.testing.assert_array_equal(zeros_kernels, plain_kernels)

    accepted = 0
    worst_stale, worst_series = 0.0, 0.0
    for query, (previous, stretch) in enumerate(zip(STRETCHES, STRETCHES[1:]), start=2):
        previous, stretch = map(float, as_input([previous, stretch]))
        if query in (3, 5):
            changed = np.array([15])
            after = tuple(field.copy() for field in medium)
            after[0][changed] = as_input(after[0][changed] + 1.25)
            after[3][changed] = as_input(after[3][changed] * 1.5)
            old_degrees, old_kernels = full_kernels(medium, axis=axis, stretch=stretch)
            incremented_degrees, incremented_kernels = incremental_kernels(
                medium, after, changed, old_degrees, old_kernels, axis=axis, stretch=stretch,
            )
            unchanged = np.setdiff1d(np.arange(count), changed)
            old_block = kernel_entries(after, unchanged, unchanged, axis=axis, stretch=previous)[0]
            new_block = kernel_entries(after, unchanged, unchanged, axis=axis, stretch=stretch)[0]
            assert np.count_nonzero(np.abs(old_block - new_block) > 1e-12) > 0.95 * old_block.size
            medium = after
        degrees, exact = full_kernels(medium, axis=axis, stretch=stretch)
        if query in (3, 5):
            np.testing.assert_allclose(degrees, incremented_degrees, rtol=0, atol=1e-12)
            np.testing.assert_allclose(exact, incremented_kernels, rtol=0, atol=1e-13)
        check_series(medium, axis, stretch)
        series_degrees, series = full_kernels(medium, axis=axis, stretch=stretch, order=ORDER)
        for normalizers, kernels in ((degrees, exact), (series_degrees, series)):
            eta = max((normalizers - BETA) / normalizers)
            np.testing.assert_allclose(kernels[1], -kernels[1].T, rtol=0, atol=1e-13)
            assert all(np.linalg.norm(kernel, ord=2) <= eta for kernel in kernels)

        drive = as_input(rng.normal(scale=0.05, size=(count, channels)) + [1.0, 0.6, -0.5, 0.2])
        truth = solve(exact, drive, channel_mix, dispersion)
        approx = solve(series, drive, channel_mix, dispersion)
        _, previous_kernels = full_kernels(medium, axis=axis, stretch=previous)
        stale = solve(previous_kernels, drive, channel_mix, dispersion)
        response = truth - drive
        response_norm = np.linalg.norm(response)
        error = approx - truth
        global_error = np.linalg.norm(error) / (response_norm + 1e-12)
        row_error = np.linalg.norm(error, axis=1) / (response_norm / np.sqrt(count) + 1e-12)
        assert response_norm / np.linalg.norm(truth) >= 0.2
        assert global_error <= TOL
        assert np.sort(row_error)[int(0.99 * (count - 1))] <= 3.5 * TOL
        assert max(row_error) <= 10.0 * TOL
        stale_error = np.linalg.norm(stale - truth) / (response_norm + 1e-12)
        accepted += stale_error >= 4 * TOL
        worst_stale = max(worst_stale, stale_error / TOL)
        worst_series = max(worst_series, global_error)
    assert accepted >= 3
    print(f'{seed:3d}   {accepted}/5   {worst_stale:9.2f}   {worst_series:.2e}')


if __name__ == '__main__':
    print(f'Full-rank normalized correction witness: rank {check_full_rank_witness()}')
    print('seed  gates  max stale/tol  max series relative error')
    for seed in (123, 456, 789):
        check(seed)
