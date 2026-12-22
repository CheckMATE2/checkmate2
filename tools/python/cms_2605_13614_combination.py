#!/usr/bin/env python3
"""Combine CheckMATE runs of cms_2605_13614 and compute limits with Combine.

The control-region yields of all given runs (e.g. the 13 TeV and the 13.6 TeV
run of the same model) are summed, filled into the signal histograms of the
CMS datacards and passed to Combine (AsymptoticLimits). Without --mH/--mA,
the mass points of cms_2605_13614.h on a 10 GeV grid in both masses are
processed, or all of them with --all.

For models other than the IDM, --best N selects the template (CMS pNN mass
point) automatically: all templates are ranked by the proxy significance
Z = sqrt(sum S^2/B) over the signal-region bins, the expected limits of the
N best ones are computed and the template with the lowest median expected
limit is evaluated. The choice uses expected limits only.

With --r-max auto (default), r_max is estimated per template from the proxy
and Combine is rerun with other values if it fails or a limit ends at r_max.
Limits that stay at r_max for all values get the status at_rmax.

The histograms in the datacards folder are never modified: for every mass
point they are copied to the output folder, updated there and removed after
Combine has run (unless --keep-histograms is given). With --histos, the
original and the updated signal histograms are compared in plots, separately
for the EE and MM channels and for 2016-2018 (summed) and 2022.
"""

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

from info import Info
from combine_control import combine_files, write_combined
from combine_wrapper import (
    mass_point_name,
    plot_histograms,
    proxy_significance,
    read_background,
    read_control_regions as read_template_yields,
    update_histograms,
)


ANALYSIS = "cms_2605_13614"
# Matches the control files of cms_2605_13614 and of its variants for other
# energies, e.g. hhh_cms_2605_13614_control.dat, hhh_cms_2605_13614_13p6_control.dat
CONTROL_FILE_GLOB = f"*_{ANALYSIS}*_control.dat"
COMBINED_CONTROL_FILE = f"{ANALYSIS}_combined_control.txt"
CARDS_FILE = "combined_cards.txt"
LIMITS_FILE = "limits.txt"
PLOTS_DIR = "plots"
# Without --all, only mass points with both masses on this grid are evaluated
DEFAULT_GRID_STEP = 10.0

MASS_LIST_RE = re.compile(
    r"^\s*std::vector<std::pair<float,\s*float>>\s+mHmA\s*=\s*\{(.*?)\};",
    re.DOTALL | re.MULTILINE,
)
MASS_PAIR_RE = re.compile(r"\{\s*([\d.]+)f?\s*,\s*([\d.]+)f?\s*\}")
LIMIT_RE = re.compile(
    r"^(?:Observed Limit|Expected\s+(?P<quantile>[\d.]+)%): r < (?P<value>\S+)",
    re.MULTILINE,
)
LIMIT_COLUMNS = ("obs", "exp2.5", "exp16", "exp50", "exp84", "exp97.5")
# Columns for which the most sensitive mass point (lowest limit on r) is
# reported at the top of the limits file
BEST_COLUMNS = (("obs", "observed"), ("exp50", "median expected"))
RANKING_FILE = "template_ranking.txt"
# With --r-max auto, the expected limit on r is estimated as R_PER_Z / Z from
# the proxy significance Z of the template, and Combine is tried with r_max =
# factor * estimate for these factors, in this order, until it converges with
# all limits clearly below r_max. Too large values of r_max make the fits
# unstable, too small ones cut the limits.
R_PER_Z = 3.0
AUTO_R_MAX_FACTORS = (5.0, 20.0, 2.0, 50.0)
AUTO_R_MAX_NO_SIGNAL = (10.0, 100.0, 1000.0)
AT_BOUND_FRACTION = 0.95


def read_mass_points(header):
    """Return the (mH, mA) pairs of the mHmA list in the analysis header."""
    text = Path(header).read_text(encoding="utf-8")
    match = MASS_LIST_RE.search(text)
    if not match:
        raise ValueError(f"{header}: mHmA mass list not found")
    points = []
    for m_h, m_a in MASS_PAIR_RE.findall(match.group(1)):
        point = (float(m_h), float(m_a))
        if point not in points:
            points.append(point)
    if not points:
        raise ValueError(f"{header}: mHmA mass list is empty")
    return points


