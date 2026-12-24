# -*- coding: utf-8 -*-
"""Generate the Sentinel Grid end-semester project report (.docx)."""
import os
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_ALIGN_VERTICAL
from docx.enum.section import WD_SECTION_START
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

ROOT = r"D:\SentinelGridv2\Sentinel-Grid-"
ASSETS = os.path.join(ROOT, "report_assets")
SHOTS = os.path.join(ASSETS, "screenshots")
OUT = os.path.join(ROOT, "Sentinel_Grid_Project_Report.docx")

NAVY = RGBColor(0x0E, 0x4C, 0x7A)
PURPLE = RGBColor(0x4B, 0x2E, 0x83)
DARK = RGBColor(0x1F, 0x2A, 0x35)
GRAY = RGBColor(0x5A, 0x66, 0x72)
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
BLUE_HEX = "0E4C7A"
PURPLE_HEX = "4B2E83"
LIGHT_HEX = "EDF3F9"
ALT_HEX = "F6F9FC"
CODE_HEX = "F2F4F7"
BORDER_HEX = "B8C9D9"

doc = Document()

# ---------- page setup ----------
sec = doc.sections[0]
sec.page_width = Inches(8.27)
sec.page_height = Inches(11.69)
sec.top_margin = Inches(0.85)
sec.bottom_margin = Inches(0.8)
sec.left_margin = Inches(0.9)
sec.right_margin = Inches(0.9)
sec.header_distance = Inches(0.4)
sec.footer_distance = Inches(0.4)
sec.different_first_page_header_footer = True

# ---------- styles ----------
normal = doc.styles["Normal"]
normal.font.name = "Calibri"
normal.font.size = Pt(11)
normal.font.color.rgb = DARK
normal.paragraph_format.space_after = Pt(6)
normal.paragraph_format.line_spacing = 1.22

for level, size, color, before, after in [
    (1, 16, NAVY, 16, 8),
    (2, 13, PURPLE, 12, 6),
    (3, 11.5, NAVY, 9, 4),
]:
    st = doc.styles["Heading %d" % level]
    st.font.name = "Calibri"
    st.font.size = Pt(size)
    st.font.bold = True
    st.font.color.rgb = color
    st.paragraph_format.space_before = Pt(before)
    st.paragraph_format.space_after = Pt(after)
    st.paragraph_format.keep_with_next = True

# ---------- low-level helpers ----------
def shade(cell, hex_color):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), hex_color)
    tcPr.append(shd)

def borders(cell, color=BORDER_HEX, sz="4"):
    tcPr = cell._tc.get_or_add_tcPr()
    tcBorders = OxmlElement("w:tcBorders")
    for edge in ("top", "left", "bottom", "right"):
        el = OxmlElement("w:" + edge)
        el.set(qn("w:val"), "single")
        el.set(qn("w:sz"), sz)
        el.set(qn("w:color"), color)
        tcBorders.append(el)
    tcPr.append(tcBorders)

def no_borders(cell):
    tcPr = cell._tc.get_or_add_tcPr()
    tcBorders = OxmlElement("w:tcBorders")
    for edge in ("top", "left", "bottom", "right"):
        el = OxmlElement("w:" + edge)
        el.set(qn("w:val"), "nil")
        tcBorders.append(el)
    tcPr.append(tcBorders)

def repeat_header(row):
    trPr = row._tr.get_or_add_trPr()
    el = OxmlElement("w:tblHeader")
    el.set(qn("w:val"), "true")
    trPr.append(el)

def cant_split(row):
    trPr = row._tr.get_or_add_trPr()
    trPr.append(OxmlElement("w:cantSplit"))

def set_cell_text(cell, text, bold=False, size=9.5, color=DARK, align=WD_ALIGN_PARAGRAPH.LEFT):
    cell.text = ""
    p = cell.paragraphs[0]
    p.alignment = align
    p.paragraph_format.space_before = Pt(2)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.line_spacing = 1.08
    r = p.add_run(text)
    r.font.name = "Calibri"
    r.font.size = Pt(size)
    r.font.bold = bold
    r.font.color.rgb = color
    cell.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
    return p

def para(text, bold=False, italic=False, size=11, color=DARK, align=None, after=6, before=0):
    p = doc.add_paragraph()
    if align is not None:
        p.alignment = align
    p.paragraph_format.space_after = Pt(after)
    p.paragraph_format.space_before = Pt(before)
    r = p.add_run(text)
    r.bold = bold
    r.italic = italic
    r.font.size = Pt(size)
    r.font.color.rgb = color
    return p

def bullet(text, bold_prefix=None):
    p = doc.add_paragraph(style="List Bullet")
    p.paragraph_format.space_after = Pt(4)
    p.paragraph_format.line_spacing = 1.18
    if bold_prefix:
        if text.startswith(bold_prefix):
            text = text[len(bold_prefix):]
        r = p.add_run(bold_prefix)
        r.bold = True
    p.add_run(text)
    return p

def h1(text):
    return doc.add_heading(text, 1)

def h2(text):
    return doc.add_heading(text, 2)

def h3(text):
    return doc.add_heading(text, 3)

def add_table(headers, rows, widths=None, font_size=9.2, header_hex=BLUE_HEX):
    t = doc.add_table(rows=1, cols=len(headers))
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    hdr = t.rows[0]
    repeat_header(hdr)
    cant_split(hdr)
    for i, htxt in enumerate(headers):
        c = hdr.cells[i]
        shade(c, header_hex)
        borders(c)
        set_cell_text(c, htxt, bold=True, size=font_size, color=WHITE)
        if widths:
            c.width = Inches(widths[i])
    for ri, row in enumerate(rows):
        tr = t.add_row()
        cant_split(tr)
        for i, val in enumerate(row):
            c = tr.cells[i]
            if ri % 2 == 1:
                shade(c, ALT_HEX)
            borders(c)
            set_cell_text(c, str(val), size=font_size)
            if widths:
                c.width = Inches(widths[i])
    p = doc.add_paragraph()
    p.paragraph_format.space_after = Pt(3)
    return t

def add_code_block(code, caption=None):
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    tbl.autofit = False
    c = tbl.cell(0, 0)
    c.width = Inches(6.65)
    shade(c, CODE_HEX)
    borders(c, color="C9D4DF")
    c.text = ""
    lines = code.strip("\n").splitlines()
    for idx, line in enumerate(lines):
        p = c.paragraphs[0] if idx == 0 else c.add_paragraph()
        p.paragraph_format.space_before = Pt(0)
        p.paragraph_format.space_after = Pt(0)
        p.paragraph_format.line_spacing = 1.02
        r = p.add_run(line if line else " ")
        r.font.name = "Consolas"
        r.font.size = Pt(8.7)
        r.font.color.rgb = DARK
    cant_split(tbl.rows[0])
    if caption:
        p = doc.add_paragraph()
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_before = Pt(1)
        p.paragraph_format.space_after = Pt(6)
        r = p.add_run(caption)
        r.italic = True
        r.font.size = Pt(8.8)
        r.font.color.rgb = GRAY
    else:
        p = doc.add_paragraph()
        p.paragraph_format.space_after = Pt(4)

