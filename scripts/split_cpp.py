#!/usr/bin/env python3
"""Split simple C++ class and function definitions into .h and .cpp files."""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path


ACCESS_RE = re.compile(r"^(?:\s*(?://[^\n]*\n|/\*.*?\*/\s*)*\s*(?:public|private|protected)\s*:\s*)+", re.S)
SPECIFIER_RE = re.compile(r"\b(?:inline|virtual|static|explicit)\s+")
IDENT_RE = re.compile(r"[A-Za-z_~][A-Za-z0-9_~]*$")
SKIP_FUNCTIONS = {"if", "for", "while", "switch", "catch", "sizeof", "alignof", "noexcept", "requires"}


@dataclass(frozen=True)
class Function:
    start: int
    body_start: int
    body_end: int
    name_start: int
    open_paren: int
    close_paren: int
    init_start: int | None


def mask_source(text: str) -> str:
    result = list(text)
    i = 0
    state = "code"
    while i < len(text):
        pair = text[i : i + 2]
        if state == "code":
            if pair == "//":
                state = "line_comment"
                result[i] = result[i + 1] = " "
                i += 2
                continue
            if pair == "/*":
                state = "block_comment"
                result[i] = result[i + 1] = " "
                i += 2
                continue
            if text[i] == '"':
                state = "string"
            elif text[i] == "'":
                state = "char"
            elif text[i] == "R" and i + 1 < len(text) and text[i + 1] == '"':
                delimiter_end = text.find("(", i + 2)
                if delimiter_end != -1 and delimiter_end - i <= 18:
                    delimiter = text[i + 2 : delimiter_end]
                    terminator = ")" + delimiter + '"'
                    end = text.find(terminator, delimiter_end + 1)
                    if end == -1:
                        raise ValueError("未终止的原始字符串字面量")
                    end += len(terminator)
                    for j in range(i, end):
                        if text[j] != "\n":
                            result[j] = " "
                    i = end
                    continue
        elif state == "line_comment":
            if text[i] == "\n":
                state = "code"
            else:
                result[i] = " "
        elif state == "block_comment":
            if pair == "*/":
                result[i] = result[i + 1] = " "
                i += 2
                state = "code"
                continue
            if text[i] != "\n":
                result[i] = " "
        elif state in {"string", "char"}:
            quote = '"' if state == "string" else "'"
            if text[i] == "\\" and i + 1 < len(text):
                result[i] = " "
                if text[i + 1] != "\n":
                    result[i + 1] = " "
                i += 2
                continue
            if text[i] == quote:
                state = "code"
            elif text[i] != "\n":
                result[i] = " "
        i += 1
    if state in {"block_comment", "string", "char"}:
        raise ValueError("源文件包含未终止的注释或字符串")
    return "".join(result)


def matching(masked: str, start: int, opening: str = "{", closing: str = "}") -> int:
    depth = 0
    for i in range(start, len(masked)):
        if masked[i] == opening:
            depth += 1
        elif masked[i] == closing:
            depth -= 1
            if depth == 0:
                return i
    raise ValueError(f"位置 {start} 的 {opening} 没有匹配的 {closing}")


def split_top_level(text: str, delimiter: str = ",") -> list[str]:
    parts = []
    start = 0
    round_depth = square_depth = brace_depth = angle_depth = 0
    for i, char in enumerate(text):
        if char == "(":
            round_depth += 1
        elif char == ")":
            round_depth -= 1
        elif char == "[":
            square_depth += 1
        elif char == "]":
            square_depth -= 1
        elif char == "{":
            brace_depth += 1
        elif char == "}":
            brace_depth -= 1
        elif char == "<" and round_depth == square_depth == brace_depth == 0:
            angle_depth += 1
        elif char == ">" and angle_depth and round_depth == square_depth == brace_depth == 0:
            angle_depth -= 1
        elif char == delimiter and not (round_depth or square_depth or brace_depth or angle_depth):
            parts.append(text[start:i])
            start = i + 1
    parts.append(text[start:])
    return parts


