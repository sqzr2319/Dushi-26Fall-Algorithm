"""Create the report's vector charts directly from the recorded CSV data."""

from __future__ import annotations

import csv
import math
from pathlib import Path

from reportlab.lib import colors
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas


HOMEWORK = Path(__file__).resolve().parents[2]
DATA = HOMEWORK / "experiments" / "data"
OUT = Path(__file__).resolve().parent
FONT_PATH = Path(r"C:\Windows\Fonts\msyh.ttc")
FONT = "MicrosoftYaHei"
if FONT_PATH.exists():
    pdfmetrics.registerFont(TTFont(FONT, str(FONT_PATH), subfontIndex=0))
else:
    FONT = "Helvetica"

WIDTH, HEIGHT = 510, 250
LEFT, RIGHT, BOTTOM, TOP = 62, 492, 44, 190
GRID = colors.HexColor("#d8dde3")
AXIS = colors.HexColor("#39424e")
PALETTE = {
    "naive": colors.HexColor("#3569a8"),
    "divide-conquer": colors.HexColor("#e08a35"),
    "strassen": colors.HexColor("#4c956c"),
    "dc": colors.HexColor("#3569a8"),
    "brute": colors.HexColor("#d55e5e"),
}


def rows_from(name: str) -> list[dict[str, str]]:
    with (DATA / name).open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream))


def text(c: Canvas, x: float, y: float, value: str, size: float = 8,
         *, color=AXIS, align: str = "left") -> None:
    c.setFont(FONT, size)
    c.setFillColor(color)
    if align == "center":
        c.drawCentredString(x, y, value)
    elif align == "right":
        c.drawRightString(x, y, value)
    else:
        c.drawString(x, y, value)


def number(value: float) -> str:
    if value >= 1000 or value < 0.1:
        return f"{value:.0e}" if value.is_integer() else f"{value:.1e}"
    return f"{value:.0f}" if value >= 10 else f"{value:.1f}"


def nice_ticks(low: float, high: float, count: int = 5) -> list[float]:
    span = high - low
    if span <= 0:
        return [low]
    raw = span / count
    magnitude = 10 ** math.floor(math.log10(raw))
    scaled = raw / magnitude
    step = magnitude * (1 if scaled <= 1 else 2 if scaled <= 2 else 5 if scaled <= 5 else 10)
    first = math.ceil(low / step) * step
    result = []
    value = first
    while value <= high * (1 + 1e-10):
        result.append(value)
        value += step
    return result


def log_ticks(low: float, high: float) -> list[float]:
    return [10.0 ** p for p in range(math.floor(math.log10(low)),
                                     math.ceil(math.log10(high)) + 1)
            if low <= 10.0 ** p <= high]


def map_axis(value: float, low: float, high: float, start: float, end: float,
             logarithmic: bool) -> float:
    if logarithmic:
        value, low, high = math.log10(value), math.log10(low), math.log10(high)
    return start + (value - low) * (end - start) / (high - low)


def plot(c: Canvas, title: str, xlabel: str, ylabel: str,
         data: list[tuple[float, float]], *, xlog: bool, ylog: bool):
    xs, ys = [p[0] for p in data], [p[1] for p in data]
    xlow, xhigh = min(xs), max(xs)
    ylow, yhigh = min(ys), max(ys)
    if xlog:
        xlow, xhigh = xlow / 1.15, xhigh * 1.15
        xticks = log_ticks(xlow, xhigh)
    else:
        margin = (xhigh - xlow) * .04
        xlow, xhigh = xlow - margin, xhigh + margin
        xticks = nice_ticks(xlow, xhigh)
    if ylog:
        ylow, yhigh = ylow / 1.7, yhigh * 1.7
        yticks = log_ticks(ylow, yhigh)
    else:
        margin = (yhigh - ylow) * .08
        ylow, yhigh = max(0, ylow - margin), yhigh + margin
        yticks = nice_ticks(ylow, yhigh)

    c.setFillColor(colors.white)
    c.rect(0, 0, WIDTH, HEIGHT, fill=1, stroke=0)
    text(c, WIDTH / 2, HEIGHT - 19, title, 11, align="center")
    for value in xticks:
        x = map_axis(value, xlow, xhigh, LEFT, RIGHT, xlog)
        c.setStrokeColor(GRID)
        c.setLineWidth(.45)
        c.line(x, BOTTOM, x, TOP)
        text(c, x, BOTTOM - 13, number(value), 7.2, align="center")
    for value in yticks:
        y = map_axis(value, ylow, yhigh, BOTTOM, TOP, ylog)
        c.setStrokeColor(GRID)
        c.setLineWidth(.45)
        c.line(LEFT, y, RIGHT, y)
        text(c, LEFT - 7, y - 2.5, number(value), 7.2, align="right")
    c.setStrokeColor(AXIS)
    c.setLineWidth(.8)
    c.line(LEFT, BOTTOM, RIGHT, BOTTOM)
    c.line(LEFT, BOTTOM, LEFT, TOP)
    text(c, (LEFT + RIGHT) / 2, 12, xlabel, 8, align="center")
    c.saveState()
    c.translate(14, (BOTTOM + TOP) / 2)
    c.rotate(90)
    text(c, 0, 0, ylabel, 8, align="center")
    c.restoreState()

    bounds = (xlow, xhigh, ylow, yhigh, xlog, ylog)
    return bounds


