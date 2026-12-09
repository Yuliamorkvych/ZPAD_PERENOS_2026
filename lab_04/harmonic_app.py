"""
Лабораторна робота №4. Інтерактивна візуалізація гармоніки з шумом та її фільтрація.

y(t) = A * sin(2*pi*f*t + phi) + noise,   noise ~ N(noise_mean, noise_covariance)

Керування — див. README.md або підказку у вікні програми.
"""
import argparse

import numpy as np
import matplotlib.pyplot as plt
from matplotlib.widgets import Slider, Button, CheckButtons
from scipy import signal

# ---------------------------------------------------------------- початкові параметри
T = np.linspace(0, 10, 2000)                  # час, с
FS = 1 / (T[1] - T[0])                        # частота дискретизації, Гц

INIT = {
    "amplitude": 1.0,
    "frequency": 0.5,        # Гц
    "phase": 0.0,            # рад
    "noise_mean": 0.0,
    "noise_covariance": 0.1, # дисперсія шуму
    "cutoff": 1.5,           # частота зрізу фільтра, Гц
    "order": 4,              # порядок фільтра
}

rng = np.random.default_rng()
_base_noise = rng.standard_normal(T.size)      # «сирий» шум N(0, 1) — генерується один раз


def make_noise(noise_mean, noise_covariance):
    """Шум з заданими середнім і дисперсією. Використовує збережений базовий шум,
    тому при зміні параметрів гармоніки шум не перегенеровується."""
    return noise_mean + np.sqrt(noise_covariance) * _base_noise


def regenerate_noise():
    global _base_noise
    _base_noise = rng.standard_normal(T.size)


def harmonic(amplitude, frequency, phase):
    return amplitude * np.sin(2 * np.pi * frequency * T + phase)


def harmonic_with_noise(amplitude, frequency, phase, noise_mean, noise_covariance, show_noise=True):
    """Гармоніка з (необов'язковим) накладеним шумом."""
    clean = harmonic(amplitude, frequency, phase)
    if not show_noise:
        return clean
    return clean + make_noise(noise_mean, noise_covariance)


def lowpass_filter(y, cutoff, order):
    """Фільтр Баттерворта нижніх частот (scipy.signal.iirfilter) з нульовим фазовим зсувом (filtfilt)."""
    b, a = signal.iirfilter(int(order), cutoff, btype="lowpass", ftype="butter", fs=FS)
    return signal.filtfilt(b, a, y)


