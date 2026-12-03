#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The manual on the MACHINES page (web/site/machines/index.html, #manual), written from docs/manual/*.md.

    tools/manual_html.py            write it into the page, between its two manual markers
    tools/manual_html.py --check    exit 1 if the page's manual is not what the Markdown makes (tests/machines_page_test.mjs)

The Markdown is a small part of Markdown, the part the manual uses: '#' a part of the manual, '##' an entry, '###' a
part of an entry, each with its anchor as '{#manual-...}' (### may leave it out); paragraphs; '-' and '1.' lists, nested
by two spaces; tables; **bold**, `words on the screen`, [links](#manual-...). '---' lines and <!-- comments --> are left
out. The contents list is made from the parts and entries.
"""
import html
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "web" / "site" / "machines" / "index.html"
PARTS = ["machines", "room", "instruments"]          # docs/manual/NAME.md, in this order
BEGIN = "<!-- manual: tools/manual_html.py writes from here (edit docs/manual/*.md) -->"
END = "<!-- manual: to here -->"


def inline(t):
    t = html.escape(t, quote=False)
    t = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", t)
    t = re.sub(r"`(.+?)`", r'<code class="scr">\1</code>', t)
    t = re.sub(r"\[(.+?)\]\((#[a-z0-9-]+)\)", r'<a href="\2">\1</a>', t)
    return t


def slug(t):
    return re.sub(r"[^a-z0-9]+", "-", t.lower()).strip("-")


def head(line):
    m = re.match(r"(#+) (.*?)(?: \{#([a-z0-9-]+)\})?$", line)
    return len(m.group(1)), m.group(2), m.group(3)


def lists(lines):
    """'-' / '1.' items nested by indent, an item's following indented lines joined to it"""
    out, stack = [], []                               # stack: (indent, tag)
    for ln in lines:
        m = re.match(r"( *)(- |\d+\. )(.*)", ln)
        if not m:                                     # a continuation of the item before
            out[-1] = out[-1][:-5] + " " + inline(ln.strip()) + "</li>"
            continue
        ind, tag = len(m.group(1)), "ul" if m.group(2) == "- " else "ol"
        while stack and stack[-1][0] > ind:
            out.append(f"</{stack.pop()[1]}></li>")
        if not stack or stack[-1][0] < ind:
            if stack: out[-1] = out[-1][:-5]          # (the new list goes inside the item before)
            out.append(f"<{tag}>"); stack.append((ind, tag))
        out.append("<li>" + inline(m.group(3)) + "</li>")
    while stack:
        out.append(f"</{stack.pop()[1]}>" + ("</li>" if stack else ""))
    return "".join(out)


def table(lines):
    rows = [[c.strip() for c in ln.strip().strip("|").split("|")] for ln in lines]
    hd, body = rows[0], rows[2:]
    t = ['<div class="mt"><table>']
    if any(hd):
        t.append("<thead><tr>" + "".join(f"<th>{inline(c)}</th>" for c in hd) + "</tr></thead>")
    t.append("<tbody>" + "".join("<tr>" + "".join(f"<td>{inline(c)}</td>" for c in r) + "</tr>" for r in body) + "</tbody>")
    t.append("</table></div>")
    return "".join(t)


def blocks(lines):
    """paragraphs, lists and tables of one stretch of lines"""
    out, i = [], 0
    while i < len(lines):
        ln = lines[i]
        if not ln.strip():
            i += 1; continue
        j = i
        if ln.startswith("|"):
            while j < len(lines) and lines[j].startswith("|"): j += 1
            out.append(table(lines[i:j]))
        elif re.match(r"(- |\d+\. )", ln):
            while j < len(lines) and lines[j].strip() and (re.match(r" *(- |\d+\. )", lines[j]) or lines[j].startswith(" ")): j += 1
            out.append(lists(lines[i:j]))
        else:
            while j < len(lines) and lines[j].strip() and not lines[j].startswith("|") and not re.match(r"(- |\d+\. )", lines[j]): j += 1
            out.append("<p>" + inline(" ".join(x.strip() for x in lines[i:j])) + "</p>")
        i = j
    return out


def part(md):
    """one docs/manual file: its part, its entries; and its contents (title, id, [(entry, id)])"""
    lines = [ln for ln in re.sub(r"<!--.*?-->", "", md, flags=re.S).split("\n") if ln.strip() != "---"]
    out, toc, pending, open_entry = [], None, [], False

    def flush():
        out.extend(blocks(pending)); pending.clear()
    for ln in lines:
        if ln.startswith("#"):
            flush()
            n, t, a = head(ln)
            if n == 1:
                toc = (t, a, []); out.append(f'<div class="part" id="{a}"><h3>{inline(t)}</h3>')
            elif n == 2:
                if open_entry: out.append("</article>")
                open_entry = True
                name = re.sub(r" \(loadable\)$", "", t)
                toc[2].append((name, a))
                tag = '<span class="lt">LOADABLE</span>' if name != t else ""
                out.append(f'<article class="entry" id="{a}"><h4>{inline(name)}{tag}</h4>')
            else:
                out.append(f'<h5 id="{a or toc[1] + "-" + slug(t)}">{inline(t)}</h5>')
        else:
            pending.append(ln)
    flush()
    if open_entry: out.append("</article>")
    out.append("</div>")
    return "\n".join(out), toc


def manual():
    body, tocs = [], []
    for name in PARTS:
        h, t = part((ROOT / "docs" / "manual" / f"{name}.md").read_text())
        body.append(h); tocs.append(t)
    nav = ['<nav class="toc" aria-label="The manual\'s contents">']
    for t, a, entries in tocs:
        nav.append(f'<div><a class="toc-h" href="#{a}">{inline(t)}</a><ul>' + "".join(f'<li><a href="#{e}">{inline(n)}</a></li>' for n, e in entries) + "</ul></div>")
    nav.append("</nav>")
    return "\n".join(nav + body)


def main():
    page = PAGE.read_text()
    a, b = page.index(BEGIN) + len(BEGIN), page.index(END)
    new = page[:a] + "\n" + manual() + "\n" + page[b:]
    if "--check" in sys.argv:
        if new != page:
            raise SystemExit("manual_html: web/site/machines/index.html's manual is not what docs/manual/*.md makes: run tools/manual_html.py")
        print("manual_html: the page's manual is up to date")
        return
    PAGE.write_text(new)
    n = new.count('class="entry"')
    print(f"manual_html: {PAGE.relative_to(ROOT)} ({n} entries)")


if __name__ == "__main__":
    main()
