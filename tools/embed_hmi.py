#!/usr/bin/env python3
"""把 hmi/ 下的前端文件打成 C 头文件塞进固件。

为什么不用 LittleFS：LittleFS 需要 Arduino IDE 额外装
"ESP32 Sketch Data Upload" 插件才能传文件系统，多一步
就多一处出错。直接把文件编进固件，一次上传即可，手机连
上热点打开 http://192.168.4.1 就是完整界面。

用法（在仓库根目录）：
    python3 tools/embed_hmi.py
输出：firmware/ahu_ctrl/web_assets.h

注意：改了 hmi/ 里任何文件，都要重跑本脚本再编译，否则
固件里还是旧页面。
"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
HMI = ROOT / "hmi"
OUT = ROOT / "firmware" / "ahu_ctrl" / "web_assets.h"

FILES = [
    ("HMI_INDEX_HTML", "index.html"),
    ("HMI_STYLE_CSS", "css/style.css"),
    ("HMI_DATA_JS", "js/data.js"),
    ("HMI_CONFIG_JS", "js/config.js"),
    ("HMI_COMP_JS", "js/components.js"),
    ("HMI_VIEWS_JS", "js/views.js"),
    ("HMI_NET_JS", "js/net.js"),
    ("HMI_APP_JS", "js/app.js"),
]

LIMIT = 200000  # raw string 存的是原文，1 字节原文占 1 字节源码


def emit(name: str, data: bytes) -> str:
    """用 C++ raw string 存原文：十六进制数组会把体积放大 4 倍，
    views.js 66 KB 就编不动了。raw string 只要求正文里不出现结束标记，
    出现就自动加长分隔符。"""
    if len(data) > LIMIT:
        raise SystemExit(f"{name} 超过 {LIMIT} 字节（{len(data)}）")
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError as e:
        raise SystemExit(f"{name} 不是 UTF-8：{e}")

    tag = "ahuhmi"
    while f'){tag}"' in text:
        tag += "x"
    return (f"static const char {name}[] PROGMEM = R\"{tag}({text}){tag}\";\n"
            f"static const uint32_t {name}_LEN = sizeof({name}) - 1;\n")


def main() -> None:
    parts = ["/* 自动生成，勿手改 —— 改 hmi/ 后跑 python3 tools/embed_hmi.py */",
             "#pragma once",
             "#include <Arduino.h>", ""]
    total = 0
    for macro, rel in FILES:
        p = HMI / rel
        if not p.exists():
            print(f"跳过（不存在）：{rel}")
            continue
        data = p.read_bytes()
        total += len(data)
        parts.append(f"/* {rel} · {len(data)} B */")
        parts.append(emit(macro, data))
    parts.append(f"/* 合计 {total} B */")
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text("\n".join(parts), encoding="utf-8")
    print(f"写出 {OUT.relative_to(ROOT)}，共 {total} B，{len(parts)} 段")


if __name__ == "__main__":
    main()