_fig_no = [0]
def add_figure(path, caption, width=6.5, keep_next=True):
    _fig_no[0] += 1
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    tbl.autofit = False
    c = tbl.cell(0, 0)
    c.width = Inches(6.7)
    no_borders(c)
    c.text = ""
    p = c.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(3)
    p.paragraph_format.space_after = Pt(2)
    run = p.add_run()
    run.add_picture(path, width=Inches(width))
    p2 = c.add_paragraph()
    p2.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p2.paragraph_format.space_after = Pt(4)
    r = p2.add_run("Figure %d: %s" % (_fig_no[0], caption))
    r.italic = True
    r.font.size = Pt(8.8)
    r.font.color.rgb = GRAY
    cant_split(tbl.rows[0])

def add_field(paragraph, field_text):
    run = paragraph.add_run()
    fldChar1 = OxmlElement("w:fldChar")
    fldChar1.set(qn("w:fldCharType"), "begin")
    instr = OxmlElement("w:instrText")
    instr.set(qn("xml:space"), "preserve")
    instr.text = field_text
    fldChar2 = OxmlElement("w:fldChar")
    fldChar2.set(qn("w:fldCharType"), "separate")
    fldChar3 = OxmlElement("w:fldChar")
    fldChar3.set(qn("w:fldCharType"), "end")
    run._r.append(fldChar1)
    run._r.append(instr)
    run._r.append(fldChar2)
    run._r.append(fldChar3)

def page_break():
    doc.add_page_break()

# ---------- header / footer ----------
hdr = sec.header
hp = hdr.paragraphs[0]
hp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
hr = hp.add_run("Sentinel Grid  |  Data Structures End-Semester Project (Project 4)")
hr.font.name = "Calibri"
hr.font.size = Pt(8.5)
hr.font.color.rgb = GRAY
pBdr = OxmlElement("w:pBdr")
bot = OxmlElement("w:bottom")
bot.set(qn("w:val"), "single")
bot.set(qn("w:sz"), "4")
bot.set(qn("w:color"), BORDER_HEX)
pBdr.append(bot)
hp._p.get_or_add_pPr().append(pBdr)

ftr = sec.footer
fp = ftr.paragraphs[0]
fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
r1 = fp.add_run("COMSATS University Islamabad   |   Page ")
r1.font.size = Pt(8.5)
r1.font.color.rgb = GRAY
add_field(fp, " PAGE ")
r2 = fp.add_run(" of ")
r2.font.size = Pt(8.5)
r2.font.color.rgb = GRAY
add_field(fp, " NUMPAGES ")

# ============================================================
# COVER PAGE
# ============================================================
p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
p.paragraph_format.space_before = Pt(6)
p.paragraph_format.space_after = Pt(4)
p.add_run().add_picture(os.path.join(ASSETS, "comsats_logo.jpg"), width=Inches(1.45))

para("COMSATS UNIVERSITY ISLAMABAD", bold=True, size=16, color=PURPLE, align=WD_ALIGN_PARAGRAPH.CENTER, after=2, before=4)
para("Department of Computer Science", size=11.5, color=DARK, align=WD_ALIGN_PARAGRAPH.CENTER, after=10)

# accent line
p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
p.paragraph_format.space_after = Pt(14)
r = p.add_run("_" * 72)
r.font.color.rgb = NAVY

para("END-SEMESTER PROJECT REPORT", bold=True, size=12, color=NAVY, align=WD_ALIGN_PARAGRAPH.CENTER, after=8)
para("SENTINEL GRID", bold=True, size=26, color=NAVY, align=WD_ALIGN_PARAGRAPH.CENTER, after=4)
para("Cybersecurity Network Monitoring & Intrusion Detection Simulator",
     bold=True, size=13, color=DARK, align=WD_ALIGN_PARAGRAPH.CENTER, after=4)
para("Data Structures & Algorithms (CSC211)  •  Project 4  •  Phase 1: C++17 Console Core  •  Phase 2: Web GUI",
     size=10, color=GRAY, align=WD_ALIGN_PARAGRAPH.CENTER, after=16)

# Submitted To table
t = doc.add_table(rows=5, cols=2)
t.alignment = WD_TABLE_ALIGNMENT.CENTER
t.autofit = False
rows_cover = [
    ("Submitted To", "___________________________________"),
    ("Designation", "___________________________________"),
    ("Course Title & Code", "Data Structures & Algorithms (CSC211)"),
    ("Department", "Computer Science, COMSATS University Islamabad"),
    ("Semester / Year", "___________________________________"),
]
for i, (k, v) in enumerate(rows_cover):
    c0, c1 = t.rows[i].cells
    c0.width = Inches(1.95)
    c1.width = Inches(4.65)
    shade(c0, LIGHT_HEX)
    borders(c0); borders(c1)
    set_cell_text(c0, k, bold=True, size=10, color=NAVY)
    set_cell_text(c1, v, size=10)
    cant_split(t.rows[i])
para("", after=8)

# Submitted By table
para("Submitted By (Group Members)", bold=True, size=11, color=NAVY, after=4)
t2 = doc.add_table(rows=3, cols=4)
t2.alignment = WD_TABLE_ALIGNMENT.CENTER
t2.autofit = False
w2 = [0.7, 2.3, 2.25, 1.35]
for i, h in enumerate(["Member", "Full Name", "Registration Number", "Signature"]):
    c = t2.rows[0].cells[i]
    c.width = Inches(w2[i])
    shade(c, BLUE_HEX); borders(c)
    set_cell_text(c, h, bold=True, size=9.8, color=WHITE, align=WD_ALIGN_PARAGRAPH.CENTER)
repeat_header(t2.rows[0])
for ri, label in enumerate(["1", "2"], start=1):
    tr = t2.rows[ri]
    cant_split(tr)
    for ci in range(4):
        c = tr.cells[ci]
        c.width = Inches(w2[ci])
        borders(c)
        val = label if ci == 0 else ("____________________" if ci in (1, 2) else "___________")
        set_cell_text(c, val, bold=(ci == 0), size=9.8,
                      align=WD_ALIGN_PARAGRAPH.CENTER if ci in (0, 3) else WD_ALIGN_PARAGRAPH.LEFT)
    tr.height = Inches(0.42)

para("", after=10)
para("Note: All networks, devices, IP addresses, events and alerts in this project are simulated in memory. "
     "No real host, network or security tool is contacted.", italic=True, size=9, color=GRAY,
     align=WD_ALIGN_PARAGRAPH.CENTER)

page_break()