def point(x: float, y: float, bounds) -> tuple[float, float]:
    xlow, xhigh, ylow, yhigh, xlog, ylog = bounds
    return (map_axis(x, xlow, xhigh, LEFT, RIGHT, xlog),
            map_axis(y, ylow, yhigh, BOTTOM, TOP, ylog))


def series(c: Canvas, values: list[tuple[float, float]], bounds, color,
           *, dashed: bool = False) -> None:
    coords = [point(x, y, bounds) for x, y in values]
    c.setStrokeColor(color)
    c.setLineWidth(1.5 if not dashed else 1.1)
    c.setDash(3, 2) if dashed else c.setDash()
    if len(coords) > 1:
        path = c.beginPath()
        path.moveTo(*coords[0])
        for xy in coords[1:]:
            path.lineTo(*xy)
        c.drawPath(path, stroke=1, fill=0)
    c.setDash()
    if not dashed:
        c.setFillColor(color)
        for x, y in coords:
            c.circle(x, y, 2.4, fill=1, stroke=0)


def draw_legend(c: Canvas, entries: list[tuple[str, object, bool]]) -> None:
    widths = [pdfmetrics.stringWidth(label, FONT, 7.5) + 19 for label, _, _ in entries]
    x = (WIDTH - sum(widths) - 8 * (len(entries) - 1)) / 2
    y = HEIGHT - 39
    for (label, color, dashed), item_width in zip(entries, widths):
        c.setStrokeColor(color)
        c.setLineWidth(1.4)
        c.setDash(3, 2) if dashed else c.setDash()
        c.line(x, y + 2, x + 12, y + 2)
        c.setDash()
        if not dashed:
            c.setFillColor(color)
            c.circle(x + 6, y + 2, 2.1, fill=1, stroke=0)
        text(c, x + 16, y - 1, label, 7.5)
        x += item_width + 8


def finish(c: Canvas, path: Path) -> None:
    c.showPage()
    c.save()


def matrix_chart() -> None:
    rows = rows_from("matmul_main.csv")
    curves = [(key, label, [(float(row["n"]), float(row["seconds"]))
                            for row in rows if row["algo"] == key and int(row["n"]) >= 64])
              for key, label in [("naive", "朴素"), ("divide-conquer", "普通分治"),
                                 ("strassen", "Strassen")]]
    all_points = [p for _, _, values in curves for p in values]
    c = Canvas(str(OUT / "matrix_runtime.pdf"), pagesize=(WIDTH, HEIGHT))
    bounds = plot(c, "矩阵乘法运行时间", "矩阵阶数 n", "运行时间（秒，对数刻度）",
                  all_points, xlog=False, ylog=True)
    for key, _, values in curves:
        series(c, values, bounds, PALETTE[key])
    draw_legend(c, [(label, PALETTE[key], False) for key, label, _ in curves])
    finish(c, OUT / "matrix_runtime.pdf")


def closest_runtime_chart() -> None:
    rows = rows_from("cp_small.csv")
    curves = [(key, label, [(float(row["n"]), float(row["seconds"]) * 1000)
                            for row in rows if row["algo"] == key])
              for key, label in [("dc", "分治"), ("brute", "暴力")]]
    all_points = [p for _, _, values in curves for p in values]
    c = Canvas(str(OUT / "closestpair_runtime.pdf"), pagesize=(WIDTH, HEIGHT))
    bounds = plot(c, "最近点对算法运行时间", "点数 n（对数刻度）",
                  "运行时间（毫秒，对数刻度）", all_points, xlog=True, ylog=True)
    for key, _, values in curves:
        series(c, values, bounds, PALETTE[key])
    draw_legend(c, [(label, PALETTE[key], False) for key, label, _ in curves])
    finish(c, OUT / "closestpair_runtime.pdf")


def growth_chart() -> None:
    rows = rows_from("cp_small.csv")
    measured, theoretical = [], []
    n0 = min(int(row["n"]) for row in rows)
    for key, label, ref_label in [("dc", "分治实测", "n log n 参考"),
                                  ("brute", "暴力实测", "n² 参考")]:
        data = sorted((int(row["n"]), float(row["seconds"]))
                      for row in rows if row["algo"] == key)
        base_n, base_t = data[0]
        actual = [(n / base_n, t / base_t) for n, t in data]
        if key == "dc":
            ref = [(x, x * math.log(n0 * x) / math.log(n0)) for x, _ in actual]
        else:
            ref = [(x, x * x) for x, _ in actual]
        measured.append((key, label, actual))
        theoretical.append((key, ref_label, ref))
    all_points = [p for _, _, values in measured + theoretical for p in values]
    c = Canvas(str(OUT / "closestpair_growth.pdf"), pagesize=(WIDTH, HEIGHT))
    bounds = plot(c, "最近点对算法的增长趋势",
                  "点数相对增长 n/n₀（n₀=1000，对数刻度）",
                  "运行时间相对增长 T(n)/T(n₀)（对数刻度）",
                  all_points, xlog=True, ylog=True)
    for key, _, values in measured:
        series(c, values, bounds, PALETTE[key])
    for key, _, values in theoretical:
        series(c, values, bounds, PALETTE[key], dashed=True)
    draw_legend(c, [(label, PALETTE[key], False) for key, label, _ in measured] +
                [(label, PALETTE[key], True) for key, label, _ in theoretical])
    finish(c, OUT / "closestpair_growth.pdf")


if __name__ == "__main__":
    matrix_chart()
    closest_runtime_chart()
    growth_chart()
