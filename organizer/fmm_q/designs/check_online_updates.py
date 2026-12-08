"""Check the online kernel identity on small, public synthetic media."""

import numpy as np


BETA = 0.4
SIGMA = 3.0
TAU = 2.0
GAMMA = 0.85
TOL = 2e-3


def as_input(values):
    return np.asarray(values, dtype=np.float32).astype(np.float64)


def kernel_entries(medium, rows, columns, *, axis=None, stretch=0.0, order=None):
    position, frequency, phase, length = medium
    delta = position[columns][None, :, :] - position[rows][:, None, :]
    phase_delta = phase[rows, None] - phase[None, columns]
    frequency_mean = (frequency[rows, None, :] + frequency[None, columns, :]) / 2
    scale = length[rows, None] ** 2 + length[None, columns] ** 2
    exponent = np.sum(delta**2, axis=2) / scale
    if axis is None:
        envelope = np.exp(-exponent)
    else:
        directional_exponent = (delta @ axis) ** 2 / scale
        if order is None:
            envelope = np.exp(-exponent - stretch * directional_exponent)
        else:
            argument = (1.0 - stretch) * directional_exponent
            term = np.ones_like(argument)
            polynomial = term.copy()
            for degree in range(1, order + 1):
                term = term * argument / degree
                polynomial += term
            envelope = np.exp(-exponent - directional_exponent) * polynomial
    envelope[rows[:, None] == columns[None, :]] = 0
    coherent = envelope * np.cos(np.sum(frequency[rows, None, :] * delta, axis=2) + phase_delta)
    dispersive = envelope * np.sin(np.sum(frequency_mean * delta, axis=2) + phase_delta)
    return envelope, coherent, dispersive


def full_kernels(medium, *, axis=None, stretch=0.0, order=None):
    nodes = np.arange(len(medium[0]))
    envelope, coherent, dispersive = kernel_entries(
        medium, nodes, nodes, axis=axis, stretch=stretch, order=order,
    )
    degree = BETA + envelope.sum(axis=1)
    normalizer = 1 / np.sqrt(degree[:, None] * degree[None, :])
    return degree, (coherent * normalizer, dispersive * normalizer)


def incremental_kernels(before, after, changed, degree, kernels, *, axis=None, stretch=0.0):
    nodes = np.arange(len(degree))
    unchanged = np.setdiff1d(nodes, changed)
    old_rows = kernel_entries(before, changed, nodes, axis=axis, stretch=stretch)
    new_rows = kernel_entries(after, changed, nodes, axis=axis, stretch=stretch)
    old_columns = kernel_entries(before, unchanged, changed, axis=axis, stretch=stretch)
    new_columns = kernel_entries(after, unchanged, changed, axis=axis, stretch=stretch)
    new_degree = degree.copy()
    new_degree[unchanged] += (new_rows[0] - old_rows[0])[:, unchanged].sum(axis=0)
    new_degree[changed] = BETA + new_rows[0].sum(axis=1)
    rescale = np.sqrt(degree / new_degree)
    changed_scale = 1 / np.sqrt(new_degree[changed, None] * new_degree[None, :])
    result = []
    for index, kernel in enumerate(kernels, start=1):
        updated = rescale[:, None] * kernel * rescale[None, :]
        updated[changed, :] += (new_rows[index] - old_rows[index]) * changed_scale
        column_scale = 1 / np.sqrt(new_degree[unchanged, None] * new_degree[None, changed])
        updated[np.ix_(unchanged, changed)] += (new_columns[index] - old_columns[index]) * column_scale
        result.append(updated)
    return new_degree, tuple(result)


