"""Review the net changes in a Git push and write a Markdown report."""

import argparse
import json
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


C_EXTENSIONS = {".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx"}
GIT_SHA = re.compile(r"[0-9a-f]{40}|[0-9a-f]{64}")
HUNK = re.compile(rb"^@@ .* \+(\d+)(?:,\d+)? @@")
INDOOR_CALL = re.compile(
    rb"^[ \t]*main_page_redraw_inner_(temperature|humidity)"
    rb"[ \t]*\([ \t]*(temperature|humidity)[ \t]*\)[ \t]*;",
    re.MULTILINE,
)


def git(*args, input_bytes=None):
    result = subprocess.run(
        ["git", *args], input=input_bytes, capture_output=True, check=True
    )
    return result.stdout


def commit_exists(sha):
    return subprocess.run(
        ["git", "cat-file", "-e", f"{sha}^{{commit}}"], capture_output=True
    ).returncode == 0


def push_range(event):
    head = event["after"]
    before = event["before"]
    if not GIT_SHA.fullmatch(head) or not GIT_SHA.fullmatch(before):
        raise ValueError("推送事件缺少有效的提交 SHA。")
    if before.strip("0"):
        if not commit_exists(before):
            # Full checkout can miss the old tip after a force push.
            git("fetch", "--no-tags", "origin", before)
        return before, head

    pushed = {item["id"] for item in event["commits"]}
    if len(pushed) >= 2048:
        raise ValueError("新分支的推送列表达到 GitHub 事件上限，无法确定完整审查范围。")
    history = git("rev-list", "--first-parent", f"--max-count={len(pushed) + 1}", head)
    for commit in history.decode("ascii").splitlines():
        if commit not in pushed:
            return commit, head
    empty_tree = git("hash-object", "-t", "tree", "--stdin", input_bytes=b"")
    return empty_tree.decode("ascii").strip(), head


def changed_files(base, head):
    records = iter(git("diff", "--raw", "--no-abbrev", "-M", "-z", base, head).split(b"\0"))
    for record in records:
        if not record:
            break
        old_mode, new_mode, old_blob, new_blob, status = record.decode("ascii").split()
        old_path = os.fsdecode(next(records))
        path = os.fsdecode(next(records)) if status[0] in "RC" else old_path
        yield status[0], path, old_mode[1:], new_mode, old_blob, new_blob


def added_lines(old_mode, old_blob, new_blob, content):
    if b"\0" in content:
        return {}
    if not old_mode.startswith("100"):
        return dict(enumerate(content.removesuffix(b"\n").split(b"\n"), 1)) if content else {}
    if old_blob == new_blob:
        return {}

    patch = git(
        "diff", "--text", "--no-color", "--no-ext-diff", "--no-textconv",
        "--no-indent-heuristic", "--unified=0", old_blob, new_blob, "--",
    )
    lines = {}
    number = None
    for line in patch.split(b"\n"):
        hunk = HUNK.match(line)
        if hunk:
            number = int(hunk[1])
        elif number is not None and line.startswith(b"+"):
            lines[number] = line[1:]
            number += 1
    return lines


def check_lines(path, lines, content, findings):
    for number, line in lines.items():
        line = line.removesuffix(b"\r")
        if line.endswith((b" ", b"\t")):
            findings.add((path, number, "格式", "行末存在空格或制表符。"))
        if re.match(rb"^(<{7}|>{7}|={7}|\|{7})(?:[ \t]|$)", line):
            findings.add((path, number, "错误", "疑似残留的 Git 合并冲突标记。"))

    if path == "app/app.c":
        function = re.search(
            rb"^static\s+void\s+inner_update\s*\(\s*void\s*\)\s*\{.*?^\}",
            content, re.MULTILINE | re.DOTALL,
        )
        if function:
            first_line = content.count(b"\n", 0, function.start()) + 1
            for call in INDOOR_CALL.finditer(function[0]):
                number = first_line + function[0].count(b"\n", 0, call.start())
                if number in lines and call[1] != call[2]:
                    expected, actual = (item.decode("ascii") for item in call.groups())
                    findings.add((
                        path, number, "错误",
                        f"室内显示参数传反。{expected} 刷新函数收到了 {actual}，"
                        f"应传入 {expected}。"
                    ))


def check_cpp(files, findings):
    project_path = Path("mdk/stm32f407.uvprojx")
    project = ET.parse(project_path).getroot()
    settings = project.find(".//TargetArmAds/Cads/VariousControls")
    if settings is None:
        raise ValueError("无法读取 Keil 工程的 C 编译宏和头文件路径。")

    command = [
        "cppcheck", "--quiet", "--xml", "--xml-version=2", "--platform=unix32",
        "--enable=warning,performance,portability",
    ]
    for define in settings.findtext("Define", "").split(","):
        if define.strip():
            command.append(f"-D{define.strip()}")
    for include in settings.findtext("IncludePath", "").split(";"):
        if include.strip():
            path = (project_path.parent / include.strip().replace("\\", "/")).resolve()
            command.extend(("-I", str(path)))
    command.extend(f"./{path}" for path in sorted(files))

    result = subprocess.run(command, capture_output=True, check=True)
    report = ET.fromstring(result.stderr)
    analyzer = report.find("cppcheck")
    errors = report.find("errors")
    if analyzer is None or errors is None:
        raise ValueError("Cppcheck 未返回完整的 XML 结果。")
    for error in errors.findall("error"):
        if error.get("id") == "internalError":
            raise ValueError("Cppcheck 报告内部错误，分析结果可能不完整。")
        location = error.find("location")
        if location is None:
            continue
        path = os.path.relpath(location.get("file", ".")).replace(os.sep, "/")
        number = int(location.get("line", "0"))
        if number in files.get(path, ()):
            severity = error.get("severity", "warning")
            findings.add((path, number, severity, error.get("msg", "")))
    return analyzer.get("version", "未知")