# ============================================================
# CERTIFICATE
# ============================================================
p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
p.add_run().add_picture(os.path.join(ASSETS, "comsats_logo.jpg"), width=Inches(1.15))
para("CERTIFICATE OF APPROVAL", bold=True, size=16, color=NAVY, align=WD_ALIGN_PARAGRAPH.CENTER, before=6, after=12)
para("This is to certify that the end-semester project titled", size=11, align=WD_ALIGN_PARAGRAPH.CENTER, after=6)
para("“SENTINEL GRID — Cybersecurity Network Monitoring & Intrusion Detection Simulator”",
     bold=True, size=12, color=PURPLE, align=WD_ALIGN_PARAGRAPH.CENTER, after=6)
para("has been successfully completed by the group members listed on the title page in partial fulfilment of the "
     "requirements of the course Data Structures & Algorithms (CSC211) at COMSATS University Islamabad.",
     size=10.5, align=WD_ALIGN_PARAGRAPH.JUSTIFY, after=14)
para("The implementation is entirely simulated; all data structures and algorithms are hand-written in C++17 "
     "without using STL containers, and the work is accompanied by a React/TypeScript web interface.",
     size=10.5, align=WD_ALIGN_PARAGRAPH.JUSTIFY, after=24)

t = doc.add_table(rows=4, cols=2)
t.alignment = WD_TABLE_ALIGNMENT.CENTER
t.autofit = False
cert_rows = [
    ("Supervisor / Course Instructor", "Internal Examiner"),
    ("__________________________", "__________________________"),
    ("Name: ______________________", "Name: ______________________"),
    ("Date / Signature: ___________", "Date / Signature: ___________"),
]
for ri, (a, b) in enumerate(cert_rows):
    cant_split(t.rows[ri])
    for ci, val in enumerate((a, b)):
        c = t.rows[ri].cells[ci]
        c.width = Inches(3.3)
        no_borders(c)
        set_cell_text(c, val, bold=(ri == 0), size=10,
                      color=NAVY if ri == 0 else DARK, align=WD_ALIGN_PARAGRAPH.CENTER)
para("", after=10)
para("COMSATS University Islamabad  •  BS Computer Science  •  End-Semester Project (Project 4)",
     size=9.5, color=GRAY, align=WD_ALIGN_PARAGRAPH.CENTER)
page_break()

# ============================================================
# ACKNOWLEDGEMENT + ABSTRACT
# ============================================================
h1("Acknowledgement")
para("We thank our course instructor for guiding us through the design of a project in which every assessed "
     "data structure performs a real operational job rather than existing as an isolated exercise. We also thank "
     "the teaching assistants for their feedback on testing, edge cases and documentation, and our classmates "
     "for evaluating the console and web demonstrations. This project was built jointly: one member focused on "
     "the hand-written data-structure library and event indexing, and the other on detection logic, alert "
     "workflow, reporting and the interface — with both members reviewing the complete system.")
para("", after=6)

h1("Abstract")
para("Sentinel Grid is a simulated cybersecurity network monitoring and intrusion detection system built for the "
     "Data Structures & Algorithms end-semester project. The C++17 console core models a 16-device weighted "
     "network, generates 1,200 deterministic security events over seven simulated days (with five planted attack "
     "patterns), and indexes them using hand-written structures: an adjacency-list graph, a linked FIFO queue, "
     "a separate-chaining hash table, a time-indexed AVL tree, IP-prefix tries, min and max heaps, a circular "
     "analyst queue, an undo history stack, a doubly linked watch list, and multiple sorting and searching "
     "algorithms. Six transparent rules raise prioritized alerts; analysts investigate sources, trace network "
     "paths and export incident/daily/weekly reports. A React 19 + TypeScript web GUI mirrors the same "
     "deterministic simulation for interactive exploration. Verified default results: 34 alerts, 201 suppressed "
     "duplicates, 1,068 AVL timestamp nodes (height 10), and 22 indexed IP entries across 101 hash buckets. "
     "No real network or host is contacted at any point.")
para("")
para("Keywords", bold=True, size=11, color=NAVY, after=2)
para("Adjacency list; BFS; DFS; Dijkstra; Prim; AVL tree; separate chaining; hash table; trie; min-heap; "
     "max-heap; circular queue; stack; merge sort; quick sort; insertion sort; intrusion detection simulator.",
     italic=True, size=10)

page_break()

# ============================================================
# TABLE OF CONTENTS
# ============================================================
para("Table of Contents", bold=True, size=16, color=NAVY, after=8)
tp = doc.add_paragraph()
tp.paragraph_format.space_after = Pt(8)
add_field(tp, r' TOC \o "1-2" \h \z \u ')
para("(Right-click the Table of Contents in Microsoft Word and choose “Update Field” to refresh page numbers.)",
     italic=True, size=8.8, color=GRAY)
page_break()

# ============================================================
# CHAPTER 1
# ============================================================
h1("1. Introduction")
h2("1.1 Problem Statement")
para("A security operations centre must watch a network, make sense of large event logs, detect suspicious "
     "patterns quickly, and triage the resulting alerts without losing track of what has already been handled. "
     "Project 4 of the CSC211 Data Structures specification asks for a Cybersecurity Network Monitoring and "
     "Intrusion Detection Simulator that demonstrates how classic data structures solve each step of that "
     "pipeline. Sentinel Grid implements the full specification as a self-contained, deterministic simulator.")

h2("1.2 Objectives and Scope")
bullet("Model a 16-device simulated LAN/WAN as a weighted graph and support device failures and link cuts.", "Topology: ")
bullet("Generate and ingest 1,200 simulated events with five planted attack patterns; index by IP and by time.", "Events: ")
bullet("Detect suspicious activity with six configurable, transparent rules and duplicate suppression.", "Detection: ")
bullet("Prioritize alerts, assign analysts round-robin, allow status updates and undo, and escalate unresolved cases.", "Workflow: ")
bullet("Investigate IPs and devices, trace shortest paths, view suspicious timelines and export reports.", "Investigation: ")
bullet("Compute analytics (top IPs, device volumes, hourly activity, resolution time) and save/load all state.", "Analytics: ")
para("All data are fabricated in memory or read from local text files. The program never opens a socket, captures "
     "packets or interacts with an operating system's security tooling. It is an academic simulation only.",
     italic=True, size=9.8, color=GRAY)