def solve(kernels, drive, channel_mix, dispersion, *, sigma=SIGMA, tau=TAU, residual_tol=1e-12):
    coherent, dispersive = kernels
    n, channels = drive.shape
    gate = 0.25 + 0.75 * (np.sum(drive**2, axis=1) / (channels + np.sum(drive**2, axis=1)))
    eigenvalues, axes = np.linalg.eigh(dispersion)
    # Dense inverse for this small check. The judge design uses matrix-free solvers.
    shifted = np.eye(n) + sigma * eigenvalues[:, None, None] * dispersive
    inverse = np.linalg.inv(shifted)

    def source(solution):
        return drive + GAMMA * gate[:, None] * tau * np.tanh(coherent @ solution @ channel_mix.T / tau)

    solution = drive
    for _ in range(500):
        rhs = source(solution)
        solution = np.einsum('cij,jc->ic', inverse, rhs @ axes) @ axes.T
        response = np.linalg.norm(solution - drive)
        residual = solution + sigma * dispersive @ solution @ dispersion - source(solution)
        if np.linalg.norm(residual) <= residual_tol * response:
            return solution
    raise RuntimeError('Small reference solve did not reach its residual target')


def check(seed):
    rng = np.random.default_rng(seed)
    n, dimensions, channels = 256, 3, 4
    medium = tuple(map(as_input, (
        rng.normal(size=(n, dimensions)),
        rng.normal(scale=0.35, size=(n, dimensions)),
        rng.uniform(-0.12, 0.12, n),
        rng.uniform(1.0, 2.5, n),
    )))
    axes, _ = np.linalg.qr(rng.normal(size=(channels, channels)))
    dispersion = as_input((axes * [-0.9, -0.4, 0.3, 0.9]) @ axes.T)
    channel_mix = as_input(0.95 * np.roll(np.eye(channels), 1, axis=0))
    drive = as_input(rng.normal(scale=0.05, size=(n, channels)) + np.array([1.0, 0.6, -0.5, 0.2]))
    degree, kernels = full_kernels(medium)
    incremental_degree, incremental = degree, kernels
    for episode, ids in enumerate(([15], [15, 88], [88]), start=1):
        changed = np.array(ids)
        after = tuple(field.copy() for field in medium)
        if episode == 1:
            after[0][changed] = as_input(after[0][changed] + 1.8)
            after[1][changed] = as_input(after[1][changed] + 0.5)
        elif episode == 2:
            after[2][changed] = as_input(after[2][changed] + 2.4)
        else:
            after[3][changed] = as_input(after[3][changed] * 4)
        incremental_degree, incremental = incremental_kernels(
            medium, after, changed, incremental_degree, incremental,
        )
        next_degree, rebuilt = full_kernels(after)
        np.testing.assert_allclose(incremental_degree, next_degree, rtol=0, atol=1e-12)
        np.testing.assert_allclose(incremental, rebuilt, rtol=0, atol=1e-13)
        np.testing.assert_allclose(incremental[1], -incremental[1].T, rtol=0, atol=1e-13)
        eta = np.max((next_degree - BETA) / next_degree)
        assert all(np.linalg.norm(kernel, ord=2) <= eta for kernel in incremental)
        if episode == 2:
            np.testing.assert_array_equal(next_degree, degree)
        else:
            unchanged = np.setdiff1d(np.arange(n), changed)
            assert np.any(np.abs(next_degree[unchanged] - degree[unchanged]) > 1e-4)
        expected = solve(rebuilt, drive, channel_mix, dispersion)
        incremental_solution = solve(incremental, drive, channel_mix, dispersion)
        stale = solve(kernels, drive, channel_mix, dispersion)
        response = np.linalg.norm(expected - drive)
        stale_error = np.linalg.norm(stale - expected) / response
        incremental_error = np.linalg.norm(incremental_solution - expected) / response
        assert response / np.linalg.norm(expected) >= 0.2
        assert stale_error >= 4 * TOL
        assert incremental_error <= 1e-11
        print(f'{seed:2d}  {episode}    {stale_error / TOL:9.2f}    {incremental_error:.2e}')
        medium, degree, kernels = after, next_degree, rebuilt


if __name__ == '__main__':
    print('seed  patch  stale/tol  incremental relative error')
    for seed in (123, 456, 789):
        check(seed)