def find_control_files(results_dir, runs):
    files = []
    for run in runs:
        analysis_dir = results_dir / run / "analysis"
        if not analysis_dir.is_dir():
            raise ValueError(f"Run folder not found: {analysis_dir}")
        run_files = sorted(analysis_dir.glob(CONTROL_FILE_GLOB))
        if not run_files:
            raise ValueError(
                f"No files matching {CONTROL_FILE_GLOB!r} found in {analysis_dir}"
            )
        files.extend(run_files)
    return files


def parse_limits(output):
    limits = {}
    for match in LIMIT_RE.finditer(output):
        quantile = match.group("quantile")
        key = f"exp{float(quantile):g}" if quantile else "obs"
        limits[key] = match.group("value")
    return limits


def run_combine(combine_executable, output_dir, m_h, m_a, r_max, blind=False):
    """Run AsymptoticLimits; with blind, only the expected limits are computed."""
    mass_point = mass_point_name(m_h, m_a) + ("_blind" if blind else "")
    command = [
        combine_executable,
        CARDS_FILE,
        "-M",
        "AsymptoticLimits",
        "--keyword-value",
        f"MA={m_a:.1f}",
        "--keyword-value",
        f"MH={m_h:.1f}",
        "--strictBounds",
        "--rMax",
        r_max,
        "-n",
        f"_{mass_point}",
    ]
    if blind:
        command += ["--run", "blind"]
    log_file = output_dir / "logs" / f"{mass_point}.log"
    log_file.parent.mkdir(exist_ok=True)
    print(f"Running Combine: {' '.join(command)}", flush=True)
    process = subprocess.run(
        command,
        cwd=output_dir,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        universal_newlines=True,
    )
    log_file.write_text(process.stdout, encoding="utf-8")
    if process.returncode != 0:
        raise RuntimeError(
            f"Combine failed with exit code {process.returncode}, see {log_file}"
        )
    limits = parse_limits(process.stdout)
    if not limits:
        raise RuntimeError(f"No limits found in the Combine output, see {log_file}")
    return limits


def r_max_values(r_max, z):
    """Return the values of r_max to try for a template with proxy Z."""
    if r_max != "auto":
        return [float(r_max)]
    if z is None or z <= 0:
        return list(AUTO_R_MAX_NO_SIGNAL)
    estimate = R_PER_Z / z
    return [max(factor * estimate, 1.0) for factor in AUTO_R_MAX_FACTORS]


def run_limits(combine_executable, output_dir, m_h, m_a, r_max_list, blind=False):
    """Run Combine until the limits converge clearly below r_max.

    Returns the limits and the status: "ok", or "at_rmax" if a limit stayed
    at r_max for all values tried (it is then only a lower bound).
    """
    at_bound = None
    error = None
    for r_max in r_max_list:
        try:
            limits = run_combine(
                combine_executable, output_dir, m_h, m_a, f"{r_max:.3g}", blind
            )
        except RuntimeError as exception:
            error = exception
            print(f"  Combine failed with r_max={r_max:.3g}: {exception}")
            continue
        if max(float(value) for value in limits.values()) < AT_BOUND_FRACTION * r_max:
            return limits, "ok"
        print(f"  A limit is at r_max={r_max:.3g}")
        at_bound = limits
    if at_bound is not None:
        return at_bound, "at_rmax"
    raise error


def rank_templates(mass_points, combined_control_file, histograms_dir):
    """Return [(Z, mass point)] sorted by the proxy significance, best first."""
    ranking = []
    for point in mass_points:
        mass_point = mass_point_name(*point)
        try:
            control_values = read_template_yields(combined_control_file, mass_point)
            background = read_background(
                histograms_dir / mass_point / "histograms.root"
            )
        except (OSError, ValueError) as error:
            print(f"Warning: {mass_point} not ranked: {error}")
            continue
        ranking.append((proxy_significance(control_values, background), point))
    ranking.sort(key=lambda item: -item[0])
    return ranking


def write_ranking(path, ranking):
    with path.open("w", encoding="utf-8") as ranking_file:
        ranking_file.write(
            "# Templates ranked by the proxy Z = sqrt(sum S^2/B) over the "
            "signal-region bins\n"
        )
        ranking_file.write("rank\tmH\tmA\tZ\n")
        for rank, (z, (m_h, m_a)) in enumerate(ranking, start=1):
            ranking_file.write(f"{rank}\t{m_h:g}\t{m_a:g}\t{z:.4g}\n")