h2("1.3 Deliverables and Technology")
add_table(
    ["Component", "Implementation", "Purpose"],
    [
        ["Core library", "monitor.h, structures.cpp (C++17)", "Constants, data model, all hand-written structures"],
        ["Domain logic", "monitor.cpp (C++17)", "Generator, rules, workflow, investigation, reports, file I/O"],
        ["Console UI", "main_console.cpp (C++17)", "Validated menus, formatting, 8-step scripted demonstration"],
        ["Web GUI", "vite-app/ (React 19, TypeScript, Tailwind 4)", "Interactive nine-page interface over a TS port of the core"],
        ["Data & reports", "devices.txt, edges.txt, events.txt, rules.txt, blacklist.txt, alerts.txt, incident_*.txt, report_*.txt", "Persistence and generated analyst reports"],
    ],
    widths=[1.25, 2.35, 3.05], font_size=9.0
)
para("Build command (verified with MinGW-w64 g++ 16.2, C++17, -Wall -Wextra, zero warnings):")
add_code_block("g++ -std=c++17 -Wall -Wextra structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe\n.\\cyber_monitor.exe")
para("The core uses only fixed arrays with counters, raw pointers, small struct constructors and recursion, with "
     "<string>, <iostream> and <fstream>. No STL container, <algorithm>, class, template or smart pointer "
     "replaces any assessed structure.")

# ============================================================
# CHAPTER 2
# ============================================================
page_break()
h1("2. System Architecture and Data Model")
h2("2.1 Three-Layer Architecture")
para("The console program is organised as a strict call chain so that interface code never manipulates "
     "data-structure internals directly and data structures never perform file or menu I/O.")
add_table(
    ["Layer", "File(s)", "Responsibility"],
    [
        ["3. Interface", "main_console.cpp", "Validated input, menus, pagination, formatted tables, runFullDemo()"],
        ["2. Domain", "monitor.cpp", "Seeded topology, deterministic event generator, six rules, alert workflow, investigation, analytics, save/load"],
        ["1. Structures", "structures.cpp", "Graph, hash table, AVL tree, FIFO queue, tries, heaps, circular queue, stack, doubly linked list, sorts"],
        ["Contract", "monitor.h", "Constants, structs, extern globals and function prototypes shared by all three layers"],
    ],
    widths=[1.1, 1.55, 4.0], font_size=9.0
)
para("Figure 1 summarises the flow from event generation through indexing, detection, prioritisation and "
     "reporting. Every arrow corresponds to a real function call in the C++ core.")

# architecture diagram as a neat table flow
flow_rows = [
    ["1. Topology", "16 devices / 18 links\nAdjacency list; BFS, DFS, Dijkstra, Prim"],
    ["2. Event ingestion", "1,200 events → linked FIFO queue → hash table + time AVL + IP trie"],
    ["3. Detection", "6 rules + suspicious trie → createAlert() with duplicate suppression"],
    ["4. Alert workflow", "Min-heap PQ → analyst circular queue → status updates → undo stack"],
    ["5. Investigation", "Hash lookup + trie prefix + adjacency + Dijkstra + AVL timeline → incident report"],
    ["6. Analytics", "Max heap + quick sort + insertion sort + 24-hour buckets → daily / weekly reports"],
]
_fig_no[0] += 1
ft = doc.add_table(rows=len(flow_rows), cols=2)
ft.alignment = WD_TABLE_ALIGNMENT.CENTER
ft.autofit = False
for i, (a, b) in enumerate(flow_rows):
    cant_split(ft.rows[i])
    c0, c1 = ft.rows[i].cells
    c0.width = Inches(1.6); c1.width = Inches(5.05)
    shade(c0, BLUE_HEX if i % 2 == 0 else PURPLE_HEX)
    shade(c1, LIGHT_HEX if i % 2 == 0 else "F1EDF8")
    borders(c0); borders(c1)
    set_cell_text(c0, a, bold=True, size=9.2, color=WHITE)
    set_cell_text(c1, b, size=9.2)
p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
p.paragraph_format.space_after = Pt(8)
r = p.add_run("Figure %d: End-to-end simulation pipeline and data-structure map" % _fig_no[0])
r.italic = True; r.font.size = Pt(8.8); r.font.color.rgb = GRAY

h2("2.2 Data Model and Constants")
add_table(
    ["Constant / Field", "Value or meaning"],
    [
        ["MAX_DEVICES / MAX_EVENTS / MAX_ALERTS", "20 / 1500 / 300 fixed-capacity arrays with counters"],
        ["HASH_SIZE / MAX_ANALYSTS / MAX_INDICATORS", "101 buckets / 5 analysts / 30 suspicious indicators"],
        ["TRIE_ALPHA", "12 children per node: digits '0'–'9', '.', ':'"],
        ["Time", "int minutes since Day 1 00:00; week = 7 × 1440 = 10080 minutes; displayed as D# HH:MM"],
        ["Event", "id, srcIp, dstIp, srcDevice, dstDevice, time, type, service, severity"],
        ["Event types / severities", "login_failed, login_success, connection, service_access, file_access / Low 1 … Critical 4"],
        ["Device", "id, ip, type (Router, Switch, Workstation, Server), online flag, adjacency head"],
        ["Alert", "id, eventId, eventIndex, srcIp, ruleId, severity, time, status, analyst, raisedTime, resolvedTime"],
        ["Alert statuses", "Open, Investigating, Resolved, False Positive"],
    ],
    widths=[2.6, 4.05], font_size=9.0
)

h2("2.3 Deterministic Event Generator")
para("A linear congruential generator seeded with 20261223u produces exactly the same 1,200 events on every "
     "run. After generation, mergeSortEvents() orders events by (time, id) and enqueueAllEvents() loads the "
     "linked FIFO queue. Five attack patterns are planted among 1,080 baseline benign-looking events:")
add_table(
    ["#", "Planted pattern", "Source", "Target / When", "Events"],
    [
        ["1", "Failed-login burst", "203.0.113.66", "web-server, D2 02:00 + 0–14 min", "40"],
        ["2", "Connection flood", "198.51.100.23", "web-server, D4 14:00 + 0–9 min", "50"],
        ["3", "Restricted services", "192.0.2.77", "db-server, D5 03:00 + 0–29 min", "12"],
        ["4", "Scattered blacklist activity", "203.0.113.66", "web-server, D2/D3/D5/D6 daytime", "8"],
        ["5", "Unusual internal SQL", "ws-03 (10.0.1.13)", "db-server, D6 11:00 + 0–19 min", "10"],
    ],
    widths=[0.35, 1.75, 1.35, 2.7, 0.5], font_size=8.8
)

# ============================================================
# CHAPTER 3 - DATA STRUCTURES (WHAT / HOW / WHY)
# ============================================================
page_break()
h1("3. Data Structures: What, How and Why")
para("Each structure below is implemented manually in structures.cpp (with the watched-events doubly linked "
     "list in main_console.cpp) and is exercised by a real module. The explanations are deliberately brief: "
     "what it stores, how the operations work, and why it is the right choice here.")

