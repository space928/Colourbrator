import csv
import numpy as np
from typing import Any
from numpy.typing import NDArray

MIN_WAVELENGTH = 350
MAX_WAVELENGTH = 900

CHANNEL_ORDER = [
    "xl",
    "y",
    "z",
    "f1",
    "f2",
    "f3",
    "f4",
    "f5",
    "f6",
    "f7",
    "f8",
    "nir",
    "vis",
    "fd",
]

# The centre wavelength and full width half maximum (fwhm) of each band
APPROX_BANDS_NM = {
    "xl": (600.0, 80.0),
    "y": (555.0, 100.0),
    "z": (450.0, 55.0),
    "f1": (405.0, 30.0),
    "f2": (425.0, 22.0),
    "f3": (475.0, 30.0),
    "f4": (515.0, 40.0),
    "f5": (550.0, 35.0),
    "f6": (640.0, 50.0),
    "f7": (690.0, 55.0),
    "f8": (745.0, 60.0),
    "nir": (850.0, 54.0),
    "vis": (700.0, 450.0),
    "fd": (700.0, 450.0),
}


def planck_distribution(wavelengths_nm: np.ndarray, temp_k: float) -> np.ndarray:
    """Relative Planckian spectral radiance per unit wavelength, normalized to peak = 1."""
    wl_m = wavelengths_nm * 1e-9
    c2 = 1.438776877e-2  # m * K
    exponent = np.clip(c2 / (wl_m * temp_k), 0.0, 700.0)
    radiance = (1.0 / (wl_m**5)) / (np.exp(exponent) - 1.0)
    return radiance / np.max(radiance)


def gaussian_band(
    wavelengths_nm: np.ndarray, center_nm: float, fwhm_nm: float
) -> np.ndarray:
    sigma = fwhm_nm / (2.0 * np.sqrt(2.0 * np.log(2.0)))
    return np.exp(-0.5 * ((wavelengths_nm - center_nm) / sigma) ** 2)


def patch_holes(arr):
    padded = np.pad(arr, pad_width=((0, 0), (1, 1)), mode="constant", constant_values=0)
    left = padded[:, :-2]
    right = padded[:, 2:]

    # Sum and count only non-zero horizontal neighbors
    neighbor_sum = padded[:, :-2] + padded[:, 2:]
    valid_count = (left != 0).astype(int) + (right != 0).astype(int)

    mask = (arr <= 1e-7) & (valid_count > 0)
    arr[mask] = neighbor_sum[mask] / valid_count[mask]
    return arr


def load_lee_gels(
    fpath: str, wavelengths: np.ndarray
) -> dict[int, NDArray[np.float32]]:
    with open(fpath, newline="") as f:
        header, *rows = csv.reader(f)
    wl_src = np.array([float(r[0]) for r in rows])
    cols_import = np.zeros((len(rows), len(rows[0])), dtype=np.float32)
    for i, row in enumerate(rows):
        try:
            cols_import[i] = [float(c) * 0.01 for c in row]
        except:
            print(f"Error parsing transmission for {i}")
    cols_import = cols_import.swapaxes(0, 1)
    # Patch holes
    cols_import = patch_holes(cols_import)

    gels = {}
    for ind, col in enumerate(header[1:]):
        col_no = int(col.split(" ")[0])
        col = cols_import[ind]

        gels[col_no] = np.interp(wavelengths, wl_src, col)

    return gels


def compute_expected_response(band: str, temp_k: float) -> float:
    band_nm, band_fwhm = APPROX_BANDS_NM[band]
    wavelengths = np.arange(MIN_WAVELENGTH, MAX_WAVELENGTH, 1, dtype=np.float32)
    sensitivity = gaussian_band(wavelengths, band_nm, band_fwhm)
    blackbody_spectra = planck_distribution(wavelengths, temp_k)
    return float(np.trapezoid(sensitivity * blackbody_spectra, wavelengths)) / float(
        np.trapezoid(blackbody_spectra, wavelengths)
    )
    # return np.sum(sensitivity * blackbody_spectra) / np.sum(blackbody_spectra)


def print_response(temp_k: float):
    print(f"//Channel response for {temp_k}K: {', '.join(CHANNEL_ORDER)}")
    response = [
        f"{compute_expected_response(band, temp_k):5f}" for band in CHANNEL_ORDER
    ]
    print(f"const AS7343_14CH_Data target_{temp_k}k = {{{', '.join(response)}}};")