def read_limits(path):
    """Return the rows of an existing limits file, keyed by (mH, mA)."""
    rows = {}
    if not path.is_file():
        return rows
    with path.open(encoding="utf-8") as limits_file:
        for line in limits_file:
            if line.startswith("#"):
                continue
            fields = line.split()
            if fields[:2] == ["mH", "mA"] or len(fields) != len(LIMIT_COLUMNS) + 3:
                continue
            limits = {
                column: value
                for column, value in zip(LIMIT_COLUMNS, fields[2:-1])
                if value != "-"
            }
            rows[(float(fields[0]), float(fields[1]))] = (limits, fields[-1])
    return rows


def find_best(rows, column):
    """Return the mass point with the lowest limit in column, or None."""
    best = None
    for point, (limits, status) in rows.items():
        if status != "ok" or column not in limits:
            continue
        try:
            value = float(limits[column])
        except ValueError:
            continue
        if best is None or value < best[1]:
            best = (point, value)
    return best


def best_summary(rows):
    """Return the lines describing the most sensitive mass points.

    If the best observed and the best median expected mass point coincide,
    it is reported only once.
    """
    best = {}
    for column, label in BEST_COLUMNS:
        result = find_best(rows, column)
        if result is not None:
            best.setdefault(result[0], []).append(label)
    lines = []
    for (m_h, m_a), labels in best.items():
        limits = rows[(m_h, m_a)][0]
        values = ", ".join(
            f"{column}={limits[column]}" for column, _ in BEST_COLUMNS
            if column in limits
        )
        lines.append(
            f"Best {' and '.join(labels)} sensitivity: "
            f"{mass_point_name(m_h, m_a)} ({values})"
        )
    return lines


def write_limits(path, rows, notes=()):
    with path.open("w", encoding="utf-8") as limits_file:
        for line in list(notes) + best_summary(rows):
            limits_file.write(f"# {line}\n")
        limits_file.write(
            "\t".join(("mH", "mA") + LIMIT_COLUMNS + ("status",)) + "\n"
        )
        for (m_h, m_a), (limits, status) in sorted(rows.items()):
            values = [limits.get(column, "-") for column in LIMIT_COLUMNS]
            limits_file.write(
                "\t".join([f"{m_h:g}", f"{m_a:g}"] + values + [status]) + "\n"
            )