h2("3.1 Quick Reference Matrix")
add_table(
    ["Structure", "Used for (What)", "Implementation (How)", "Why / Complexity"],
    [
        ["Adjacency list", "Network topology", "devices[] + linked AdjNode per device; undirected link stored twice", "Sparse V≤20 graph; BFS/DFS O(V+E); Dijkstra/Prim O(V²)"],
        ["Linked FIFO queue", "Incoming event ingestion", "QueueNode front/rear pointers", "Strict arrival order; enqueue/dequeue O(1)"],
        ["Hash table", "IP → event list & alert count", "101 buckets, separate chaining, djb2-style hash", "Direct IP lookup O(1) avg; avoids scanning 1,200 events"],
        ["Time AVL tree", "Chronological time index", "One TimeNode per distinct minute; EventPtr list for ties; rotations", "Balanced range queries O(log T + M); preserves duplicates"],
        ["Trie (×2)", "Suspicious indicators & observed IPs", "12-way array nodes; isEnd flags; pruning on delete", "Prefix match & prefix search O(L), independent of key count"],
        ["Min-heap PQ", "Open alert triage", "Binary heap over alert indices; severity/time/id order", "Critical alert always on top; push/pop O(log A)"],
        ["Max heap", "Top alert-generating IPs", "RankItem heap ordered by score desc, name asc", "Top-k ranking without full sort; build O(I), pop O(log I)"],
        ["Circular queue", "Analyst round-robin", "Fixed analystRing[5] with front/rear wrap modulo 5", "Fair assignment in O(1); no dynamic allocation"],
        ["Linked stack", "Undoable investigation history", "HistoryNode singly linked list, top pointer", "LIFO rollback of status/analyst/clock in O(1)"],
        ["Doubly linked list", "Watched-event list", "DNode prev/next with head/tail", "Forward & backward walk; O(1) unlink after find"],
        ["Sorts", "Events, devices, alerts", "Merge, quick (last pivot), insertion sort", "Chronological base, device ranking, severity display"],
        ["Searches", "ID, time window, IP, prefix", "Linear, binary, hash, trie", "Each lookup uses the cheapest structure for its key"],
    ],
    widths=[1.15, 1.35, 2.15, 2.0], font_size=8.4
)

h2("3.2 Adjacency-List Graph: BFS, DFS, Dijkstra, Prim")
bullet("What: an undirected weighted graph of up to 20 devices. Device holds id, ip, type, online and a pointer "
       "to its linked list of AdjNode {to, latency, active, next}. Each physical link appears in both endpoints' lists.", "What: ")
bullet("How: addDevice/removeDevice and addLink/removeLink splice nodes and reject duplicates, self-links, blank "
       "fields and bad latencies. BFS uses a queue of indices to compute hop counts and parents; DFS uses recursion "
       "for preorder. Dijkstra repeatedly selects the unsettled online vertex with the smallest distance (O(V²)) "
       "and skips offline devices and inactive links; buildPath() walks parent pointers. Prim grows a minimum "
       "spanning tree with the same array-selection strategy and reports how many online devices are covered if "
       "the graph is disconnected.", "How: ")
bullet("Why: the network is small and sparse (16 devices, 18 links), so an adjacency list saves memory and makes "
       "neighbour iteration fast for traversals and failure simulation. Array-based Dijkstra/Prim are simple, "
       "deterministic and easily verified at V ≤ 20.", "Why: ")
add_code_block("""int graphDijkstra(int src, int dist[], int parent[], int order[]) {
    for (int i = 0; i < deviceCount; i++) { dist[i] = INF; parent[i] = -1; used[i] = false; }
    dist[src] = 0;
    for (int step = 0; step < deviceCount; step++) {
        int u = -1;
        for (int i = 0; i < deviceCount; i++)
            if (devices[i].online && !used[i] && (u < 0 || dist[i] < dist[u])) u = i;
        if (u < 0 || dist[u] == INF) break;
        used[u] = true; order[step] = u;
        for (AdjNode *e = devices[u].head; e; e = e->next)
            if (e->active && devices[e->to].online && dist[u] + e->latency < dist[e->to]) {
                dist[e->to] = dist[u] + e->latency; parent[e->to] = u;
            }
    }
    ...
}""", "Excerpt: Dijkstra shortest path (structures.cpp) — offline devices and cut links are ignored")
para("Verified behaviour: ws-04 → web-server costs 6 ms normally; after cutting db-server ↔ web-server, "
     "Dijkstra reroutes via core-router and edge-switch-1 at 8 ms.")

h2("3.3 Linked FIFO Queue and Doubly Linked List")
bullet("What: QueueNode chain with queueFront/queueRear holds event indices waiting to be indexed; DNode "
       "with prev/next maintains an analyst's watched-event list.", "What: ")
bullet("How: enqueueEvent appends at rear and dequeueEvent removes at front, both O(1) with pointer updates; "
       "an empty queue returns -1. The doubly linked list supports insertion before/after a target event ID, "
       "deletion by ID, forward and backward traversal, and O(1) unlink once the node is found.", "How: ")
bullet("Why: generated events must be processed in exact chronological arrival order (FIFO), independent of "
       "their later sorted array positions. The doubly linked list is used where an analyst moves both ways "
       "through a watch list and removes entries without re-scanning.", "Why: ")

h2("3.4 Separate-Chaining Hash Table (IP Index)")
bullet("What: hashTable[101], each bucket a linked chain of HashEntry {key, events, alertCount, next}. An "
       "EventPtr list per entry stores all event indices where that IP is source or destination.", "What: ")
bullet("How: hashIpIndex() computes a polynomial rolling hash (h = h*33 + char) modulo 101. hashInsertEvent "
       "finds or creates the IP entry and head-inserts the event index after a duplicate check; hashFind walks "
       "only that bucket's chain. Deletion frees the event list and unlinks the entry; alertCount is maintained "
       "by hashAddAlert() and cleared by hashClearAlertCounts().", "How: ")
bullet("Why: nearly every investigation starts from an IP address. Hashing gives O(1+L+K) lookup instead of "
       "O(N) scanning of 1,200 events, and separate chaining handles collisions without complex probing or "
       "table resizing. Observed load: 22 IPs in 19 buckets, longest chain 2.", "Why: ")
add_code_block("""int hashIpIndex(const string &ip) {
    unsigned int h = 5381;
    for (int i = 0; i < (int)ip.size(); i++) h = h * 33u + (unsigned char)ip[i];
    return (int)(h % HASH_SIZE);
}""", "Excerpt: hash function (structures.cpp)")

h2("3.5 Time-Indexed AVL Tree with Duplicate Timestamps")
bullet("What: a self-balancing binary search tree with one TimeNode per distinct timestamp; events that share "
       "that minute are stored in the node's EventPtr linked list.", "What: ")
bullet("How: avlInsert() inserts by time, appending equal timestamps to the existing node's list; height of "
       "NULL is -1, leaf is 0. After insertion or deletion the tree is rebalanced with LL/RR/LR/RL rotations "
       "using balance factor = height(left) - height(right). avlRemove() deletes only one EventPtr cell and "
       "removes the node (rebalancing) only when its list becomes empty. avlRange(t1, t2) performs an in-order "
       "walk restricted to [t1, t2] and returns event indices chronologically.", "How: ")
