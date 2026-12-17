#!/usr/bin/env python3
"""Render docs/diagrams/architecture-{light,dark}.svg.

Usage: scripts/architecture_diagram.py docs/diagrams
Solid boxes are built components; dashed boxes are planned.
"""
import sys, pathlib
OUT = pathlib.Path(sys.argv[1])
THEMES = {
    "light": dict(bg="#ffffff", fg="#1f2328", muted="#59636e", line="#d1d9e0", box="#f6f8fa",
                  built="#0969da", builtfill="#ddf4ff", plan="#8c959f", group="#fbfcfd"),
    "dark":  dict(bg="#0d1117", fg="#e6edf3", muted="#9198a1", line="#3d444d", box="#151b23",
                  built="#4493f8", builtfill="#0c2d6b", plan="#656c76", group="#10151c"),
}
W, H = 860, 440

def svg(t):
    o = []
    a = o.append
    a(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
      f'font-family="-apple-system,BlinkMacSystemFont,Segoe UI,Helvetica,Arial,sans-serif">')
    a(f'<defs><marker id="arr" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">'
      f'<path d="M0,0 L10,5 L0,10 z" fill="{t["muted"]}"/></marker></defs>')
    a(f'<rect width="{W}" height="{H}" fill="{t["bg"]}"/>')

    def group(x, y, w, h, title, sub):
        a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{t["group"]}" stroke="{t["line"]}"/>')
        a(f'<text x="{x+16}" y="{y+26}" font-size="13" font-weight="600" fill="{t["fg"]}">{title}</text>')
        a(f'<text x="{x+16}" y="{y+43}" font-size="11" fill="{t["muted"]}">{sub}</text>')

    def box(x, y, w, h, title, sub=None, built=False):
        stroke = t["built"] if built else t["plan"]
        fill = t["builtfill"] if built else t["box"]
        dash = "" if built else ' stroke-dasharray="5 4"'
        a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="7" fill="{fill}" stroke="{stroke}" stroke-width="1.4"{dash}/>')
        cy = y + h / 2 + (-2 if sub else 4)
        a(f'<text x="{x+w/2}" y="{cy}" font-size="12.5" font-weight="600" text-anchor="middle" fill="{t["fg"]}">{title}</text>')
        if sub:
            a(f'<text x="{x+w/2}" y="{cy+15}" font-size="10.5" text-anchor="middle" fill="{t["muted"]}">{sub}</text>')

    def arrow(x1, y1, x2, y2, label=None, lx=None, ly=None, both=False):
        start = ' marker-start="url(#arr)"' if both else ""
        a(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{t["muted"]}" stroke-width="1.3" marker-end="url(#arr)"{start}/>')
        if label:
            a(f'<text x="{lx}" y="{ly}" font-size="10.5" text-anchor="middle" fill="{t["muted"]}">{label}</text>')

    # Replayer
    group(20, 20, 210, 330, "Replayer", "real NASDAQ ITCH, recorded timing")
    box(40, 78, 170, 42, "ITCH file → packer", "MoldUDP64 framing")
    box(40, 134, 170, 42, "Scheduler", "recorded time × speed")
    box(40, 190, 170, 42, "Fault script", "seeded loss, cuts, delay")
    box(40, 280, 170, 50, "Retransmit server", "MoldUDP64 requests")

    # Handler
    group(290, 20, 550, 330, "Handler", "one writer per piece of state, no syscalls on the arbiter")
    box(310, 78, 120, 50, "RX line A", "receive · parse", built=True)
    box(310, 168, 120, 50, "RX line B", "receive · parse")
    box(470, 118, 130, 56, "Arbiter", "dedupe · order · gaps")
    box(640, 118, 180, 56, "Sink", "decode · hash · latency")
    box(470, 280, 130, 50, "Recovery", "stall · buffer · optimistic")

    arrow(230, 103, 308, 103, "line A", 269, 96)
    arrow(230, 193, 308, 193, "line B", 269, 186)
    arrow(430, 103, 468, 132)
    arrow(430, 193, 468, 160)
    a(f'<text x="449" y="150" font-size="10" text-anchor="middle" fill="{t["muted"]}">SPSC</text>')
    arrow(600, 146, 638, 146, "SPSC", 619, 139)
    arrow(522, 174, 522, 278, "gap", 506, 232)
    arrow(548, 278, 548, 176, "fill", 566, 232)
    arrow(212, 305, 468, 305, "TCP", 340, 298, both=True)

    # Foundation
    group(20, 366, 820, 56, "", "")
    labels = ["MoldPacketView", "Clock: TSC · monotonic · virtual", "Log", "Contracts"]
    xs, ws = [36, 196, 440, 556], [148, 232, 104, 112]
    for x, w, l in zip(xs, ws, labels):
        box(x, 376, w, 36, l, built=True)
    # Legend
    lx = 690
    a(f'<rect x="{lx}" y="381" width="16" height="11" rx="3" fill="{t["builtfill"]}" stroke="{t["built"]}"/>')
    a(f'<text x="{lx+22}" y="391" font-size="11" fill="{t["muted"]}">built</text>')
    a(f'<rect x="{lx+70}" y="381" width="16" height="11" rx="3" fill="{t["box"]}" stroke="{t["plan"]}" stroke-dasharray="3 2"/>')
    a(f'<text x="{lx+92}" y="391" font-size="11" fill="{t["muted"]}">planned</text>')
    a("</svg>")
    return "\n".join(o) + "\n"

for name, t in THEMES.items():
    (OUT / f"architecture-{name}.svg").write_text(svg(t))
