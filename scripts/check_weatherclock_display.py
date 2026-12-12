import os
import re
from pathlib import Path

source_path = Path("app/app.c")
report_path = Path("weatherclock-static-check.md")
text = source_path.read_text(encoding="utf-8-sig")

function = re.search(
    r"^static\s+void\s+inner_update\s*\(\s*void\s*\)\s*\{.*?^\}",
    text,
    re.MULTILINE | re.DOTALL,
)

results = []
passed = function is not None

if function is None:
    results.append("- 失败：在 `app/app.c` 中找不到 `inner_update()`。")
else:
    for name, expected in (
        ("main_page_redraw_inner_temperature", "temperature"),
        ("main_page_redraw_inner_humidity", "humidity"),
    ):
        calls = list(re.finditer(
            rf"^[ \t]*{name}[ \t]*\([ \t]*(\w+)[ \t]*\)[ \t]*;",
            function.group(),
            re.MULTILINE,
        ))
        if len(calls) != 1:
            results.append(f"- 失败：`{name}()` 应有且仅有一个简单变量调用。")
            passed = False
            continue

        call = calls[0]
        actual = call.group(1)
        line = text.count("\n", 0, function.start() + call.start()) + 1
        correct = actual == expected
        passed = passed and correct
        status = "通过" if correct else "失败"
        results.append(
            f"- {status}：`{source_path.as_posix()}:{line}` "
            f"`{name}({actual})`，期望实参为 `{expected}`。"
        )

overall_status = "通过" if passed else "失败"
lines = [
    "# WeatherClock 室内温湿度传参检查",
    "",
    "## 摘要",
    "",
    f"室内温湿度显示传参静态检查结果为**{overall_status}**。",
    "",
    "## 测试",
    "",
    *results,
    "",
    "待上板验证：AHT20 实际读数、屏幕显示和刷新行为。",
]
report = "\n".join(lines) + "\n"
report_path.write_text(report, encoding="utf-8")
summary_path = os.environ.get("GITHUB_STEP_SUMMARY")
if summary_path:
    with Path(summary_path).open("a", encoding="utf-8") as summary:
        summary.write(report)
print(report)
raise SystemExit(0 if passed else 1)