def markdown(text):
    line = " ".join(str(text).splitlines())
    return re.sub(r"([\\\x60*_{}\[\]<>#|~@!&])", r"\\\1", line)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--event", type=Path, help="GitHub push 事件的 JSON 文件")
    source.add_argument("--base", help="本地审查起点")
    parser.add_argument("--head", default="HEAD", help="本地审查终点")
    parser.add_argument("--output", required=True, type=Path, help="Markdown 报告路径")
    parser.add_argument("--skip-cppcheck", action="store_true", help="本地仅执行内置检查")
    args = parser.parse_args()
    output = args.output.resolve()
    event_path = args.event.resolve() if args.event else None
    os.chdir(Path(__file__).resolve().parent.parent)

    base = head = None
    files = []
    findings = set()
    cpp_files = {}
    cpp_status = "没有新增或改写的 C/C++ 行，未运行。"
    failure = None

    try:
        if event_path:
            base, head = push_range(json.loads(event_path.read_text(encoding="utf-8")))
        else:
            base, head = (
                git("rev-parse", "--verify", "--end-of-options", f"{ref}^{{commit}}")
                .decode("ascii").strip()
                for ref in (args.base, args.head)
            )

        for status, path, old_mode, new_mode, old_blob, new_blob in changed_files(base, head):
            lines = {}
            if new_mode.startswith("100"):
                content = git("cat-file", "blob", new_blob)
                lines = added_lines(old_mode, old_blob, new_blob, content)
                check_lines(path, lines, content, findings)
            files.append((status, path, len(lines)))
            if lines and Path(path).suffix.lower() in C_EXTENSIONS:
                cpp_files[path] = lines

        if cpp_files and args.skip_cppcheck:
            cpp_status = "按本地参数跳过，报告仅包含内置检查。"
        elif cpp_files:
            cpp_status = "未完成。"
            if git("rev-parse", "HEAD").decode("ascii").strip() != head:
                raise ValueError("运行 Cppcheck 时，工作区 HEAD 必须是审查终点。")
            if git("diff", "--name-only", head):
                raise ValueError("运行 Cppcheck 时，已跟踪文件必须与审查终点一致。")
            version = check_cpp(cpp_files, findings)
            cpp_status = f"已运行 Cppcheck {version}，分析了 {len(cpp_files)} 个改动文件。"
    except FileNotFoundError as error:
        failure = f"缺少所需程序或文件（{Path(error.filename).name if error.filename else '请检查 Cppcheck 是否已安装'}）。"
    except subprocess.CalledProcessError as error:
        failure = f"{error.cmd[0]} 执行失败，退出码 {error.returncode}。"
    except (ET.ParseError, KeyError, ValueError, OSError) as error:
        failure = str(error)

    verdict = "检查未完整执行" if failure else ("有发现" if findings else "未发现问题")
    summary = [
        "# 代码改动审查报告",
        "",
        f"- 结果：**{verdict}**",
        f"- 比较范围：`{base or '未知'}` 至 `{head or '未知'}`",
        f"- 改动文件：{len(files)} 个，新增或改写文本行：{sum(count for _, _, count in files)} 行",
        f"- 内置规则与静态分析共报告 {len(findings)} 项发现。",
        f"- C/C++ 静态分析：{markdown(cpp_status)}",
    ]
    if failure:
        summary.append(f"- 执行问题：{markdown(failure)}")
    report = [*summary, "", "## 审查发现", ""]
    for path, number, severity, message in sorted(findings):
        report.append(f"- **{markdown(severity)}** {markdown(path)}:{number} — {markdown(message)}")
    if not findings:
        report.append("已执行的检查未报告问题。")
    report.extend(("", "## 改动文件", ""))
    report.extend(f"- {status} · {markdown(path)} · {count} 行" for status, path, count in files)
    if not files:
        report.append("没有可列出的改动文件。")
    report.extend((
        "", "## 覆盖范围", "",
        "- 文件列表反映两端提交的净差异。问题定位到新增或改写行。",
        "- 内置规则检查行尾空白、合并冲突标记及室内温湿度实参互换。",
        "- Cppcheck 使用 Keil 工程中的宏和头文件路径，以及近似 STM32 的 32 位平台。"
        "删除行、跨文件影响、固件编译和上板行为需另行验证。",
    ))
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(report) + "\n", encoding="utf-8", errors="replace")
    if summary_path := os.environ.get("GITHUB_STEP_SUMMARY"):
        with Path(summary_path).open("a", encoding="utf-8", errors="replace") as stream:
            stream.write("\n".join([
                *summary, "", "完整报告可在本次运行的 Artifacts 中下载。",
            ]) + "\n")
    print(f"审查结果 {verdict}。报告已写入指定的 Markdown 文件。")
    return 1 if failure else 0


if __name__ == "__main__":
    sys.exit(main())