# ---------------------------------------------------------------- інтерфейс
def build_app():
    fig = plt.figure(figsize=(13, 8))
    fig.canvas.manager.set_window_title("Лабораторна №4 — гармоніка з шумом")
    ax_sig = fig.add_axes([0.07, 0.62, 0.62, 0.33])
    ax_flt = fig.add_axes([0.07, 0.22, 0.62, 0.33], sharex=ax_sig)

    y_clean = harmonic(INIT["amplitude"], INIT["frequency"], INIT["phase"])
    y_noisy = harmonic_with_noise(**{k: INIT[k] for k in
                                     ("amplitude", "frequency", "phase", "noise_mean", "noise_covariance")})
    line_noisy, = ax_sig.plot(T, y_noisy, color="tab:orange", lw=1, label="гармоніка з шумом")
    line_clean, = ax_sig.plot(T, y_clean, color="tab:blue", lw=2, label="чиста гармоніка")
    ax_sig.set(title="Вихідний сигнал", ylabel="y(t)")
    ax_sig.legend(loc="upper right")

    line_ref, = ax_flt.plot(T, y_clean, color="tab:blue", lw=2, ls="--", label="чиста гармоніка")
    line_flt, = ax_flt.plot(T, lowpass_filter(y_noisy, INIT["cutoff"], INIT["order"]),
                            color="tab:green", lw=2, label="відфільтрований сигнал")
    ax_flt.set(title="Після фільтрації (Butterworth low-pass)", xlabel="t, с", ylabel="y(t)")
    ax_flt.legend(loc="upper right")
    err_text = ax_flt.text(0.01, 0.04, "", transform=ax_flt.transAxes, fontsize=9,
                           bbox=dict(facecolor="white", alpha=0.8))

    # --- слайдери
    def slider(y, label, vmin, vmax, key, step=None, color="tab:blue"):
        ax = fig.add_axes([0.78, y, 0.17, 0.03])
        return Slider(ax, label, vmin, vmax, valinit=INIT[key], valstep=step, color=color)

    fig.text(0.74, 0.95, "Гармоніка", weight="bold")
    s_amp = slider(0.90, "Амплітуда", 0.1, 5.0, "amplitude")
    s_freq = slider(0.85, "Частота, Гц", 0.1, 3.0, "frequency")
    s_phase = slider(0.80, "Фаза, рад", 0.0, 2 * np.pi, "phase")
    fig.text(0.74, 0.74, "Шум", weight="bold")
    s_nmean = slider(0.69, "Середнє", -1.0, 1.0, "noise_mean", color="tab:orange")
    s_ncov = slider(0.64, "Дисперсія", 0.0, 1.0, "noise_covariance", color="tab:orange")
    fig.text(0.74, 0.58, "Фільтр", weight="bold")
    s_cut = slider(0.53, "Зріз, Гц", 0.1, 10.0, "cutoff", color="tab:green")
    s_ord = slider(0.48, "Порядок", 1, 8, "order", step=1, color="tab:green")

    ax_chk = fig.add_axes([0.74, 0.37, 0.21, 0.07])
    chk = CheckButtons(ax_chk, ["Показати шум"], [True])
    ax_regen = fig.add_axes([0.74, 0.30, 0.21, 0.05])
    btn_regen = Button(ax_regen, "Новий шум")
    ax_reset = fig.add_axes([0.74, 0.23, 0.21, 0.05])
    btn_reset = Button(ax_reset, "Reset", color="lightcoral", hovercolor="salmon")

    fig.text(0.07, 0.03,
             "Керування: слайдери змінюють параметри гармоніки, шуму та фільтра; «Показати шум» вмикає/вимикає шум; "
             "«Новий шум» генерує нову реалізацію шуму; «Reset» повертає початкові значення.",
             fontsize=9, wrap=True)

    def update(_=None):
        show = chk.get_status()[0]
        clean = harmonic(s_amp.val, s_freq.val, s_phase.val)
        noisy = harmonic_with_noise(s_amp.val, s_freq.val, s_phase.val, s_nmean.val, s_ncov.val, show)
        filtered = lowpass_filter(noisy, s_cut.val, s_ord.val)
        line_clean.set_ydata(clean)
        line_noisy.set_ydata(noisy)
        line_noisy.set_visible(show)
        line_ref.set_ydata(clean)
        line_flt.set_ydata(filtered)
        rmse = np.sqrt(np.mean((filtered - clean) ** 2))
        err_text.set_text(f"RMSE (фільтр vs чиста) = {rmse:.3f}")
        lim = max(np.abs(noisy).max(), np.abs(clean).max()) * 1.1
        ax_sig.set_ylim(-lim, lim)
        ax_flt.set_ylim(-lim, lim)
        fig.canvas.draw_idle()

    def on_regen(_):
        regenerate_noise()
        update()

    def on_reset(_):
        for s in (s_amp, s_freq, s_phase, s_nmean, s_ncov, s_cut, s_ord):
            s.reset()
        if not chk.get_status()[0]:
            chk.set_active(0)
        update()

    for s in (s_amp, s_freq, s_phase, s_nmean, s_ncov, s_cut, s_ord):
        s.on_changed(update)
    chk.on_clicked(update)
    btn_regen.on_clicked(on_regen)
    btn_reset.on_clicked(on_reset)
    update()

    widgets = dict(s_amp=s_amp, s_freq=s_freq, s_phase=s_phase, s_nmean=s_nmean, s_ncov=s_ncov,
                   s_cut=s_cut, s_ord=s_ord, chk=chk, btn_regen=btn_regen, btn_reset=btn_reset,
                   update=update, on_reset=on_reset)
    return fig, widgets


def main():
    parser = argparse.ArgumentParser(description="Інтерактивна гармоніка з шумом")
    parser.add_argument("--screenshot", help="зберегти скріншот у файл замість відкриття вікна")
    args = parser.parse_args()
    fig, _ = build_app()
    if args.screenshot:
        fig.savefig(args.screenshot, dpi=100)
    else:
        plt.show()


if __name__ == "__main__":
    main()