def compute_ir_ratios_5ch(ir_meas_5ch: np.ndarray, dark_5ch: np.ndarray):
    """
    Compute each channel's signal relative to `nir` (index 3) from an IR/ND test.
    Input order for both vectors: [fx, fy, fz, nir, vis].
    """
    diff = ir_meas_5ch - dark_5ch
    nir_signal = diff[3]
    assert nir_signal > 0, "NIR signal in IR test must be positive"
    ratios = diff / nir_signal
    ratios[3] = 0.0  # don't subtract NIR from itself
    return ratios


def ir_correction_matrix_5x5(ir_ratios_5ch: np.ndarray):
    """
    Build 5x5 matrix P5 so `v_corr = v @ P5.T` subtracts `r_c * v_nir`
    from [fx, fy, fz, vis] (indices 0, 1, 2, 4) while keeping `nir` (index 3).
    """
    r = ir_ratios_5ch
    assert r.shape == (5,)
    P5 = np.eye(5, dtype=float)
    for idx in (0, 1, 2, 4):
        P5[idx, 3] = -r[idx]
    return P5


def fit_3x5_xyz_matrix(
    filter_codes,
    measurements_5ch,
    ir_ratios_5ch=None,
    ir_scale=1.0,
    temp_k=2530.0,
    ridge_lambda=0.1,
    response_csv="response.csv",
    lee_csv="LEE_Transmission.csv",
):
    """
    Fit a (3, 5) matrix K such that `xyz_pred = raw_or_basic_5ch @ K.T`
    includes empirical IR leakage subtraction via `ir_ratios_5ch`.

    Parameters
    ----------
    filter_codes : sequence of int
        LEE filter numbers matching each row of `measurements_5ch`.
    measurements_5ch : array-like, shape (N, 5)
        Dark-subtracted, gain/integration-normalized readings in order:
        [fx, fy, fz, nir, vis].
    ir_ratios_5ch : array-like of length 5, optional
        Ratio of IR leakage in each channel to `nir` (from your IR/ND test).
        If None, no IR subtraction is applied.
    ir_scale : float
        Multiplier on `ir_ratios_5ch` (e.g. 1.0 for full ratio, 0.5 to halve it).
    temp_k : float
        Assumed halogen blackbody temperature in Kelvin.
    ridge_lambda : float
        Penalty on deviation from prior `W0` in IR-corrected coordinates.
    """
    resp = np.loadtxt(response_csv, delimiter=",", skiprows=1)
    wavelengths = resp[:, 0]
    cmfs = resp[:, 1:4]

    gels = load_lee_gels(lee_csv, wavelengths)
    spd = planck_distribution(wavelengths, temp_k)

    transmissions = np.array([gels[c] for c in filter_codes], dtype=float)
    target_xyz = (transmissions * spd[:, None].T) @ cmfs  # shape (N, 3)

    V = np.asarray(measurements_5ch, dtype=float)
    assert V.ndim == 2 and V.shape[1] == 5 and V.shape[0] == target_xyz.shape[0]

    # Build 5x5 IR correction P5 (identity if no IR ratios supplied)
    if ir_ratios_5ch is not None:
        P5 = ir_correction_matrix_5x5(ir_scale * np.asarray(ir_ratios_5ch, dtype=float))
    else:
        P5 = np.eye(5, dtype=float)

    # Subtract empirical IR leak before fitting: V_corr = V @ P5.T
    V_corr = V @ P5.T

    # Prior W0 (shape 5x3) in original V coordinates: V @ W0 ~= [fx, fy, fz]
    W0 = np.zeros((5, 3), dtype=float)
    W0[:3, :3] = np.eye(3)

    # Express the same prior in IR-corrected coordinates: V_corr @ W0_corr == V @ W0
    # Since V @ W0 == V_corr @ inv(P5).T @ W0, we have W0_corr = inv(P5).T @ W0.
    W0_corr = np.linalg.solve(P5.T, W0)

    # Ridge regression in IR-corrected coordinates
    lhs = V_corr.T @ V_corr + ridge_lambda * np.eye(5)
    rhs = V_corr.T @ target_xyz + ridge_lambda * W0_corr
    W_corr = np.linalg.solve(lhs, rhs)  # shape (5, 3), so xyz ~= V_corr @ W_corr

    # Fold P5 back into K (shape 3, 5) so `xyz ~= V @ K.T` in one matrix multiply
    K = (P5.T @ W_corr).T
    return K


lee_gels = load_lee_gels("tools/LEE_Transmission.csv", np.arange(400, 700, 10))

# print_response(2700)
# print_response(2800)
# print_response(3200)
# print_response(6500)

# print(lee_gels[106])
import matplotlib.pyplot as plt
plt.plot(lee_gels[106])
plt.show()