bullet("Why: events must be retrieved by time window in chronological order (suspicious timelines, hour filters). "
       "An AVL tree guarantees O(log T) search and balanced depth even though timestamps arrive unevenly across "
       "seven days. Keeping duplicates in a per-node list preserves every event without violating BST uniqueness. "
       "Observed: 1,068 distinct timestamp nodes, height 10.", "Why: ")

h2("3.6 Tries for IP-Prefix Matching")
bullet("What: two 12-way prefix trees — suspiciousTrie holds blacklisted IPs/prefixes "
       "(203.0.113.66, 198.51.100., 192.0.2.77) and ipTrie holds all 22 observed IPs.", "What: ")
bullet("How: each character maps to a child index (0–9, '.' = 10, ':' = 11); the last node carries isEnd. "
       "trieContainsPrefix() walks the target IP and returns true as soon as any isEnd node is passed, so a "
       "stored prefix such as 198.51.100. matches an entire subnet. triePrefixSearch() descends to a prefix and "
       "collects all keys below it. trieRemove() prunes nodes with no children and no isEnd flag.", "How: ")
bullet("Why: rule R1 needs subnet-level indicator matching and investigators need “show all observed IPs starting "
       "with 10.0.1.” Both are O(L) in the IP length, independent of how many indicators or IPs exist, which "
       "a linear string scan cannot match.", "Why: ")

h2("3.7 Min-Heap Priority Queue and Max Heap")
bullet("What: alertHeap[MAX_ALERTS] is a binary min-heap of indices into alerts[]; a separate RankItem max heap "
       "ranks IP addresses by alert count (and devices by event volume).", "What: ")
bullet("How: alertComesFirst(a, b) orders higher severity first, then earlier event time, then lower alert ID. "
       "alertHeapPush sifts a new alert up from index (i-1)/2; alertHeapPop replaces the root with the last leaf "
       "and sifts down toward the better of 2i+1 and 2i+2. Status changes rebuild the heap from Open alerts. "
       "maxHeapBuildRank/maxHeapPopRank use the inverse score-first, name-second comparator.", "How: ")
bullet("Why: analysts must always see the Critical flood alert before High or Low ones; a heap gives O(log A) "
       "push/pop and O(1) peek without sorting 34+ alerts on every action. The max heap answers “top alert IPs” "
       "in O(I + k log I) instead of a full sort.", "Why: ")
add_code_block("""static bool alertComesFirst(int a, int b) {
    const Alert &A = alerts[a], &B = alerts[b];
    if (A.severity != B.severity) return A.severity > B.severity;
    if (A.time != B.time) return A.time < B.time;
    return A.id < B.id;
}""", "Excerpt: alert priority comparator (structures.cpp)")

h2("3.8 Circular Queue and Linked History Stack")
bullet("What: analystRing[5] with front/rear/count stores the five analysts; historyTop is a singly linked stack "
       "of HistoryNode records (action, alertId, old/new status, analyst, resolvedTime, clock).", "What: ")
bullet("How: analystRingNext() dequeues the front analyst and enqueues the same name at the rear "
       "((rear+1) % MAX_ANALYSTS), giving fair rotation in O(1). Every accepted alert action is pushed onto "
       "the history stack; undo pops the top record and restores the saved fields, then rebuilds the alert heap.", "How: ")
bullet("Why: a fixed ring avoids shifting an array on every assignment and models a real round-robin duty roster. "
       "A LIFO stack exactly matches multi-step undo: the last action is always the first to be reversed.", "Why: ")

h2("3.9 Sorting and Searching")
add_table(
    ["Algorithm", "Where used", "How & Why"],
    [
        ["Merge sort", "events[] after generation", "Divide-and-conquer by (time, id); O(N log N) stable-friendly ordering that makes binary search possible"],
        ["Quick sort", "Device event-volume ranking", "Last-element pivot, score desc / name asc; average O(V log V), simple for V ≤ 20"],
        ["Insertion sort", "Alerts sorted by severity", "Incremental insertion with severity/time/id order; O(A) on nearly sorted data, stable display"],
        ["Binary search", "lowerBoundTime / upperBoundTime", "O(log N) window bounds over the chronologically sorted events[] array"],
        ["Linear search", "linearSearchEventById", "O(N) scan because final event IDs do not equal sorted array positions"],
        ["Hash search", "hashFind / hashEventCount", "O(1 + chain) lookup of all events and alerts for a given IP"],
        ["Trie search", "trieContainsPrefix / triePrefixSearch", "O(L) suspicious-indicator match and observed-IP prefix enumeration"],
    ],
    widths=[1.15, 1.65, 3.85], font_size=8.8
)

# ============================================================
# CHAPTER 4 - MODULE IMPLEMENTATION (C++ CORE)
# ============================================================
page_break()
h1("4. C++ Core Modules")
h2("4.1 Module 1 — Network Topology Management")
para("The default topology has 16 devices and 18 active links: core-router; edge-switch-1 and edge-switch-2; "
     "six workstations ws-01…ws-06 (10.0.1.11–10.0.1.16); admin-pc (10.0.1.5); and six servers "
     "(web, db, file, mail, dns, backup) at 10.0.2.x. Menus support adding/removing devices and links, "
     "failing/restoring devices, cutting/restoring links, BFS, DFS, Dijkstra path tracing, Prim MST and "
     "connected/disconnected reporting. Every traversal honours online and active flags, so failures immediately "
     "change reachability and shortest paths.")

h2("4.2 Module 2 — Events and Indexes")
para("generateEvents(1200) builds the deterministic log, mergeSortEvents() sorts it, and enqueueAllEvents() "
     "fills the FIFO queue. processEventQueue() dequeues each event exactly once and inserts it into the hash "
     "table under both IPs, into the AVL tree under its timestamp, and into ipTrie. Menus provide summary "
     "counts, search by ID, hash search by IP, binary-search time windows, type/severity filters, event deletion "
     "(which updates every index) and hash/AVL health statistics.")

h2("4.3 Module 3 — Rule-Based Detection")
para("rules[6] stores threshold, window, severity and enabled flag; all six rules are transparent and configurable "
     "from the Detection menu. Duplicate suppression (default 5 simulated minutes) drops repeated alerts for the "
     "same rule and source IP.")
add_table(
    ["Rule", "Trigger", "Default parameters", "Severity"],
    [
        ["R1", "Source IP matches a suspiciousTrie prefix", "203.0.113.66, 198.51.100., 192.0.2.77", "High"],
        ["R2", "Repeated login_failed from one IP in window", "8 events / 10 min", "High"],
        ["R3", "Connection flood from one IP in window", "25 events / 10 min", "Critical"],
        ["R4", "service_access to telnet, rdp or sql", "single event", "High"],
        ["R5", "ws-* → db-server with service sql", "single event", "Medium"],
        ["R6", "High overall event frequency from one IP", "30 events / 30 min", "Low"],
    ],
    widths=[0.55, 2.55, 2.6, 0.95], font_size=8.8
)
para("runDetection() scans events chronologically, evaluates every enabled rule, and calls createAlert(). "
     "Default run: 34 alerts created, 201 duplicates suppressed (Low 2, Medium 3, High 28, Critical 1; "
     "R1 17, R2 2, R3 1, R4 9, R5 3, R6 2).")

