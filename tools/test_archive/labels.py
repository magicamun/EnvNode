# EnvNode: see repository LICENSE.
from io import BytesIO

from reportlab.graphics import renderPDF
from reportlab.graphics.barcode.qr import QrCodeWidget
from reportlab.graphics.shapes import Drawing
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.pdfgen.canvas import Canvas

LABEL_WIDTH = 30 * mm
LABEL_HEIGHT = 20 * mm
SHEET_ROWS = 11
SHEET_COLUMNS = 5
# Avery Zweckform 30x20-R calibration sheet, measured from the top left.
SHEET_LEFT = 20 * mm
SHEET_TOP = 13.5 * mm
COLUMN_PITCH = 35 * mm
ROW_PITCH = 25 * mm


def draw_label(canvas, uuid, url):
    size = 18 * mm
    qr = QrCodeWidget(url, barLevel="M", barBorder=4, barWidth=size, barHeight=size)
    drawing = Drawing(size, size)
    drawing.add(qr)
    renderPDF.draw(drawing, canvas, .5 * mm, 1 * mm)
    canvas.setFont("Helvetica-Bold", 6)
    canvas.drawString(19 * mm, 13 * mm, "EnvNode")
    canvas.setFont("Helvetica", 5.5)
    canvas.drawString(19 * mm, 10 * mm, "Platinen-ID")
    canvas.setFont("Courier", 5.5)
    canvas.drawString(19 * mm, 7 * mm, uuid[:8])


def label_pdf(entries, single=False, start_slot=0):
    output = BytesIO()
    canvas = Canvas(output, pagesize=(LABEL_WIDTH, LABEL_HEIGHT) if single else A4)
    canvas.setTitle("EnvNode Platinenetiketten")
    capacity = SHEET_COLUMNS * SHEET_ROWS
    previous_page = 0
    for index, (uuid, url) in enumerate(entries, start_slot):
        page, slot = divmod(index, capacity)
        if page != previous_page:
            canvas.showPage()
            previous_page = page
        canvas.saveState()
        if not single:
            row, col = divmod(slot, SHEET_COLUMNS)
            canvas.translate(
                SHEET_LEFT + col * COLUMN_PITCH,
                A4[1] - SHEET_TOP - row * ROW_PITCH - LABEL_HEIGHT,
            )
        draw_label(canvas, uuid, url)
        canvas.restoreState()
    canvas.save()
    return output.getvalue()