def strip_default_arguments(parameters: str) -> str:
    result = []
    for parameter in split_top_level(parameters):
        round_depth = square_depth = brace_depth = angle_depth = 0
        equals = None
        for i, char in enumerate(parameter):
            if char == "(":
                round_depth += 1
            elif char == ")":
                round_depth -= 1
            elif char == "[":
                square_depth += 1
            elif char == "]":
                square_depth -= 1
            elif char == "{":
                brace_depth += 1
            elif char == "}":
                brace_depth -= 1
            elif char == "<":
                angle_depth += 1
            elif char == ">" and angle_depth:
                angle_depth -= 1
            elif char == "=" and not (round_depth or square_depth or brace_depth or angle_depth):
                if i + 1 < len(parameter) and parameter[i + 1] == "=":
                    continue
                if i and parameter[i - 1] in "=!<>+-*/%&|^":
                    continue
                equals = i
                break
        result.append(parameter if equals is None else parameter[:equals].rstrip())
    return ",".join(result)


def find_function(masked: str, start: int, body_start: int, body_end: int) -> Function | None:
    prefix = masked[start:body_start]
    if re.search(r"\b(?:class|struct|union|enum)\b", prefix):
        return None
    candidates = []
    round_depth = square_depth = 0
    for i in range(start, body_start):
        char = masked[i]
        if char == "[":
            square_depth += 1
        elif char == "]":
            square_depth -= 1
        elif char == "(" and square_depth == 0:
            if round_depth == 0:
                candidates.append(i)
            round_depth += 1
        elif char == ")":
            round_depth -= 1
    for open_paren in candidates:
        before = masked[start:open_paren].rstrip()
        match = IDENT_RE.search(before)
        if not match:
            continue
        name = match.group()
        plain_name = name.lstrip("~")
        if plain_name in SKIP_FUNCTIONS:
            continue
        try:
            close_paren = matching(masked, open_paren, "(", ")")
        except ValueError:
            continue
        if close_paren >= body_start:
            continue
        operator_match = re.search(r"\boperator\s*(?:[^\s(]+\s*)?$", before[: match.start()])
        name_start = operator_match.start() if operator_match else match.start()
        if not name.startswith("~") and match.start() > start and masked[match.start() - 1] == "~":
            name_start = match.start() - 1
        init_start = None
        between = masked[close_paren + 1 : body_start]
        colon = re.search(r"(?<!:):(?!:)", between)
        if colon:
            init_start = close_paren + 1 + colon.start()
        return Function(start, body_start, body_end, start + name_start, open_paren, close_paren, init_start)
    return None


def previous_boundary(masked: str, start: int, end: int) -> int:
    round_depth = square_depth = brace_depth = 0
    boundary = start
    for directive in re.finditer(r"(?m)^\s*#[^\n]*(?:\n|$)", masked[start:end]):
        boundary = start + directive.end()
    for i in range(start, end):
        char = masked[i]
        if char == "(":
            round_depth += 1
        elif char == ")":
            round_depth -= 1
        elif char == "[":
            square_depth += 1
        elif char == "]":
            square_depth -= 1
        elif char == "{":
            if not (round_depth or square_depth or brace_depth):
                boundary = i + 1
            brace_depth += 1
        elif char == "}":
            brace_depth -= 1
            if not (round_depth or square_depth or brace_depth):
                boundary = i + 1
        elif char == ";" and not (round_depth or square_depth or brace_depth):
            boundary = i + 1
    return boundary


def functions_in_range(masked: str, start: int, end: int) -> list[Function]:
    functions = []
    round_depth = square_depth = brace_depth = 0
    statement_start = start
    i = start
    while i < end:
        char = masked[i]
        if char == "(":
            round_depth += 1
        elif char == ")":
            round_depth -= 1
        elif char == "[":
            square_depth += 1
        elif char == "]":
            square_depth -= 1
        elif char == "{" and not (round_depth or square_depth or brace_depth):
            body_end = matching(masked, i)
            if body_end >= end:
                raise ValueError("函数体超出了所在范围")
            declaration_start = previous_boundary(masked, statement_start, i)
            function = find_function(masked, declaration_start, i, body_end)
            if function:
                functions.append(function)
            i = body_end + 1
            statement_start = i
            continue
        elif char == ";" and not (round_depth or square_depth or brace_depth):
            statement_start = i + 1
        i += 1
    return functions


def clean_declaration_start(text: str) -> str:
    return ACCESS_RE.sub("", text).strip()