h2("4.4 Module 4 — Alert Management Workflow")
para("Open alerts live in the min-heap. processNextAlert() pops the highest-priority alert, obtains the next "
     "analyst from the circular queue, sets status to Investigating and records a history entry. "
     "updateAlertStatus() moves an alert to Open, Investigating, Resolved or False Positive; closing an alert "
     "advances the simulated clock by 15 minutes and records resolvedTime. undoLastAlertAction() restores the "
     "previous state from the history stack and rebuilds the heap. The escalation view lists unresolved "
     "High/Critical alerts and prints simulated notifications.")

h2("4.5 Module 5 — Investigation")
bullet("Per-IP activity via hash lookup (203.0.113.66 has 48 events and 16 linked alerts).", "")
bullet("Prefix listing via ipTrie (e.g. '10.0.1.' matches 7 observed IPs) and indicator check via suspiciousTrie.", "")
bullet("Device neighbour list from the adjacency list plus events where the device is source or destination.", "")
bullet("Path trace between two devices or IPs using Dijkstra, with cut links excluded.", "")
bullet("Chronological suspicious timeline using avlRange() over the week, filtered to indicator or restricted-service events (120 events by default).", "")
bullet("Incident report written to incident_<safe-ip>.txt with subject, match flag, event count, linked alerts, first/last seen and full chronological history.", "")

h2("4.6 Module 6 — Analytics and Persistence")
para("Analytics compute top alert-generating IPs (max heap), alert counts by severity and rule, device event "
     "volumes (quick sort: web-server 269, db-server 200, mail-server 200, backup-server 180), 24 hourly "
     "buckets, average resolution time (22 simulated minutes after four closures), and alerts sorted by severity "
     "(insertion sort). writeDailyReport() and writeWeeklyReport() export text summaries.")
para("saveAll() writes devices.txt, edges.txt, events.txt, rules.txt, blacklist.txt and alerts.txt; loadAll() "
     "validates records, rebuilds the graph, rules and suspicious trie, reconstructs hash/AVL/ipTrie indexes "
     "from events, restores alerts and alertCount, and rebuilds the priority queue. Missing or malformed files "
     "fail cleanly with a message. The history stack is a session log and is cleared on load.")

# ============================================================
# CHAPTER 5 - TESTING & COMPLEXITY
# ============================================================
page_break()
h1("5. Verification, Test Results and Complexity")
h2("5.1 Build and Demonstration Verification")
para("The project compiled cleanly with g++ -std=c++17 -Wall -Wextra (0 errors, 0 warnings). The scripted "
     "8-step full demonstration (menu option 8) completed every stage: 1,200-event ingestion, shortest path "
     "before and after a link cut, detection and priority ordering, analyst assignment and undo, IP "
     "investigation, suspicious timeline, analytics and save. Selected verified results:")

h2("5.2 Structural and Functional Test Summary")
add_table(
    ["Area", "Verified test result"],
    [
        ["Index health", "22 hash IP entries, 19 buckets used, longest chain 2; 1,068 AVL nodes, height 10; 22 observed-IP trie keys"],
        ["Event summary", "1,200 events: login_failed 205, login_success 220, connection 421, service_access 201, file_access 153"],
        ["Search", "hashFind('203.0.113.66') → 48 events; binary range D2 02:00–02:59 → 51 events; linear ID 1083 → array position 209"],
        ["AVL duplicate deletion", "Deleting ID 1083 keeps the D2 02:00 AVL node; AVL window drops to 50 events"],
        ["Graph failure", "Cut db-server↔web-server reroutes ws-04→web-server from 6 ms to 8 ms; core-router offline makes Prim cover 13 of 15 online devices"],
        ["Detection", "34 alerts, 201 suppressed; Critical #14 (R3 Connection flood, 198.51.100.23) is first in the priority queue"],
        ["Workflow", "Round-robin Ayesha Khan → Bilal Ahmed → Sara Iqbal; undo restores status/analyst; average resolution 22 min"],
        ["Robustness", "Invalid menu input re-prompts; duplicate/blank devices rejected; empty-state messages; malformed save files fail safely"],
    ],
    widths=[1.45, 5.2], font_size=8.8
)

h2("5.3 Time Complexity Summary")
add_table(
    ["Operation", "Time", "Operation", "Time"],
    [
        ["BFS / DFS", "O(V + E)", "Hash insert / find", "O(L + K) avg"],
        ["Dijkstra / Prim", "O(V²)", "AVL insert / remove", "O(log T + K)"],
        ["FIFO enqueue / dequeue", "O(1)", "AVL range query", "O(log T + M)"],
        ["Merge sort events", "O(N log N)", "Trie insert / prefix test", "O(L)"],
        ["Binary / linear search", "O(log N) / O(N)", "Alert heap push / pop", "O(log A)"],
        ["Analyst ring next", "O(1)", "History push / pop", "O(1)"],
        ["Quick sort devices", "O(V log V) avg", "Max-heap top-k", "O(I + k log I)"],
        ["Insertion sort alerts", "O(A²) worst", "Save / load + rebuild", "O(N + A), O(N log T)"],
    ],
    widths=[1.8, 1.5, 1.8, 1.55], font_size=8.8
)
para("Where V ≤ 20 devices, E ≤ 18 links, N = 1,200 events, T = 1,068 distinct timestamps, A = 34 alerts, "
     "I = 22 indexed IPs, L = IP length, K = local chain/list length and M = reported events. Total memory is "
     "O(V + E + N + T + A + trie nodes) inside fixed-capacity arrays.", size=9.5, color=GRAY)

# ============================================================
# CHAPTER 6 - SCREENSHOTS
# ============================================================
page_break()
h1("6. Screenshots")
para("The first image is the compiled C++17 console running its full demonstration. The remaining images are "
     "captures of the Phase 2 React web GUI (preloaded with the same deterministic 1,200-event simulation), "
     "showing how each C++ module is presented interactively.")

add_figure(os.path.join(SHOTS, "00_console_demo.png"),
           "C++17 console core: scripted 8-step full demonstration (real program output)", width=5.45)
add_figure(os.path.join(SHOTS, "01_dashboard.png"),
           "Web GUI — Dashboard: KPI cards, hourly activity, severity mix and data-structure health", width=6.4)

add_figure(os.path.join(SHOTS, "02_topology.png"),
           "Web GUI — Topology: 16-device graph, BFS/DFS/Dijkstra/Prim controls and failure simulation", width=6.4)
