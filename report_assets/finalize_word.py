# -*- coding: utf-8 -*-
"""Update fields/TOC, verify page count and save genuine .doc via Word COM."""
import os, sys, time
import win32com.client as win32

ROOT = r"D:\SentinelGridv2\Sentinel-Grid-"
DOCX = os.path.join(ROOT, "Sentinel_Grid_Project_Report.docx")
DOC = os.path.join(ROOT, "Sentinel_Grid_Project_Report.doc")

word = win32.DispatchEx("Word.Application")
word.Visible = False
word.DisplayAlerts = 0
try:
    d = word.Documents.Open(DOCX, ReadOnly=False)
    d.Repaginate()
    # Update TOC and all fields
    for toc in d.TablesOfContents:
        toc.Update()
    d.Fields.Update()
    for sec in d.Sections:
        for hdr in (sec.Headers(1), sec.Footers(1)):
            hdr.Range.Fields.Update()
    d.Repaginate()
    pages = d.ComputeStatistics(2)  # wdStatisticPages
    words = d.ComputeStatistics(0)  # wdStatisticWords
    imgs = d.InlineShapes.Count + d.Shapes.Count
    tables = d.Tables.Count
    print("DOCX PAGES:", pages, "WORDS:", words, "IMAGES:", imgs, "TABLES:", tables)
    # Save updated docx
    d.Save()
    # Save genuine legacy .doc (wdFormatDocument = 0)
    if os.path.exists(DOC):
        os.remove(DOC)
    d.SaveAs2(DOC, FileFormat=0)
    print("SAVED DOC:", DOC, os.path.getsize(DOC))
    try:
        d.Close(False)
    except Exception:
        pass
    # Verify reopened .doc
    d2 = word.Documents.Open(DOC, ReadOnly=True)
    d2.Repaginate()
    print("DOC VERIFY PAGES:", d2.ComputeStatistics(2), "IMAGES:",
          d2.InlineShapes.Count + d2.Shapes.Count, "TABLES:", d2.Tables.Count)
    # dump headings with page numbers for TOC verification
    print("--- HEADINGS ---")
    for p in d2.Paragraphs:
        st = p.Style.NameLocal
        if "Heading 1" in st or "Heading 2" in st:
            txt = p.Range.Text.strip()
            pg = p.Range.Information(3)  # wdActiveEnd pageNumber
            print("%s | p.%s | %s" % (st, pg, txt))
    # Export PDF for visual verification
    pdf = os.path.join(r"D:\SentinelGridv2\Sentinel-Grid-\report_assets", "preview.pdf")
    d2.ExportAsFixedFormat(pdf, 17)  # wdExportFormatPDF
    print("PDF PREVIEW:", pdf)
    try:
        d2.Close(False)
    except Exception:
        pass
finally:
    word.Quit()