def qualify_and_clean(signature: str, function: Function, class_name: str | None) -> str:
    relative_name = function.name_start - function.start
    relative_open = function.open_paren - function.start
    relative_close = function.close_paren - function.start
    qualified = signature[:relative_name]
    if class_name:
        qualified += class_name + "::"
    qualified += signature[relative_name:]
    open_offset = relative_open + (len(class_name) + 2 if class_name else 0)
    close_offset = relative_close + (len(class_name) + 2 if class_name else 0)
    parameters = qualified[open_offset + 1 : close_offset]
    stripped = strip_default_arguments(parameters)
    qualified = qualified[: open_offset + 1] + stripped + qualified[close_offset:]
    cleaned = clean_declaration_start(SPECIFIER_RE.sub("", qualified))
    lines = cleaned.splitlines()
    return "\n".join([lines[0].strip()] + ["    " + line.strip() for line in lines[1:] if line.strip()])


def dedent_function_body(body: str, signature: str) -> str:
    last_line = signature.rsplit("\n", 1)[-1]
    indentation = last_line[: len(last_line) - len(last_line.lstrip(" \t"))]
    if not indentation:
        return body
    lines = body.splitlines(keepends=True)
    for i in range(1, len(lines)):
        if lines[i].startswith(indentation):
            lines[i] = lines[i][len(indentation) :]
    return "".join(lines)


def transform_class(text: str, masked: str, start: int, end: int) -> tuple[str, str]:
    header = text[start:end]
    name_match = re.search(r"\b(?:class|struct)\s+([A-Za-z_]\w*)", masked[start:end])
    if not name_match:
        raise ValueError("暂时不支持匿名类或匿名结构体")
    class_name = name_match.group(1)
    body_start = masked.find("{", start, end)
    body_end = matching(masked, body_start)
    if re.search(r"\b(?:class|struct)\b", masked[body_start + 1 : body_end]):
        raise ValueError(f"类 {class_name} 中包含嵌套类，暂时无法自动拆分")
    functions = functions_in_range(masked, body_start + 1, body_end)
    replacements = []
    definitions = []
    for function in reversed(functions):
        raw_signature = text[function.start : function.body_start]
        signature = clean_declaration_start(raw_signature)
        if not signature or re.search(r"\b(?:friend|constexpr|consteval|constinit)\b", signature):
            continue
        header_end = function.init_start if function.init_start is not None else function.body_start
        header_signature = text[function.start:header_end].rstrip()
        definition_signature = qualify_and_clean(raw_signature, function, class_name)
        body = dedent_function_body(text[function.body_start : function.body_end + 1], raw_signature)
        separator = "\n" if function.init_start is not None and "\n" in definition_signature else ""
        definition = definition_signature + separator + body
        replacements.append((function.start, function.body_end + 1, header_signature + ";"))
        definitions.append(definition)
    for replace_start, replace_end, replacement in replacements:
        header = header[: replace_start - start] + replacement + header[replace_end - start :]
    return header.strip(), "\n\n".join(reversed(definitions))


def shared_preamble(text: str, masked: str) -> str:
    lines = []
    for line, clean in zip(text.splitlines(), masked.splitlines()):
        stripped = clean.strip()
        if stripped.startswith("#") and not re.match(r"#\s*(?:if|ifdef|ifndef|elif|else|endif|define|undef|pragma)\b", stripped):
            lines.append(line)
        elif re.match(r"using\s+namespace\s+[\w:]+\s*;", stripped):
            lines.append(line)
    return "\n".join(lines)


def include_guard(output: Path) -> str:
    normalize = lambda value: re.sub(r"[^A-Za-z0-9]+", "_", value).strip("_").upper()
    parts = output.parts
    src_index = next((i for i, part in enumerate(parts) if part.lower() == "src"), None)
    project = parts[src_index - 1] if src_index is not None and src_index > 0 else ""
    prefix = normalize(project) + "_" if project else ""
    return prefix + (normalize(output.stem) or "GENERATED") + "_H"