add_figure(os.path.join(SHOTS, "03_events.png"),
           "Web GUI — Events: 1,200-event stream, FIFO queue, hash/AVL/trie indexes and filters", width=6.4)

add_figure(os.path.join(SHOTS, "04_detection.png"),
           "Web GUI — Detection: six configurable rules, suspicious-indicator trie and suppression", width=6.4)
add_figure(os.path.join(SHOTS, "05_alerts.png"),
           "Web GUI — Alerts: min-heap priority queue, analyst assignment, status and undo", width=6.4)

add_figure(os.path.join(SHOTS, "06_investigation.png"),
           "Web GUI — Investigation: per-IP activity, trie prefix search, path trace and timeline", width=6.4)
add_figure(os.path.join(SHOTS, "07_analytics.png"),
           "Web GUI — Analytics: rankings, hourly/daily aggregates and report export", width=6.4)

add_figure(os.path.join(SHOTS, "08_dryrun.png"),
           "Web GUI — Dry run: step-by-step visualisations of all hand-written structures", width=6.4)
add_figure(os.path.join(SHOTS, "09_system.png"),
           "Web GUI — System: save/load, reset and live runtime diagnostics", width=6.4)

# ============================================================
# CHAPTER 7 - FRONTEND (BRIEF) + CONCLUSION
# ============================================================
page_break()
h1("7. Frontend Overview (Phase 2)")
para("The web interface in vite-app/ is a presentation layer over a TypeScript port of the same deterministic "
     "core (same seed, constants, rules and hand-written structures). It is built with Vite, React 19, "
     "TypeScript, Tailwind CSS 4 and shadcn/ui components, and offers blue/green themes and light/dark modes.")
add_table(
    ["Page", "Role in the pipeline"],
    [
        ["Dashboard", "KPI snapshot, hourly activity chart, severity mix, high-priority alerts, structure health"],
        ["Topology", "Interactive 16-device map; add/remove/fail devices and links; BFS, DFS, Dijkstra, Prim"],
        ["Events", "1,200-event browser with ID/IP/time/type/severity filters and index statistics"],
        ["Detection", "Six rule cards, threshold/window editing, suspicious-indicator management"],
        ["Alerts", "Priority queue view, analyst round-robin, status changes and one-step undo"],
        ["Investigation", "IP activity, prefix search, neighbours, shortest path and suspicious timeline"],
        ["Analytics", "Rankings, charts, hourly/daily aggregates and text report generation"],
        ["Dry run", "Animated step-through of hash, heap, queue, stack, BFS, AVL, trie and sorts"],
        ["System", "Save/load state bundles, reset defaults and runtime diagnostics"],
    ],
    widths=[1.25, 5.4], font_size=8.8
)
para("Run locally: cd vite-app && npm install && npm run dev (or npm run build for the static bundle). The "
     "front end calls the same core operations; it does not replace any manual C++ data structure.", size=9.6)

h1("8. Limitations, Future Work and Conclusion")
h2("8.1 Limitations")
bullet("The simulator never contacts a real network; IP addresses, events and alerts are fabricated.", "")
bullet("Fixed capacities: 20 devices, 1,500 events, 300 alerts, 101 hash buckets and 30 indicators.", "")
bullet("Rule windows scan events backwards and duplicate checks scan alerts linearly; fast at this scale but "
       "quadratic in the worst case.", "")
bullet("IP strings accept 0–9, '.' and ':' rather than strict IPv4/CIDR validation; quick sort uses a last-element "
       "pivot, so already-sorted input is its worst case.", "")
bullet("The undo history stack and analyst ring position are session state and are not persisted across loads.", "")

h2("8.2 Future Improvements")
bullet("Index last-alert time per (rule, IP) for O(1) duplicate suppression and replace window scans with sliding frequency maps.", "")
bullet("Add strict IPv4/CIDR parsing, configurable generator seed/count, CSV export and an automated assertion-based test harness.", "")
bullet("Persist history and ring state with a checksum, and add richer analytics such as per-day hourly heat maps.", "")

h2("8.3 Conclusion")
para("Sentinel Grid satisfies every mandatory requirement of Project 4: all assessed data structures are "
     "implemented by hand, integrated into a coherent six-module simulation, validated with test cases and "
     "actual observed output, and presented through both a C++17 console and a compact web GUI. The project "
     "demonstrates that choosing the right structure for each operation — adjacency list for topology, hash "
     "table for IP lookup, AVL tree for time windows, tries for prefixes, heaps for priority, queues and stacks "
     "for workflow — turns a 1,200-event log into an explainable security investigation pipeline.")

page_break()
h1("Appendix A: Console Menu and Data Files")
h2("A.1 Main Menu to Module Map")
add_table(
    ["Main menu", "Module", "Representative operations"],
    [
        ["1", "Network topology", "Devices/links, add/remove, failure & link cut, BFS, DFS, Dijkstra, Prim, connectivity"],
        ["2", "Events and indexes", "Generate 1,200, process FIFO queue, searches/filters, hash chains, AVL summary, watched-event DLL"],
        ["3", "Suspicious detection", "Rules, suspicious-indicator trie, configure thresholds/windows, run detection, restore defaults"],
        ["4", "Alert management", "Peek/process min-heap, analyst assignment, status update, undo stack, escalation"],
        ["5", "Network investigation", "IP hash activity, trie prefix, neighbours, Dijkstra path, AVL timeline, incident report"],
        ["6", "Security analytics", "Top-10 max heap, severity/rule counts, quick-sort volumes, hourly bars, daily/weekly reports"],
        ["7", "System", "Save all, load all, reload default topology, restore default rules"],
        ["8", "Full demonstration", "Scripted 8-step end-to-end walkthrough using the deterministic seed"],
    ],
    widths=[0.75, 1.6, 4.3], font_size=8.8
)
h2("A.2 Generated and Persistent Files")
add_table(
    ["File", "Written by", "Contents"],
    [
        ["devices.txt, edges.txt", "Save", "Topology state including offline devices and cut links"],
        ["events.txt", "Save", "All 1,200 events (empty service stored as '-')"],
        ["rules.txt", "Save", "Duplicate interval plus six rule thresholds, windows, severities and enabled flags"],
        ["blacklist.txt", "Save", "Suspicious IP / prefix indicators"],
        ["alerts.txt", "Save", "Alerts, hash alert counts, suppressed count and simulated clock"],
        ["incident_<ip>.txt", "Investigation", "Alerts linked to an IP and its chronological event history"],
        ["report_daily_D<day>.txt", "Analytics", "One-day event and alert breakdown"],
        ["report_weekly.txt", "Analytics", "Severity/rule/status totals, top IPs, device volumes, hourly histogram"],
    ],
    widths=[1.65, 1.25, 3.75], font_size=8.8
)

doc.save(OUT)
print("WROTE", OUT, os.path.getsize(OUT), "bytes")
