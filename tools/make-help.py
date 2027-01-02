#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""The help of the game as JSON for the page (source/ui/help.js): build/help/<edition>.json.

work/help/<edition>/ has what helpdeco made of the .hlp file of each disc: help.rtf, help.hpj and bm*.bmp.
    uv run --no-project --with pillow python tools/make-help.py
"""
import base64
import html
import io
import json
import pathlib
import re

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
TOKEN = re.compile(r"\\'([0-9a-f]{2})|\\([a-z]+)(-?\d+)? ?|\\([^a-z])|([{}])|([^\\{}\r\n]+)|[\r\n]+")


def picture(path):
    image = Image.open(path)
    out = io.BytesIO()
    image.save(out, "PNG", optimize=True)
    return f'<img src="data:image/png;base64,{base64.b64encode(out.getvalue()).decode()}" width="{image.width}" height="{image.height}" alt="">'


def topic(text, folder):
    """One page of the RTF: its names, its title and its text as HTML."""
    notes = dict(re.findall(r"\{\\up ([#$K])\}\{\\footnote\\pard\\plain\{\\up [#$K]\} (.*?)\}", text))
    text = text[text.find("{\\up"):]  # the first page comes after the fonts and styles
    text = re.sub(r"\{\\up .\}\{\\footnote\\pard\\plain\{\\up .\}[^}]*\}", "", text)
    out, line = [], []
    bold = in_table = False

    def end():
        nonlocal line
        words = re.sub(r"</b>(\s*)<b>", r"\1", "".join(line)).strip()
        line = []
        if words and words != ".":
            out.append(f"<p>{words}</p>")

    for code, word, number, symbol, brace, plain in TOKEN.findall(text):
        if code or plain or symbol:
            letters = bytes([int(code, 16)]).decode("cp1252") if code else plain or (symbol if symbol in "{}\\" else "")
            words = html.escape(letters, False)
            line.append(f"<b>{words}</b>" if bold and words.strip() else words)
        elif word == "b":
            bold = number != "0"
        elif word == "plain":
            bold = False
        elif word == "par":
            end()
        elif word == "trowd":
            end()
            if not in_table:
                out.append("<table>")
                in_table = True
            out.append("<tr><td>")
        elif word == "cell":
            end()
            out.append("</td><td>")
        elif word == "row":
            out[-1] = "</td></tr>" if out[-1] == "</td><td>" else out[-1] + "</td></tr>"
        elif word == "pard" and in_table and out[-1] == "</td></tr>":
            out.append("</table>")
            in_table = False
    end()
    if in_table:
        out.append("</table>")
    body = re.sub(r"</table><table>", "", "".join(out))
    body = re.sub(r"\{bm[clrt]+ (bm\d+\.bmp)\}", lambda m: picture(folder / m[1]), body)
    body = re.sub(r"^<p><b>[^<]*</b></p>", "", body)  # the title again
    return {"id": notes.get("#", ""), "title": bytes_of(notes.get("$", "")), "html": body}


def bytes_of(text):
    return re.sub(r"\\'([0-9a-f]{2})", lambda m: bytes([int(m[1], 16)]).decode("cp1252"), text)


for edition in ("nl", "en", "de"):
    folder = ROOT / "work/help" / edition
    rtf = (folder / "help.rtf").read_bytes().decode("cp1252")
    topics = [topic(part, folder) for part in rtf.split("\\page")]
    topics = [t for t in topics if t["title"] and t["html"]]
    numbers = re.findall(r"^(\S+) (\d+)\s*$", (folder / "help.hpj").read_bytes().decode("cp1252").split("[MAP]")[1], re.M)
    known = {t["id"] for t in topics}
    contexts = {int(number): name for name, number in numbers if name in known}
    if 27 in contexts: # the German menu asks for the difficulty under another number
        contexts.setdefault(3, contexts[27])
    out = ROOT / "build/help" / f"{edition}.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps({"contexts": contexts, "topics": topics}, ensure_ascii=False))
    print(edition, len(topics), out.stat().st_size, sorted(contexts), [n for n, _ in numbers if n not in known], [t["title"] for t in topics])