def split_cpp(text: str, output: Path) -> tuple[str, str]:
    masked = mask_source(text)
    classes = []
    for match in re.finditer(r"\b(?:class|struct)\s+[A-Za-z_]\w*[^;{}]*\{", masked):
        if masked.count("{", 0, match.start()) != masked.count("}", 0, match.start()):
            continue
        body_start = masked.find("{", match.start(), match.end())
        body_end = matching(masked, body_start)
        semicolon = masked.find(";", body_end)
        if semicolon == -1:
            raise ValueError("类定义末尾缺少分号")
        classes.append((match.start(), semicolon + 1))
    class_starts = {start for start, _ in classes}
    consumed = []
    header_parts = []
    cpp_parts = []
    definitions_by_start = {}
    for start, end in classes:
        class_header, definitions = transform_class(text, masked, start, end)
        header_parts.append(class_header)
        definitions_by_start[start] = definitions
        consumed.append((start, end))

    functions = functions_in_range(masked, 0, len(text))
    for function in functions:
        if any(start <= function.start < end for start, end in consumed):
            continue
        raw_signature = text[function.start : function.body_start].strip()
        if not raw_signature or re.search(r"\b(?:static|inline|constexpr|consteval|constinit)\b", raw_signature):
            continue
        name = masked[function.name_start : function.open_paren].strip()
        if "::" in raw_signature or name == "main":
            continue
        header_parts.append(raw_signature + ";")

    cursor = 0
    while cursor < len(text):
        next_class = min((start for start in class_starts if start >= cursor), default=None)
        next_function = min((f.start for f in functions if f.start >= cursor and not any(s <= f.start < e for s, e in consumed)), default=None)
        candidates = [value for value in (next_class, next_function) if value is not None]
        if not candidates:
            cpp_parts.append((cursor, text[cursor:]))
            break
        position = min(candidates)
        if position > cursor:
            cpp_parts.append((cursor, text[cursor:position]))
        if position in class_starts:
            class_end = next(end for start, end in classes if start == position)
            cpp_parts.append((position, definitions_by_start[position]))
            cursor = class_end
        else:
            function = next(f for f in functions if f.start == position)
            raw_signature = text[function.start : function.body_start]
            if re.search(r"\b(?:static|inline|constexpr|consteval|constinit)\b", raw_signature):
                definition_signature = raw_signature.strip()
            else:
                definition_signature = qualify_and_clean(raw_signature, function, None)
            definition = definition_signature + text[function.body_start : function.body_end + 1]
            cpp_parts.append((position, definition))
            cursor = function.body_end + 1

    guard = include_guard(output)
    preamble = shared_preamble(text, masked)
    header = f"#ifndef {guard}\n#define {guard}\n\n{preamble}\n\n"
    header += "\n\n".join(part for part in header_parts if part.strip())
    header += f"\n\n#endif // {guard}\n"
    implementation = f'#include "{output.name}.h"\n\n'
    implementation += "\n\n".join(part.strip() for _, part in sorted(cpp_parts) if part.strip()) + "\n"
    return header, implementation


def main() -> int:
    parser = argparse.ArgumentParser(description="将 C++ 类和函数定义拆分为头文件与实现文件")
    parser.add_argument("source", type=Path, help="输入的 .cpp 文件")
    parser.add_argument("output", type=Path, nargs="?", help="输出路径及文件名前缀，默认与输入文件相同")
    parser.add_argument("--force", action="store_true", help="允许覆盖已有输出文件")
    args = parser.parse_args()
    source = args.source.resolve()
    output = (args.output if args.output else args.source.with_suffix("")).resolve()
    if output.suffix in {".h", ".hpp", ".cpp"}:
        parser.error("output 应当是不含扩展名的路径及文件名前缀")
    header_path = output.with_suffix(".h")
    cpp_path = output.with_suffix(".cpp")
    if source in {header_path, cpp_path}:
        parser.error("输入文件与输出文件重名，请指定其他输出文件名前缀")
    if not source.is_file():
        parser.error(f"输入文件不存在：{source}")
    existing = [path for path in (header_path, cpp_path) if path.exists()]
    if existing and not args.force:
        parser.error("输出文件已存在；如需覆盖，请添加 --force：" + "、".join(map(str, existing)))
    try:
        header, implementation = split_cpp(source.read_text(encoding="utf-8-sig"), output)
    except (ValueError, UnicodeError) as error:
        print(f"拆分失败：{error}", file=sys.stderr)
        return 1
    output.parent.mkdir(parents=True, exist_ok=True)
    header_path.write_text(header, encoding="utf-8")
    cpp_path.write_text(implementation, encoding="utf-8")
    print(f"已生成：{header_path}")
    print(f"已生成：{cpp_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