def main():
    Info.fill_standard_paths_and_files()
    results_dir = Path(Info.paths["results"])
    default_datacards = Path(Info.paths["data"]) / ANALYSIS / "datacards"

    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument(
        "runs",
        nargs="+",
        metavar="run",
        help=f"names of the CheckMATE runs to combine (folders in {results_dir})",
    )
    parser.add_argument("--mH", type=float, help="Higgs mass of a single mass point")
    parser.add_argument(
        "--mA", type=float, help="pseudoscalar mass of a single mass point"
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help=(
            "evaluate all mass points of the analysis instead of those on a "
            f"{DEFAULT_GRID_STEP:g} GeV grid"
        ),
    )
    parser.add_argument(
        "--datacards",
        type=Path,
        default=default_datacards,
        help=f"Combine datacards folder (default: {default_datacards})",
    )
    parser.add_argument(
        "--output",
        type=Path,
        help=(
            "output folder "
            f"(default: {results_dir}/combined_<run1>_<run2>...)"
        ),
    )
    parser.add_argument(
        "--r-max",
        default="auto",
        help=(
            "maximum signal strength passed to Combine, or 'auto' (default): "
            "estimated for every template from the proxy significance, "
            "retried with other values if Combine fails or a limit ends at r_max"
        ),
    )
    parser.add_argument(
        "--best",
        type=int,
        metavar="N",
        help=(
            "select the template automatically: rank all templates by the proxy "
            "Z = sqrt(sum S^2/B), compute the expected limits of the N best ones "
            "and evaluate the one with the lowest median expected limit "
            f"(N = 1: use the best proxy template; ranking written to {RANKING_FILE})"
        ),
    )
    parser.add_argument(
        "--combine-executable",
        default="combine",
        help="Combine executable (default: combine)",
    )
    parser.add_argument(
        "--prepare-only",
        action="store_true",
        help="only prepare the histograms, do not run Combine",
    )
    parser.add_argument(
        "--keep-histograms",
        action="store_true",
        help="keep the updated histograms after running Combine",
    )
    parser.add_argument(
        "--histos",
        action="store_true",
        help=(
            "plot the original and the updated signal histograms of each mass "
            f"point (written to <output>/{PLOTS_DIR}/<mass point>)"
        ),
    )
    args = parser.parse_args()

    if (args.mH is None) != (args.mA is None):
        parser.error("--mH and --mA have to be given together")
    if args.all and args.mH is not None:
        parser.error("--all cannot be combined with --mH/--mA")
    if args.best is not None:
        if args.mH is not None:
            parser.error("--best cannot be combined with --mH/--mA")
        if args.best < 1:
            parser.error("--best needs N >= 1")
    if args.r_max != "auto":
        try:
            if float(args.r_max) <= 0:
                raise ValueError
        except ValueError:
            parser.error("--r-max must be 'auto' or a positive number")

    header = Info.files["analysis_header"].get(ANALYSIS)
    if header is None:
        parser.error(f"Analysis {ANALYSIS} is not known to CheckMATE")
    try:
        mass_points = read_mass_points(header)
        control_files = find_control_files(results_dir, args.runs)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    if args.mH is not None:
        requested = (args.mH, args.mA)
        if requested not in mass_points:
            parser.error(
                f"Mass point {mass_point_name(*requested)} is not defined in "
                f"{header}"
            )
        mass_points = [requested]
    elif not args.all and args.best is None:
        # With --best, all templates are ranked: the proxy is cheap
        mass_points = [
            (m_h, m_a) for m_h, m_a in mass_points
            if m_h % DEFAULT_GRID_STEP == 0 and m_a % DEFAULT_GRID_STEP == 0
        ]

    cards_dir = args.datacards / "input"
    cards = cards_dir / CARDS_FILE
    if not cards.is_file():
        parser.error(f"Combine datacard not found: {cards}")
    missing = [
        point for point in mass_points
        if not (
            cards_dir / "histograms" / mass_point_name(*point) / "histograms.root"
        ).is_file()
    ]
    if missing and args.mH is not None:
        parser.error(
            f"No histograms for {mass_point_name(*missing[0])} in "
            f"{cards_dir / 'histograms'}"
        )
    for point in missing:
        print(f"Warning: no histograms for {mass_point_name(*point)}, skipping it")
    mass_points = [point for point in mass_points if point not in missing]

    combine_executable = None
    if not args.prepare_only:
        combine_executable = shutil.which(args.combine_executable)
        if combine_executable is None:
            parser.error(f"Combine executable not found: {args.combine_executable}")

    output_dir = args.output or results_dir / ("combined_" + "_".join(args.runs))
    output_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(cards, output_dir / CARDS_FILE)

    print("Combining control regions of:")
    for path in control_files:
        print(f"  {path}")
    combined_control_file = output_dir / COMBINED_CONTROL_FILE
    try:
        write_combined(combined_control_file, combine_files(control_files))
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(f"Combined control regions written to {combined_control_file}")

    histograms_dir = cards_dir / "histograms"
    z_values = {}
    notes = []
    if args.best is not None or args.r_max == "auto":
        ranking = rank_templates(mass_points, combined_control_file, histograms_dir)
        z_values = {point: z for z, point in ranking}
        ranking_file = output_dir / RANKING_FILE
        write_ranking(ranking_file, ranking)
        print(f"Template ranking written to {ranking_file}")

    # Results of earlier runs into the same output folder are kept
    limits_file = output_dir / LIMITS_FILE
    rows = read_limits(limits_file)

    def evaluate(m_h, m_a, blind=False):
        """Fill the histograms of one template and run Combine on them."""
        mass_point = mass_point_name(m_h, m_a)
        histogram_file = output_dir / "histograms" / mass_point / "histograms.root"
        histogram_file.parent.mkdir(parents=True, exist_ok=True)
        limits = {}
        original_histogram_file = histograms_dir / mass_point / "histograms.root"
        try:
            shutil.copy2(original_histogram_file, histogram_file)
            update_histograms(m_h, m_a, combined_control_file, histogram_file)
            if args.histos and not blind:
                for plot in plot_histograms(
                    m_h,
                    m_a,
                    original_histogram_file,
                    histogram_file,
                    output_dir / PLOTS_DIR / mass_point,
                ):
                    print(f"Plot written to {plot}")
            if args.prepare_only:
                status = "prepared"
            else:
                limits, status = run_limits(
                    combine_executable,
                    output_dir,
                    m_h,
                    m_a,
                    r_max_values(args.r_max, z_values.get((m_h, m_a))),
                    blind,
                )
                if blind and status == "ok":
                    status = "expected_only"
                print(
                    f"  {status}: " + "  ".join(
                        f"{column}={limits.get(column, '-')}"
                        for column in LIMIT_COLUMNS
                    )
                )
                if status == "at_rmax":
                    print(
                        "  Warning: a limit stayed at r_max, it is only a "
                        "lower bound"
                    )
        except (OSError, ValueError, RuntimeError) as error:
            status = "failed"
            print(f"Error for {mass_point}: {error}")
        finally:
            # Also on Ctrl-C or unexpected errors, never leave a modified
            # histogram file behind
            if not args.prepare_only and not args.keep_histograms:
                shutil.rmtree(histogram_file.parent, ignore_errors=True)
        rows[(m_h, m_a)] = (limits, status)
        write_limits(limits_file, rows, notes)
        return limits, status

    fallbacks = []
    if args.best is not None:
        candidates = [point for z, point in ranking[:args.best] if z > 0]
        if not candidates:
            parser.error("No template with signal in the signal regions")
        selected = candidates[0]
        if len(candidates) > 1 and not args.prepare_only:
            print(
                f"\nExpected limits of the {len(candidates)} best templates "
                "by proxy significance:"
            )
            expected = {}
            for index, (m_h, m_a) in enumerate(candidates, start=1):
                print(
                    f"\n[{index}/{len(candidates)}] {mass_point_name(m_h, m_a)}"
                    f" (Z = {z_values[(m_h, m_a)]:.3g})",
                    flush=True,
                )
                limits, status = evaluate(m_h, m_a, blind=True)
                if status == "expected_only" and "exp50" in limits:
                    expected[(m_h, m_a)] = float(limits["exp50"])
            if expected:
                ranked = sorted(expected, key=expected.get)
                selected, fallbacks = ranked[0], ranked[1:]
            notes.append(
                f"Template {mass_point_name(*selected)} selected: lowest median "
                f"expected limit of the {len(candidates)} best templates by "
                f"proxy significance (see {RANKING_FILE})"
            )
        else:
            notes.append(
                f"Template {mass_point_name(*selected)} selected: best proxy "
                f"significance (see {RANKING_FILE})"
            )
        mass_points = [selected]

    failed = []
    for index, (m_h, m_a) in enumerate(mass_points, start=1):
        print(
            f"\n[{index}/{len(mass_points)}] {mass_point_name(m_h, m_a)}",
            flush=True,
        )
        limits, status = evaluate(m_h, m_a)
        # With --best, a failed observed fit (e.g. a nuisance parameter
        # leaving its range) falls back to the template with the next lowest
        # median expected limit
        while status == "failed" and fallbacks:
            failed_point = (m_h, m_a)
            m_h, m_a = fallbacks.pop(0)
            notes[-1] = (
                f"Template {mass_point_name(m_h, m_a)} selected: next lowest "
                f"median expected limit, the observed fit failed for "
                f"{mass_point_name(*failed_point)} (see {RANKING_FILE})"
            )
            print(f"\n{notes[-1]}", flush=True)
            limits, status = evaluate(m_h, m_a)
        if status in ("failed", "at_rmax"):
            failed.append((m_h, m_a))

    for line in best_summary(rows):
        print(line)
    print(f"\nResults written to {limits_file}")
    for line in notes:
        print(line)
    if failed:
        print(f"{len(failed)} of {len(mass_points)} mass points failed:")
        for point in failed:
            print(f"  {mass_point_name(*point)} ({rows[point][1]})")
        sys.exit(1)


if __name__ == "__main__":
    print("Run this script via bin/combine_cms_2605_13614.py", file=sys.stderr)
    sys.exit(1)
